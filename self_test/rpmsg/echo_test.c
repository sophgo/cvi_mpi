/*
 * Copyright (c) 2024, Cvitek Co. Ltd. All rights reserved.
 *
 * SPDX-License-Identifier: GPL-2.0
 *
 * Rpmsg echo test user-space application.
 *
 * This program demonstrates the correct rpmsg_char usage flow:
 *   1. Open /dev/rpmsg_ctrl0 (control device created by rpmsg_chrdev_driver)
 *   2. Create endpoint via RPMSG_CREATE_EPT_IOCTL → creates /dev/rpmsgX
 *   3. Open /dev/rpmsgX (endpoint device) for read/write communication
 *   4. Send messages to AliOS and read echoed responses
 *
 * The rpmsg_char driver creates two types of device nodes:
 *   - /dev/rpmsg_ctrlX : control device, used to create/destroy endpoints
 *   - /dev/rpmsgX      : endpoint device, used for data transfer
 *
 * Each /dev/rpmsgX has sysfs attributes that identify which endpoint
 * it represents:
 *   /sys/class/rpmsg/rpmsgX/name  → endpoint name (e.g. "rpmsg-echo-test")
 *   /sys/class/rpmsg/rpmsgX/src   → source address
 *   /sys/class/rpmsg/rpmsgX/dst   → destination address
 *
 * When multiple users create different endpoints, we use the sysfs
 * "name" attribute to find the /dev/rpmsgX that matches our endpoint,
 * rather than blindly opening the first available device.
 *
 * Usage:
 *   ./echo_test <case> [msg_size] [num_messages]
 *
 *   case:
 *     1 - test endpoint "rpmsg-echo-test"
 *     2 - test endpoint "rpmsg-user"
 *     3 - test both endpoints simultaneously (two threads)
 *     4 - two threads sharing ONE "rpmsg-echo-test" endpoint (send+recv)
 *   msg_size:     default 32, max 496
 *   num_messages: default 100
 *
 * Prerequisites:
 *   - CONFIG_RPMSG_CHAR=y in kernel config
 *   - cvitek_remoteproc driver loaded (calls rpmsg_chrdev_register_device)
 *   - /dev/rpmsg_ctrl0 exists
 *   - AliOS has announced the corresponding endpoint name(s) via name service
 *     (case 1: "rpmsg-echo-test"; case 2: "rpmsg-user"; case 3: both)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <dirent.h>
#include <pthread.h>
#include <sys/ioctl.h>
#include <sys/time.h>

/* rpmsg_char ioctl definitions (from Linux kernel uapi) */
#include <linux/rpmsg.h>

/* RPMSG_ADDR_ANY is not always exported to userspace headers */
#ifndef RPMSG_ADDR_ANY
#define RPMSG_ADDR_ANY		0xFFFFFFFF
#endif

#define EPT_NAME_ECHO		"rpmsg-echo-test"
#define EPT_NAME_USER		"rpmsg-user"
#define MAX_MSG_SIZE		496	/* rpmsg payload max (512 - 16 hdr) */
#define DEFAULT_MSG_SIZE	32
#define DEFAULT_NUM_MESSAGES	100

/*
 * Per-endpoint test context.  One of these is filled in by run_ept_test()
 * for each endpoint under test.
 */
struct ept_test {
	const char *name;
	int msg_size;
	int num;

	/* results (written by run_ept_test) */
	int completed;		/* messages successfully echoed */
	int ok;			/* 1 iff completed == num */
	double total_ms;	/* round-trip time for all completed messages */
};

/*
 * Read a sysfs string attribute at @path into @buf, stripping the trailing
 * newline.  Returns 0 on success, -1 on failure.
 */
 static int read_sysfs_attr(const char *path, char *buf, size_t buflen)
 {
	 int fd;
	 ssize_t len;
 
	 fd = open(path, O_RDONLY);
	 if (fd < 0)
		 return -1;
 
	 len = read(fd, buf, buflen - 1);
	 close(fd);
 
	 if (len <= 0)
		 return -1;
 
	 buf[len] = '\0';
	 if (len > 0 && buf[len - 1] == '\n')
		 buf[len - 1] = '\0';
 
	 return 0;
 }
 
