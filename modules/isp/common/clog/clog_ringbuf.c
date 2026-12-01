#include "clog_ringbuf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "isp_mgr_buf.h"
#include "cvi_sys.h"

/*******************************************************************************/
/* Platform-specific atomic operations */
/*******************************************************************************/

/*
 * For aarch64 with musl toolchain: use inline assembly to avoid libgcc hidden symbols
 * For other platforms: use GCC __atomic builtins (GCC 4.7+, compatible with older compilers)
 *
 * Detection: musl defines __linux__ but NOT __GLIBC__
 */

#if defined(__aarch64__) && defined(__linux__) && !defined(__GLIBC__)
/* AArch64 + musl inline assembly implementation - avoids libgcc hidden symbol issues */
// Note that there is a problem with these assembly codes !!!
static inline uint32_t atomic_load_acquire_u32(volatile uint32_t *ptr)
{
	uint32_t val;
	__asm__ __volatile__(
		"ldar %w0, %1"
		: "=r" (val)
		: "Q" (*ptr)
		: "memory"
	);
	return val;
}

static inline void atomic_store_release_u32(volatile uint32_t *ptr, uint32_t val)
{
	__asm__ __volatile__(
		"stlr %w1, %0"
		: "=Q" (*ptr)
		: "r" (val)
		: "memory"
	);
}

static inline int atomic_cas_acq_rel_u32(volatile uint32_t *ptr, uint32_t *expected, uint32_t desired)
{
	uint32_t old = *expected;
	uint32_t loaded;
	uint32_t store_result;

	__asm__ __volatile__(
		"1: ldaxr %w0, %2\n"          // Load-Acquire Exclusive
		"   cmp   %w0, %w3\n"          // Compare with expected
		"   b.ne  2f\n"                 // If not equal, goto failure path
		"   stlxr %w1, %w4, %2\n"      // Store-Release Exclusive (returns 0 on success)
		"   cbnz  %w1, 1b\n"            // If store failed, retry
		"   b     3f\n"                 // Success, goto end
		"2: clrex\n"                    // Failure: clear exclusive monitor
		"3:"
		: "=&r" (loaded), "=&r" (store_result), "+Q" (*ptr)
		: "r" (old), "r" (desired)
		: "cc", "memory"
	);

	// Check if values matched (store was attempted)
	if (loaded == old && store_result == 0) {
		return 1; /* CAS succeeded */
	} else {
		*expected = loaded;  /* Update expected with actual value */
		return 0; /* CAS failed */
	}
}

static inline void atomic_thread_fence_release(void)
{
	__asm__ __volatile__("dmb ish" : : : "memory");
}

#else
/* Generic GCC __atomic builtin implementation for other platforms (GCC 4.7+) */

static inline uint32_t atomic_load_acquire_u32(volatile uint32_t *ptr)
{
	return __atomic_load_n(ptr, __ATOMIC_ACQUIRE);
}

static inline void atomic_store_release_u32(volatile uint32_t *ptr, uint32_t val)
{
	__atomic_store_n(ptr, val, __ATOMIC_RELEASE);
}

