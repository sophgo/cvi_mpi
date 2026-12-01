#ifndef _ISP_RAW_UTILS_H_
#define _ISP_RAW_UTILS_H_

typedef struct _ISP_DMA_CPY2D_PARAM
{
	unsigned long long src_addr;
	unsigned long long dst_addr;
	int src_w;
	int src_h;
	int src_stride;
	int dst_stride;
	int data_type;
} ISP_DMA_CPY2D_PARAM;

int isp_raw_utils_dma_init(void);
int isp_raw_utils_dma_deinit(void);
int isp_raw_utils_dma_cpy2d(ISP_DMA_CPY2D_PARAM *p_parm);

#endif // _ISP_RAW_UTILS_H_