/*
 * Find the rpmsg_ctrl device whose channel name matches @target_name.
 *
 * Each /dev/rpmsg_ctrlN is bound to one rpmsg channel (rpmsg_device); the
 * channel name is exposed via the parent device's sysfs "name" attribute:
 *   /sys/class/rpmsg/rpmsg_ctrlN/device/name  → channel (service) name
 *
 * Endpoints created via a ctrl inherit that ctrl's channel (and thus its
 * remote address), so to talk to service "X" we must open the ctrl whose
 * channel is "X".  Scan /dev/rpmsg_ctrl0..9 and match by name.
 *
 * Returns: the ctrl fd on success, -1 on failure.
 */
static int find_rpmsg_ctrl_dev(const char *target_name)
{
	char path[96];
	char sysfs_name[64];
	int fd;
	int i;

	for (i = 0; i < 10; i++) {
		snprintf(path, sizeof(path),
			 "/sys/class/rpmsg/rpmsg_ctrl%d/device/name", i);
		if (read_sysfs_attr(path, sysfs_name, sizeof(sysfs_name)) < 0)
			continue;
		if (strcmp(sysfs_name, target_name) != 0)
			continue;

		snprintf(path, sizeof(path), "/dev/rpmsg_ctrl%d", i);
		fd = open(path, O_RDWR);
		if (fd >= 0) {
			printf("Found rpmsg control device: %s (channel=%s)\n",
			       path, sysfs_name);
			return fd;
		}
	}

	printf("No rpmsg_ctrl device found for channel \"%s\". Ensure:\n",
	       target_name);
	printf("  1. CONFIG_RPMSG_CHAR=y in kernel config\n");
	printf("  2. cvitek_remoteproc driver is loaded\n");
	printf("  3. AliOS has announced \"%s\" via name service\n",
	       target_name);
	printf("  4. \"%s\" is listed in rpmsg_chrdev_id_table (rpmsg_char.c)\n",
	       target_name);
	return -1;
}


/*
 * Read the sysfs "name" attribute of a /dev/rpmsgX device.
 *
 * Each rpmsg endpoint device exposes sysfs attributes:
 *   /sys/class/rpmsg/rpmsgX/name  → endpoint name string
 *   /sys/class/rpmsg/rpmsgX/src   → source address (decimal)
 *   /sys/class/rpmsg/rpmsgX/dst   → destination address (decimal)
 *
 * This allows us to identify which /dev/rpmsgX corresponds to
 * which endpoint, even when multiple endpoints exist concurrently.
 *
 * Returns: 0 on success (buf filled with name, newline stripped),
 *          -1 on failure.
 */
static int read_sysfs_name(int rpmsg_idx, char *buf, size_t buflen)
{
	char path[64];

	snprintf(path, sizeof(path),
		 "/sys/class/rpmsg/rpmsg%d/name", rpmsg_idx);

	return read_sysfs_attr(path, buf, buflen);
}

/*
 * Find the /dev/rpmsgX endpoint device that matches the given
 * endpoint name.
 *
 * After RPMSG_CREATE_EPT_IOCTL succeeds, a new /dev/rpmsgX appears.
 * We scan /sys/class/rpmsg/rpmsgX/name for each device and compare
 * with our target endpoint name. This correctly handles the case
 * where multiple endpoints exist concurrently:
 *
 *   Example: two threads each create different endpoints:
 *     Thread A: RPMSG_CREATE_EPT_IOCTL → /dev/rpmsg0 (name="rpmsg-echo-test")
 *     Thread B: RPMSG_CREATE_EPT_IOCTL → /dev/rpmsg1 (name="rpmsg-user")
 *
 *   Each thread reads sysfs to find its own /dev/rpmsgX by name,
 *   so they never accidentally open the wrong endpoint.
 */
