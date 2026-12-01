/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_tun_buf_ctrl.c
 * Description:
 *
 */

#include "stdio.h"
#include "stdlib.h"
#include <errno.h>

#include "cvi_sys.h"
#include "isp_debug.h"
#include "isp_main_local.h"
#include "isp_ioctl.h"
#include "isp_defines.h"
#include "isp_mgr_buf.h"
#include "isp_tun_buf_ctrl.h"

static CVI_VOID *post_vir[VI_MAX_PIPE_NUM];

static struct isp_tun_buf_ctrl_runtime  *_get_tun_buf_ctrl_runtime(VI_PIPE ViPipe);

static CVI_S32 isp_tuningBuf_map(VI_PIPE ViPipe);
static CVI_S32 isp_tuningBuf_unmap(VI_PIPE ViPipe);
static CVI_S32 add_tun_buf_idx(VI_PIPE ViPipe);
//static CVI_S32 isp_tun_buf_invalid(VI_PIPE ViPipe);
static CVI_S32 isp_tun_buf_flush(VI_PIPE ViPipe);

struct sop_vip_isp_post_cfg *get_post_tuning_buf_addr(VI_PIPE ViPipe)
{
	CVI_U8 idx = VIPIPE_TO_IDX(ViPipe);

	return (struct sop_vip_isp_post_cfg *)(post_vir[idx]);
}

CVI_U32 get_tuning_buf_idx(VI_PIPE ViPipe)
{
	struct isp_tun_buf_ctrl_runtime *runtime = _get_tun_buf_ctrl_runtime(ViPipe);

	return runtime->widx;
}

CVI_S32 isp_tun_buf_ctrl_init(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_tun_buf_ctrl_runtime *runtime = _get_tun_buf_ctrl_runtime(ViPipe);

	if (!runtime->is_init) {
		runtime->widx = 1;
		runtime->ridx = 0;

		runtime->post_addr = 0;
	}

	struct isp_tuning_cfg tun_buf_info;

	isp_ioctl_get_ptr(ViPipe, VI_IOCTL_GET_TUN_ADDR, &tun_buf_info, sizeof(struct isp_tuning_cfg));

	runtime->post_addr = tun_buf_info.post_addr[ViPipe];

	ret = isp_tuningBuf_map(ViPipe);

	runtime->is_init = CVI_TRUE;

	return ret;
}

CVI_S32 isp_tun_buf_ctrl_uninit(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_tun_buf_ctrl_runtime *runtime = _get_tun_buf_ctrl_runtime(ViPipe);

	runtime->widx = 1;
	runtime->ridx = 0;

	ret = isp_tuningBuf_unmap(ViPipe);

	runtime->is_init = CVI_FALSE;

	return ret;
}

CVI_S32 isp_tun_buf_ctrl_frame_done(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	post_addr->tun_update[tun_idx] = 1;

	add_tun_buf_idx(ViPipe);
	isp_tun_buf_flush(ViPipe);

	return ret;
}

static CVI_S32 isp_tuningBuf_map(VI_PIPE ViPipe)
{
	struct isp_tun_buf_ctrl_runtime *runtime = _get_tun_buf_ctrl_runtime(ViPipe);

	CVI_U8 idx = VIPIPE_TO_IDX(ViPipe);

	post_vir[idx] = CVI_SYS_MmapCache(runtime->post_addr, sizeof(struct sop_vip_isp_post_cfg));

	return CVI_SUCCESS;
}

static CVI_S32 isp_tuningBuf_unmap(VI_PIPE ViPipe)
{
	CVI_U8 idx = VIPIPE_TO_IDX(ViPipe);

	CVI_SYS_Munmap(post_vir[idx], sizeof(struct sop_vip_isp_post_cfg));

	return CVI_SUCCESS;
}

//static CVI_S32 isp_tun_buf_invalid(VI_PIPE ViPipe)
//{
//	struct isp_tun_buf_ctrl_runtime *runtime = _get_tun_buf_ctrl_runtime(ViPipe);
//
//	CVI_U8 idx = VIPIPE_TO_IDX(ViPipe);
//
//	CVI_SYS_IonInvalidateCache(runtime->post_addr, post_vir[idx], sizeof(struct sop_vip_isp_post_cfg));
//
//	return CVI_SUCCESS;
//}

static CVI_S32 isp_tun_buf_flush(VI_PIPE ViPipe)
{
	struct isp_tun_buf_ctrl_runtime *runtime = _get_tun_buf_ctrl_runtime(ViPipe);

	CVI_U8 idx = VIPIPE_TO_IDX(ViPipe);

	CVI_SYS_IonFlushCache(runtime->post_addr, post_vir[idx], sizeof(struct sop_vip_isp_post_cfg));

	return CVI_SUCCESS;
}

static CVI_S32 add_tun_buf_idx(VI_PIPE ViPipe)
{
	struct isp_tun_buf_ctrl_runtime *runtime = _get_tun_buf_ctrl_runtime(ViPipe);

	runtime->ridx = runtime->widx;
	runtime->widx = RING_ADD(runtime->widx, 1, MAX_TUNING_BUF_NUM);

	struct sop_vip_isp_post_cfg *post_tun_buf_addr;

	post_tun_buf_addr = get_post_tuning_buf_addr(ViPipe);

	post_tun_buf_addr->tun_idx = runtime->ridx;

	return CVI_SUCCESS;
}

static struct isp_tun_buf_ctrl_runtime  *_get_tun_buf_ctrl_runtime(VI_PIPE ViPipe)
{
	CVI_BOOL isVipipeValid = ((ViPipe >= 0) && (ViPipe < VI_MAX_PIPE_NUM));

	if (!isVipipeValid) {
		ISP_LOG_WARNING("Wrong ViPipe(%d)\n", ViPipe);
		return NULL;
	}

	struct isp_tun_buf_ctrl_runtime *runtime = CVI_NULL;

	isp_mgr_buf_get_tun_buf_ctrl_runtime_addr(ViPipe, (CVI_VOID *) &runtime);

	return runtime;
}
