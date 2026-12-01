
#include <sys/ioctl.h>
#include "isp_debug.h"
#include "isp_ioctl.h"

static int get_tun_addr(int pipe, uint32_t id, void *ptr, uint32_t size)
{
	static void *post_cfg_buf[VI_MAX_PIPE_NUM];

	UNUSED(id);
	UNUSED(size);

	if (post_cfg_buf[pipe] == NULL) {
		post_cfg_buf[pipe] = calloc(1, sizeof(struct sop_vip_isp_post_cfg));
	}

	((struct isp_tuning_cfg *)ptr)->post_addr[pipe] = (uint64_t)post_cfg_buf[pipe];
	((struct isp_tuning_cfg *)ptr)->post_vir[pipe] = post_cfg_buf[pipe];

	return 0;
}

static int get_sts_mem_addr(int pipe, uint32_t id, void *ptr, uint32_t size)
{
	static struct sop_isp_sts_mem *sts_mem[VI_MAX_PIPE_NUM];

	UNUSED(id);

	if (size != sizeof(struct sop_isp_sts_mem) * 2) {
		clog_a("size error, size: %d, %d\n", size, sizeof(struct sop_isp_sts_mem) * 2);
		return -1;
	}

	if (sts_mem[pipe] != NULL) {
		memcpy(ptr, sts_mem[pipe], sizeof(struct sop_isp_sts_mem) * 2);
		return 0;
	}

	sts_mem[pipe] = calloc(1, sizeof(struct sop_isp_sts_mem) * 2);

	for (int i = 0; i < 2; i++) { // pingpong buffer
		sts_mem[pipe][i].raw_num = pipe;

		/*block num x * block num y * block size (34 * 30 * 8(B/block))*/
		size = AE_ZONE_COLUMN * AE_ZONE_ROW * 8;
		/*ae hist size * range * num (4B * 256 * 3)*/
		size += 4 * MAX_HIST_BINS * 3;
		sts_mem[pipe][i].ae_le.size = size;
		sts_mem[pipe][i].ae_le.vir_addr = calloc(1, size);
		sts_mem[pipe][i].ae_le.phy_addr = (uint64_t)sts_mem[pipe][i].ae_le.vir_addr;
		sts_mem[pipe][i].ae_le.raw_num = pipe;

		sts_mem[pipe][i].ae_se.size = size;
		sts_mem[pipe][i].ae_se.vir_addr = calloc(1, size);
		sts_mem[pipe][i].ae_se.phy_addr = (uint64_t)sts_mem[pipe][i].ae_le.vir_addr;
		sts_mem[pipe][i].ae_se.raw_num = pipe;

		/*af size = (block_num_x * block_num_y) << 5*/
		size = (AF_ZONE_COLUMN * AF_ZONE_ROW) << 5;
		sts_mem[pipe][i].af.size = size;
		sts_mem[pipe][i].af.vir_addr = calloc(1, size);
		sts_mem[pipe][i].af.phy_addr = (uint64_t)sts_mem[pipe][i].af.vir_addr;
		sts_mem[pipe][i].af.raw_num = pipe;

		/*lscr hist size 256 * 4 * 3(rgb 3 channel) */
		size = RLSC_HIST_BINS_NUM * 4 * 3;
		sts_mem[pipe][i].lsc_hist.size = size;
		sts_mem[pipe][i].lsc_hist.vir_addr = calloc(1, size);
		sts_mem[pipe][i].lsc_hist.phy_addr = (uint64_t)sts_mem[pipe][i].lsc_hist.vir_addr;
		sts_mem[pipe][i].lsc_hist.raw_num = pipe;

		/* drc hist size 128 * 4*/
		size = DRC_HIST_BINS_NUM * 4;
		sts_mem[pipe][i].drc_hist.size = size;
		sts_mem[pipe][i].drc_hist.vir_addr = calloc(1, size);
		sts_mem[pipe][i].drc_hist.phy_addr = (uint64_t)sts_mem[pipe][i].drc_hist.vir_addr;
		sts_mem[pipe][i].drc_hist.raw_num = pipe;

		/*ldci hist size 256 * 4*/
		size = DCI_HIST_BINS_NUM * 4;
		sts_mem[pipe][i].ldci_hist.size = size;
		sts_mem[pipe][i].ldci_hist.vir_addr = calloc(1, size);
		sts_mem[pipe][i].ldci_hist.phy_addr = (uint64_t)sts_mem[pipe][i].ldci_hist.vir_addr;
		sts_mem[pipe][i].ldci_hist.raw_num = pipe;
	}

	memcpy(ptr, sts_mem[pipe], sizeof(struct sop_isp_sts_mem) * 2);

	return 0;
}

int isp_ioctl_set_ptr(int pipe, uint32_t id, void *ptr, uint32_t size)
{
	UNUSED(pipe);
	UNUSED(id);
	UNUSED(ptr);
	UNUSED(size);

	return 0;
}

int isp_ioctl_get_ptr(int pipe, uint32_t id, void *ptr, uint32_t size)
{
	switch (id) {
	case VI_IOCTL_GET_TUN_ADDR: {
		clog_i("get tuning buffer addr, id: %d\n", id);
		get_tun_addr(pipe, id, ptr, size);
	} break;
	case VI_IOCTL_STS_MEM: {
		clog_i("get sts mem addr, id: %d\n", id);
		get_sts_mem_addr(pipe, id, ptr, size);
	} break;
	default:
		break;
	}

	return 0;
}

int isp_ioctl_set_value(int pipe, uint32_t id, uint32_t val, uint32_t *out_val)
{
	UNUSED(pipe);
	UNUSED(id);
	UNUSED(val);
	UNUSED(out_val);

	return 0;
}

int isp_ioctl_get_value(int pipe, uint32_t id, uint32_t val, uint32_t *out_val)
{
	UNUSED(pipe);
	UNUSED(id);
	UNUSED(val);
	UNUSED(out_val);

	return 0;
}