static int find_rpmsg_ept_by_name(const char *target_name)
{
	char path[64];
	char sysfs_name[64];
	int fd;
	int i;

	for (i = 0; i < 10; i++) {
		/* Read sysfs name attribute to identify this endpoint */
		if (read_sysfs_name(i, sysfs_name, sizeof(sysfs_name)) < 0)
			continue;

		/* Match against our target endpoint name */
		if (strcmp(sysfs_name, target_name) != 0)
			continue;

		/* Found matching endpoint — open the device */
		snprintf(path, sizeof(path), "/dev/rpmsg%d", i);
		fd = open(path, O_RDWR);
		if (fd >= 0) {
			printf("[%s] found endpoint device %s (name=%s)\n",
			       target_name, path, sysfs_name);
			return fd;
		}
	}

	printf("[%s] no /dev/rpmsg endpoint device with this name\n",
	       target_name);
	printf("[%s] (should not happen if RPMSG_CREATE_EPT_IOCTL succeeded)\n",
	       target_name);
	return -1;
}

/*
 * Run a full echo test against one endpoint.  Thread-safe: each invocation
 * opens its own control fd, creates its own endpoint, and drives its own
 * echo loop.  Results are written back into the @t struct.
 *
 * Verbosity: the first message's TX/RX is printed (to confirm the echo
 * path works); subsequent messages are run silently, only errors are
 * printed.  A summary line is printed at the end.
 */
static void *run_ept_test(void *arg)
{
	struct ept_test *t = (struct ept_test *)arg;
	int ctrl_fd = -1;
	int ept_fd = -1;
	struct rpmsg_endpoint_info ept_info;
	char send_buf[MAX_MSG_SIZE];
	char recv_buf[MAX_MSG_SIZE + 1];	/* +1 for null terminator */
	int i, ret;
	struct timeval tv_start, tv_end;

	t->completed = 0;
	t->ok = 0;
	t->total_ms = 0.0;

	printf("[%s] starting: %d messages x %d bytes\n",
	       t->name, t->num, t->msg_size);

	/* ── Step 1: Open the control device ─────────────────────────── */
	ctrl_fd = find_rpmsg_ctrl_dev(t->name);
	if (ctrl_fd < 0)
		return NULL;

	/* ── Step 2: Create endpoint via ioctl on control device ─────── */
	/*
	 * RPMSG_CREATE_EPT_IOCTL tells the kernel rpmsg_char driver to:
	 *   a) Create a new rpmsg endpoint with the given name/src/dst
	 *   b) Create a new /dev/rpmsgX character device for that endpoint
	 *
	 * The name must match a service announced by AliOS (C906L) via the
	 * rpmsg name service (VIRTIO_RPMSG_F_NS feature).
	 * dst = RPMSG_ADDR_ANY means we accept the address AliOS assigned
	 * when it announced the service.
	 */
	memset(&ept_info, 0, sizeof(ept_info));
	strncpy(ept_info.name, t->name, sizeof(ept_info.name) - 1);
	ept_info.src = RPMSG_ADDR_ANY;
	ept_info.dst = RPMSG_ADDR_ANY;

	ret = ioctl(ctrl_fd, RPMSG_CREATE_EPT_IOCTL, &ept_info);
	if (ret < 0) {
		printf("[%s] RPMSG_CREATE_EPT_IOCTL failed: %s\n",
		       t->name, strerror(errno));
		printf("[%s]   (AliOS may not have announced \"%s\")\n",
		       t->name, t->name);
		close(ctrl_fd);
		return NULL;
	}

	printf("[%s] endpoint created: src=0x%x, dst=0x%x\n",
	       t->name, ept_info.src, ept_info.dst);

	/*
	 * After ioctl succeeds, keep ctrl_fd open: closing it would destroy
	 * the endpoint (and /dev/rpmsgX would disappear).  We open the newly
	 * created /dev/rpmsgX endpoint device for actual read/write comms,
	 * identified by the sysfs "name" attribute so we open the correct
	 * device even when other endpoints exist concurrently.
	 */

	/* ── Step 3: Open the endpoint device (by name match) ────────── */
	ept_fd = find_rpmsg_ept_by_name(t->name);
	if (ept_fd < 0) {
		close(ctrl_fd);
		return NULL;
	}

	/* ── Step 4: Echo test — send/receive via endpoint device ────── */
	gettimeofday(&tv_start, NULL);

	for (i = 0; i < t->num; i++) {
		/* Prepare send buffer; fill entire payload so memcmp is
		 * well-defined (no uninitialized bytes). */
		memset(send_buf, 0, t->msg_size);
		snprintf(send_buf, t->msg_size, "%s:msg_%d", t->name, i);

		/* Send message via endpoint device */
		ret = write(ept_fd, send_buf, t->msg_size);
		if (ret < 0) {
			printf("[%s] write #%d failed: %s\n",
			       t->name, i, strerror(errno));
			break;
		}

		/* Read echoed response via endpoint device */
		ret = read(ept_fd, recv_buf, sizeof(recv_buf) - 1);
		if (ret < 0) {
			printf("[%s] read #%d failed: %s\n",
			       t->name, i, strerror(errno));
			break;
		}
		recv_buf[ret] = '\0';

		/* Print the first message to confirm the echo path */
		if (i == 0)
			printf("[%s] TX #%d: %d bytes \"%s\"  RX: %d bytes \"%s\"\n",
			       t->name, i, t->msg_size, send_buf, ret, recv_buf);

		/* Verify echo matches what we sent */
		if (ret != t->msg_size ||
		    memcmp(send_buf, recv_buf, t->msg_size) != 0) {
			printf("[%s] echo mismatch at message #%d! "
			       "(sent %d bytes, recv %d bytes)\n",
			       t->name, i, t->msg_size, ret);
			break;
		}
	}

	gettimeofday(&tv_end, NULL);
	t->completed = i;
	t->ok = (i == t->num);
	t->total_ms = (tv_end.tv_sec - tv_start.tv_sec) * 1000.0 +
		      (tv_end.tv_usec - tv_start.tv_usec) / 1000.0;

	printf("[%s] done: %d/%d messages (%s) in %.2f ms\n",
	       t->name, t->completed, t->num, t->ok ? "PASS" : "FAIL",
	       t->total_ms);

	/* ── Cleanup ─────────────────────────────────────────────────── */
	close(ept_fd);
	close(ctrl_fd);
	return NULL;
}