static inline int atomic_cas_acq_rel_u32(volatile uint32_t *ptr, uint32_t *expected, uint32_t desired)
{
	return __atomic_compare_exchange_n(ptr, expected, desired, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
}

static inline void atomic_thread_fence_release(void)
{
	__atomic_thread_fence(__ATOMIC_RELEASE);
}

#endif /* __aarch64__ && __linux__ && !__GLIBC__ */

/*******************************************************************************/
/* Internal helpers */
/*******************************************************************************/

/*
 * Calculate available space for writing (considering wrap-around)
 * Always keep at least 1 byte gap to distinguish full from empty
 */
static inline uint32_t clog_ringbuf_available_space(uint32_t write_idx, uint32_t read_idx, uint32_t size)
{
	if (write_idx >= read_idx) {
		/* Write is ahead: available = total - used - 1 */
		return size - (write_idx - read_idx) - 1;
	} else {
		/* Write wrapped around: available = gap - 1 */
		return read_idx - write_idx - 1;
	}
}

/*******************************************************************************/
/* Ring buffer initialization and cleanup */
/*******************************************************************************/

int clog_ringbuf_init(clog_ringbuf_t *rb, uint32_t size)
{
	isp_mgr_buf_get_clog_shared_phy_addr(0, &rb->shared_phy_addr);
	if (rb->shared_phy_addr == 0) {
		return -1;
	}

	rb->shared = (clog_ringbuf_shared_t *)CVI_SYS_MmapCache(rb->shared_phy_addr, sizeof(clog_ringbuf_shared_t));
	if (!rb->shared) {
		return -1;
	}

	CVI_SYS_IonInvalidateCache(rb->shared_phy_addr, (CVI_VOID *)rb->shared, sizeof(clog_ringbuf_shared_t));

	if (rb->shared->buffer_phy_addr == 0) {
		if (CVI_SYS_IonAlloc_Cached(&(rb->shared->buffer_phy_addr), (CVI_VOID **)&(rb->buffer),
				"clog_ringbuf", size) < 0) {
			return -1;
		}

		rb->shared->size = size;
		rb->shared->write_idx = 0;
		rb->shared->read_idx = 0;
		rb->is_client = 0;

		CVI_SYS_IonFlushCache(rb->shared_phy_addr, (CVI_VOID *)rb->shared, sizeof(clog_ringbuf_shared_t));
	} else {
		rb->buffer = (uint8_t *)CVI_SYS_MmapCache(rb->shared->buffer_phy_addr, rb->shared->size);
		if (!rb->buffer) {
			return -1;
		}
		rb->is_client = 1;
	}

	return 0;
}

void clog_ringbuf_deinit(clog_ringbuf_t *rb)
{
	if (rb->is_client) {
		CVI_SYS_Munmap((CVI_VOID *)rb->buffer, rb->shared->size);
	} else {
		CVI_SYS_IonFree(rb->shared->buffer_phy_addr, (CVI_VOID *)rb->buffer);
	}

	CVI_SYS_Munmap((CVI_VOID *)rb->shared, sizeof(clog_ringbuf_shared_t));
}

/*******************************************************************************/
/* Producer APIs (thread-safe for multiple producers) */
/*******************************************************************************/

int clog_ringbuf_write(clog_ringbuf_t *rb, const char *data, uint32_t len)
{
	uint32_t write_idx, read_idx;
	uint32_t new_write_idx;
	uint32_t available;

	if (len == 0) {
		return -1;
	}

	/* Try to reserve space atomically using compare-and-swap loop */
	while (1) {
		CVI_SYS_IonInvalidateCache(rb->shared_phy_addr + offsetof(clog_ringbuf_shared_t, read_idx),
			(CVI_VOID *)&rb->shared->read_idx, sizeof(rb->shared->read_idx));

		write_idx = atomic_load_acquire_u32(&rb->shared->write_idx);
		read_idx = atomic_load_acquire_u32(&rb->shared->read_idx);

		/* Check available space */
		available = clog_ringbuf_available_space(write_idx, read_idx, rb->shared->size);
		if (available < len) {
			return -1;
		}

		/* Calculate new write position with wrap-around */
		new_write_idx = write_idx + len;
		if (new_write_idx >= rb->shared->size) {
			new_write_idx -= rb->shared->size;
		}

		/* Try to atomically update write index */
		if (atomic_cas_acq_rel_u32(&rb->shared->write_idx, &write_idx, new_write_idx)) {
			break; /* Successfully reserved space */
		}
		/* Another thread modified write_idx, retry */
	}

	CVI_SYS_IonFlushCache(rb->shared_phy_addr + offsetof(clog_ringbuf_shared_t, write_idx),
		(CVI_VOID *)&rb->shared->write_idx, sizeof(rb->shared->write_idx));

	/* Successfully reserved space [write_idx, new_write_idx) */
	/* Now write data, handling wrap-around if needed */

	if (write_idx + len <= rb->shared->size) {
		/* No wrap needed - single contiguous write */
		memcpy(rb->buffer + write_idx, data, len);

		CVI_SYS_IonFlushCache(rb->shared->buffer_phy_addr + write_idx,
			(CVI_VOID *)(rb->buffer + write_idx), len);
	} else {
		/* Wrap needed - split into two writes */
		uint32_t first_part = rb->shared->size - write_idx;
		uint32_t second_part = len - first_part;

		/* Write first part to end of buffer */
		memcpy(rb->buffer + write_idx, data, first_part);

		CVI_SYS_IonFlushCache(rb->shared->buffer_phy_addr + write_idx,
			(CVI_VOID *)(rb->buffer + write_idx), first_part);

		/* Write second part to beginning of buffer */
		memcpy(rb->buffer, data + first_part, second_part);

		CVI_SYS_IonFlushCache(rb->shared->buffer_phy_addr,
			(CVI_VOID *)rb->buffer, second_part);
	}

	/* Memory barrier to ensure all writes complete */
	atomic_thread_fence_release();

	return 0;
}

/*******************************************************************************/
/* Consumer APIs (single-thread only) */
/*******************************************************************************/

int clog_ringbuf_read_zerocopy(clog_ringbuf_t *rb, const char **data, uint32_t *len)
{
	uint32_t read_idx, write_idx;
	uint32_t available_len;

	CVI_SYS_IonInvalidateCache(rb->shared_phy_addr + offsetof(clog_ringbuf_shared_t, write_idx),
		(CVI_VOID *)&rb->shared->write_idx, sizeof(rb->shared->write_idx));

	read_idx = atomic_load_acquire_u32(&rb->shared->read_idx);
	write_idx = atomic_load_acquire_u32(&rb->shared->write_idx);

	/* Empty buffer check: no data available */
	if (read_idx == write_idx) {
		return -1;
	}

	/* Calculate available data length */
	if (write_idx > read_idx) {
		/* Normal case: write is ahead of read */
		/* Return all data from read_idx to write_idx */
		available_len = write_idx - read_idx;
	} else {
		/* Wrapped case: write wrapped around */
		/* Return data from read_idx to end of buffer */
		/* Next call will return data from beginning to write_idx */
		available_len = rb->shared->size - read_idx;
	}

	/* Return direct pointer to data (zero-copy) */
	*data = (const char *)(rb->buffer + read_idx);
	*len = available_len;

	CVI_SYS_IonInvalidateCache(rb->shared->buffer_phy_addr + read_idx,
		(CVI_VOID *)(rb->buffer + read_idx), available_len);

	return 0;
}

void clog_ringbuf_read_commit(clog_ringbuf_t *rb, uint32_t len)
{
	uint32_t read_idx;
	uint32_t new_read_idx;

	read_idx = atomic_load_acquire_u32(&rb->shared->read_idx);

	/* Advance read index by the consumed length */
	new_read_idx = read_idx + len;

	/* Handle wrap-around */
	if (new_read_idx >= rb->shared->size) {
		new_read_idx -= rb->shared->size;
	}

	atomic_store_release_u32(&rb->shared->read_idx, new_read_idx);

	CVI_SYS_IonFlushCache(rb->shared_phy_addr + offsetof(clog_ringbuf_shared_t, read_idx),
		(CVI_VOID *)&rb->shared->read_idx, sizeof(rb->shared->read_idx));
}
