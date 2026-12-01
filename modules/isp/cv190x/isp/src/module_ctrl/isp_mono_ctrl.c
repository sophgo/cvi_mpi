/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_mono_ctrl.c
 * Description:
 *
 */

#include "cvi_comm_isp.h"
#include "isp_main_local.h"
#include "isp_debug.h"
#include "isp_defines.h"
#include "isp_ioctl.h"

#include "isp_tun_buf_ctrl.h"
#include "isp_interpolate.h"

#include "isp_mono_ctrl.h"
#include "isp_mgr_buf.h"

static CVI_S32 isp_mono_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_mono_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_mono_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_mono_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_mono_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl mono_mod = {
	.init = isp_mono_ctrl_init,
	.uninit = isp_mono_ctrl_uninit,
	.suspend = isp_mono_ctrl_suspend,
	.resume = isp_mono_ctrl_resume,
	.ctrl = isp_mono_ctrl_ctrl
};

static CVI_S32 isp_mono_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_mono_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
// static CVI_S32 isp_mono_ctrl_process(VI_PIPE ViPipe);
static CVI_S32 isp_mono_ctrl_postprocess(VI_PIPE ViPipe);

static CVI_S32 isp_mono_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mono_ctrl_runtime *runtime = _get_mono_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_mono_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_mono_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_mono_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_mono_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mono_ctrl_runtime *runtime = _get_mono_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_mono_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassMono;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassMono = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_mono_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_mono_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	#if 0
	ret = isp_mono_ctrl_process(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;
	#endif

	ret = isp_mono_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_mono_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mono_ctrl_runtime *runtime = _get_mono_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_MONO_ATTR_S *mono_attr = NULL;

	isp_mono_ctrl_get_mono_attr(ViPipe, &mono_attr);

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(mono_attr->UpdateInterval, 1);

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0));

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	// No need to update parameters if disable. Because its meaningless
	if (!mono_attr->Enable || runtime->is_module_bypass)
		return ret;

	// ParamIn
	// ParamOut

	runtime->process_updated = CVI_TRUE;

	UNUSED(algoResult);

	return ret;
}

#if 0
static CVI_S32 isp_mono_ctrl_process(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mono_ctrl_runtime *runtime = _get_mono_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (runtime->process_updated == CVI_FALSE)
		return ret;

	ret = isp_algo_mono_main(
		(struct mono_param_in *)&runtime->mono_param_in,
		(struct mono_param_out *)&runtime->mono_param_out
	);

	runtime->process_updated = CVI_FALSE;

	return ret;
}
#endif

static CVI_S32 isp_mono_ctrl_postprocess(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;

	struct isp_mono_ctrl_runtime *runtime = _get_mono_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_tnr_config *tnr_cfg =
		(struct sop_vip_isp_tnr_config *)&(post_addr->tun_cfg[tun_idx].tnr_cfg);

	struct sop_vip_isp_tnr_tun_cfg *tnr_burst = &tnr_cfg->burst_cfg;

	const ISP_MONO_ATTR_S *mono_attr = NULL;

	isp_mono_ctrl_get_mono_attr(ViPipe, &mono_attr);

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	if (is_postprocess_update == CVI_TRUE) {
		tnr_cfg->update = 1;

		if (mono_attr->Enable && !runtime->is_module_bypass) {
			tnr_cfg->tnr_enable = 1;
			tnr_cfg->force_mono_enable = 1;
			tnr_burst->matf_3.bits.mono_value = 128;
		} else {
			tnr_cfg->force_mono_enable = 0;
			tnr_burst->matf_3.bits.mono_value = 0;
		}
	}

	runtime->postprocess_updated = CVI_FALSE;

	return ret;
}