/*
 * Print a result block for one endpoint.
 */
static void print_result(const struct ept_test *t)
{
	printf("--- %s ---\n", t->name);
	printf("  messages : %d / %d\n", t->completed, t->num);
	printf("  result   : %s\n", t->ok ? "PASS" : "FAIL");
	printf("  total    : %.2f ms\n", t->total_ms);
	if (t->completed > 0) {
		printf("  avg RTT  : %.2f ms/msg\n", t->total_ms / t->completed);
		printf("  throughput: %.2f KB/s\n",
		       (double)(t->completed * t->msg_size * 2) /
		       (t->total_ms / 1000.0) / 1024.0);
	}
}

/*
 * Case 4: two threads sharing ONE endpoint device (/dev/rpmsgX) for both
 * send and receive.  The eptdev has a single receive queue shared by all
 * readers, so a write+read pair from one thread must be atomic — otherwise
 * thread A's read could dequeue thread B's response.  A mutex guards the
 * round-trip so each thread retrieves its own echo.
 *
 * This exercises the rpmsg_char driver's per-eptdev queue/spinlock under
 * concurrent access, and the AliOS send-to-sender (sendto(src)) echo path
 * for multiple senders on one endpoint.
 */
struct shared_ept_thread {
	int fd;                  /* shared /dev/rpmsgX */
	pthread_mutex_t *lock;   /* guards write+read round-trip */
	int thread_id;
	int msg_size;
	int num;

	/* results (written by run_shared_ept_thread) */
	int completed;
	int ok;
	double total_ms;
};

