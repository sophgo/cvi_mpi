
#include <sys/ioctl.h>
#include "isp_debug.h"
#include "isp_ioctl.h"

int isp_ioctl_set_ptr(int pipe, uint32_t id, void *ptr, uint32_t size)
{
	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(pipe, pstIspCtx);
	struct vi_ext_control ec1;

	memset(&ec1, 0, sizeof(ec1));

	ec1.id = id;
	ec1.ptr = ptr;
	ec1.size = size;
	ec1.sdk_cfg.pipe = pipe;

	if (ioctl(pstIspCtx->ispDevFd, VI_IOC_S_CTRL, &ec1) < 0) {
		ISP_IOCTL_ERR(pstIspCtx->ispDevFd, ec1);
		return -1;
	}

	return 0;
}

int isp_ioctl_set_value(int pipe, uint32_t id, uint32_t val, uint32_t *out_val)
{
	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(pipe, pstIspCtx);
	struct vi_ext_control ec1;

	memset(&ec1, 0, sizeof(ec1));

	ec1.id = id;
	ec1.value = val;
	ec1.sdk_cfg.pipe = pipe;

	if (ioctl(pstIspCtx->ispDevFd, VI_IOC_S_CTRL, &ec1) < 0) {
		ISP_IOCTL_ERR(pstIspCtx->ispDevFd, ec1);
		return -1;
	}

	if (out_val != CVI_NULL) {
		*out_val = ec1.value;
	}

	return 0;
}

int isp_ioctl_get_ptr(int pipe, uint32_t id, void *ptr, uint32_t size)
{
	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(pipe, pstIspCtx);
	struct vi_ext_control ec1;

	memset(&ec1, 0, sizeof(ec1));

	ec1.id = id;
	ec1.ptr = ptr;
	ec1.size = size;
	ec1.sdk_cfg.pipe = pipe;

	if (ioctl(pstIspCtx->ispDevFd, VI_IOC_G_CTRL, &ec1) < 0) {
		ISP_IOCTL_ERR(pstIspCtx->ispDevFd, ec1);
		return -1;
	}

	return 0;
}

int isp_ioctl_get_value(int pipe, uint32_t id, uint32_t val, uint32_t *out_val)
{
	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(pipe, pstIspCtx);
	struct vi_ext_control ec1;

	memset(&ec1, 0, sizeof(ec1));

	ec1.id = id;
	ec1.value = val;
	ec1.sdk_cfg.pipe = pipe;

	if (ioctl(pstIspCtx->ispDevFd, VI_IOC_G_CTRL, &ec1) < 0) {
		ISP_IOCTL_ERR(0, ec1);
		return -1;
	}

	if (out_val != CVI_NULL) {
		*out_val = ec1.value;
	}

	return 0;
}
