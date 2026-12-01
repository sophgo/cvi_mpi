#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>

#include <cvi_sys.h>
#include "isp_raw_utils.h"

#define LOGOUT(fmt, arg...) printf("[ISP RAW UTILS] %s,%d: " fmt, __func__, __LINE__, ##arg)

int isp_raw_utils_dma_init(void)
{
	/* No longer need dlopen - TDMA is now handled by kernel driver via CVI_SYS_TDMACopy2D */
	return 0;
}

int isp_raw_utils_dma_deinit(void)
{
	return 0;
}

int isp_raw_utils_dma_cpy2d(ISP_DMA_CPY2D_PARAM *p_parm)
{
	CVI_TDMA_2D_S tdma_param = { 0 };

	tdma_param.paddr_src = p_parm->src_addr;
	tdma_param.paddr_dst = p_parm->dst_addr;
	tdma_param.h = p_parm->src_h;
	tdma_param.w_bytes = p_parm->src_w;
	tdma_param.stride_bytes_src = p_parm->src_stride;
	tdma_param.stride_bytes_dst = p_parm->dst_stride;

	return CVI_SYS_TDMACopy2D(&tdma_param);
}