static void *run_shared_ept_thread(void *arg)
{
	struct shared_ept_thread *st = (struct shared_ept_thread *)arg;
	char send_buf[MAX_MSG_SIZE];
	char recv_buf[MAX_MSG_SIZE + 1];
	int i, ret;
	struct timeval tv_start, tv_end;

	st->completed = 0;
	st->ok = 0;
	st->total_ms = 0.0;

	printf("[T%d] starting: %d messages x %d bytes (shared ept)\n",
	       st->thread_id, st->num, st->msg_size);

	gettimeofday(&tv_start, NULL);

	for (i = 0; i < st->num; i++) {
		memset(send_buf, 0, st->msg_size);
		/* Tag with thread id so we can verify we got our own echo back. */
		snprintf(send_buf, st->msg_size, "T%d:msg_%d", st->thread_id, i);

		/* Atomic round-trip: hold the lock across write+read so this
		 * thread reads its own response, not the other thread's. */
		pthread_mutex_lock(st->lock);
		ret = write(st->fd, send_buf, st->msg_size);
		if (ret < 0) {
			printf("[T%d] write #%d failed: %s\n",
			       st->thread_id, i, strerror(errno));
			pthread_mutex_unlock(st->lock);
			break;
		}
		ret = read(st->fd, recv_buf, sizeof(recv_buf) - 1);
		pthread_mutex_unlock(st->lock);
		if (ret < 0) {
			printf("[T%d] read #%d failed: %s\n",
			       st->thread_id, i, strerror(errno));
			break;
		}
		recv_buf[ret] = '\0';

		if (i == 0)
			printf("[T%d] TX #%d: \"%s\"  RX: \"%s\"\n",
			       st->thread_id, i, send_buf, recv_buf);

		/* Verify we got our own echo back (tag must match). */
		if (ret != st->msg_size ||
		    memcmp(send_buf, recv_buf, st->msg_size) != 0) {
			printf("[T%d] echo mismatch #%d (sent %d, recv %d)\n",
			       st->thread_id, i, st->msg_size, ret);
			break;
		}
	}

	gettimeofday(&tv_end, NULL);
	st->completed = i;
	st->ok = (i == st->num);
	st->total_ms = (tv_end.tv_sec - tv_start.tv_sec) * 1000.0 +
		       (tv_end.tv_usec - tv_start.tv_usec) / 1000.0;

	printf("[T%d] done: %d/%d (%s) in %.2f ms\n",
	       st->thread_id, st->completed, st->num,
	       st->ok ? "PASS" : "FAIL", st->total_ms);
	return NULL;
}

static void usage(const char *prog)
{
	printf("Usage: %s <case> [msg_size] [num_messages]\n", prog);
	printf("  case:\n");
	printf("    1 - test endpoint \"%s\"\n", EPT_NAME_ECHO);
	printf("    2 - test endpoint \"%s\"\n", EPT_NAME_USER);
	printf("    3 - test both endpoints simultaneously (two threads)\n");
	printf("    4 - two threads sharing ONE \"%s\" endpoint (send+recv)\n",
	       EPT_NAME_ECHO);
	printf("  msg_size     : default %d, max %d\n",
	       DEFAULT_MSG_SIZE, MAX_MSG_SIZE);
	printf("  num_messages : default %d\n", DEFAULT_NUM_MESSAGES);
	printf("Prerequisites: AliOS must announce the endpoint name(s) for the\n");
	printf("  chosen case via the rpmsg name service.\n");
}

int main(int argc, char *argv[])
{
	int test_case;
	int msg_size = DEFAULT_MSG_SIZE;
	int num = DEFAULT_NUM_MESSAGES;

	if (argc < 2) {
		usage(argv[0]);
		return 1;
	}

	test_case = atoi(argv[1]);
	if (argc > 2)
		msg_size = atoi(argv[2]);
	if (argc > 3)
		num = atoi(argv[3]);
	if (msg_size <= 0 || msg_size > MAX_MSG_SIZE)
		msg_size = DEFAULT_MSG_SIZE;
	if (num <= 0)
		num = DEFAULT_NUM_MESSAGES;

	switch (test_case) {
	case 1: {
		struct ept_test t = {
			.name = EPT_NAME_ECHO,
			.msg_size = msg_size,
			.num = num,
		};
		run_ept_test(&t);
		printf("\n=== Result ===\n");
		print_result(&t);
		return t.ok ? 0 : 1;
	}
	case 2: {
		struct ept_test t = {
			.name = EPT_NAME_USER,
			.msg_size = msg_size,
			.num = num,
		};
		run_ept_test(&t);
		printf("\n=== Result ===\n");
		print_result(&t);
		return t.ok ? 0 : 1;
	}
	case 3: {
		struct ept_test ta = {
			.name = EPT_NAME_ECHO,
			.msg_size = msg_size,
			.num = num,
		};
		struct ept_test tb = {
			.name = EPT_NAME_USER,
			.msg_size = msg_size,
			.num = num,
		};
		pthread_t tha, thb;

		printf("Starting simultaneous test on \"%s\" + \"%s\"\n",
		       EPT_NAME_ECHO, EPT_NAME_USER);

		pthread_create(&tha, NULL, run_ept_test, &ta);
		pthread_create(&thb, NULL, run_ept_test, &tb);
		pthread_join(tha, NULL);
		pthread_join(thb, NULL);

		printf("\n=== Results (simultaneous) ===\n");
		print_result(&ta);
		print_result(&tb);
		printf("Overall: %s\n", (ta.ok && tb.ok) ? "PASS" : "FAIL");
		return (ta.ok && tb.ok) ? 0 : 1;
	}
	case 4: {
		int ctrl_fd = -1, ept_fd = -1;
		struct rpmsg_endpoint_info ept_info;
		pthread_mutex_t lock;
		struct shared_ept_thread sa, sb;
		pthread_t tha, thb;
		int ret;

		printf("Starting shared-ept test: 2 threads on \"%s\"\n",
		       EPT_NAME_ECHO);

		/* Open one control device and create ONE endpoint shared by both
		 * threads.  Both threads write/read the same /dev/rpmsgX fd. */
		ctrl_fd = find_rpmsg_ctrl_dev(EPT_NAME_ECHO);
		if (ctrl_fd < 0)
			return 1;

		memset(&ept_info, 0, sizeof(ept_info));
		strncpy(ept_info.name, EPT_NAME_ECHO, sizeof(ept_info.name) - 1);
		ept_info.src = RPMSG_ADDR_ANY;
		ept_info.dst = RPMSG_ADDR_ANY;
		ret = ioctl(ctrl_fd, RPMSG_CREATE_EPT_IOCTL, &ept_info);
		if (ret < 0) {
			printf("RPMSG_CREATE_EPT_IOCTL failed: %s\n",
			       strerror(errno));
			close(ctrl_fd);
			return 1;
		}

		ept_fd = find_rpmsg_ept_by_name(EPT_NAME_ECHO);
		if (ept_fd < 0) {
			close(ctrl_fd);
			return 1;
		}

		pthread_mutex_init(&lock, NULL);
		memset(&sa, 0, sizeof(sa));
		sa.fd = ept_fd; sa.lock = &lock; sa.thread_id = 0;
		sa.msg_size = msg_size; sa.num = num;
		memset(&sb, 0, sizeof(sb));
		sb.fd = ept_fd; sb.lock = &lock; sb.thread_id = 1;
		sb.msg_size = msg_size; sb.num = num;

		pthread_create(&tha, NULL, run_shared_ept_thread, &sa);
		pthread_create(&thb, NULL, run_shared_ept_thread, &sb);
		pthread_join(tha, NULL);
		pthread_join(thb, NULL);
		pthread_mutex_destroy(&lock);

		printf("\n=== Results (shared ept) ===\n");
		printf("--- T0 ---  %d/%d %s  %.2f ms\n", sa.completed, sa.num,
		       sa.ok ? "PASS" : "FAIL", sa.total_ms);
		printf("--- T1 ---  %d/%d %s  %.2f ms\n", sb.completed, sb.num,
		       sb.ok ? "PASS" : "FAIL", sb.total_ms);
		printf("Overall: %s\n", (sa.ok && sb.ok) ? "PASS" : "FAIL");

		close(ept_fd);
		close(ctrl_fd);
		return (sa.ok && sb.ok) ? 0 : 1;
	}
	default:
		usage(argv[0]);
		return 1;
	}
}