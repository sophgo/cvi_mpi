/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_crosstalk_ctrl.c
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

#include "isp_crosstalk_ctrl.h"
#include "isp_mgr_buf.h"

static CVI_S32 isp_crosstalk_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_crosstalk_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_crosstalk_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_crosstalk_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_crosstalk_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl crosstalk_mod = {
	.init = isp_crosstalk_ctrl_init,
	.uninit = isp_crosstalk_ctrl_uninit,
	.suspend = isp_crosstalk_ctrl_suspend,
	.resume = isp_crosstalk_ctrl_resume,
	.ctrl = isp_crosstalk_ctrl_ctrl
};

static CVI_S32 isp_crosstalk_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_crosstalk_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
// static CVI_S32 isp_crosstalk_ctrl_process(VI_PIPE ViPipe);
static CVI_S32 isp_crosstalk_ctrl_postprocess(VI_PIPE ViPipe);

static CVI_S32 isp_crosstalk_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_crosstalk_ctrl_runtime *runtime = _get_crosstalk_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_crosstalk_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_crosstalk_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_crosstalk_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_crosstalk_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_crosstalk_ctrl_runtime *runtime = _get_crosstalk_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_crosstalk_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassCrosstalk;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassCrosstalk = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_crosstalk_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_crosstalk_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	#if 0
	ret = isp_crosstalk_ctrl_process(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;
	#endif

	ret = isp_crosstalk_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_crosstalk_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_crosstalk_ctrl_runtime *runtime = _get_crosstalk_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_CROSSTALK_ATTR_S *crosstalk_attr = NULL;

	isp_crosstalk_ctrl_get_crosstalk_attr(ViPipe, &crosstalk_attr);

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(crosstalk_attr->UpdateInterval, 1);

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0));

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	// No need to update parameters if disable. Because its meaningless
	if (!crosstalk_attr->Enable || runtime->is_module_bypass)
		return ret;

	if (crosstalk_attr->enOpType == OP_TYPE_MANUAL) {
		#define MANUAL(_attr, _param) \
		runtime->_attr._param = _attr->stManual._param

		MANUAL(crosstalk_attr, Strength);

		#undef MANUAL
	} else {
		#define AUTO(_attr, _param, type) \
		runtime->_attr._param = INTERPOLATE_LINEAR(ViPipe, type, _attr->stAuto._param)

		AUTO(crosstalk_attr, Strength, INTPLT_POST_ISO);

		#undef AUTO
	}

	// ParamIn

	// ParamOut

	runtime->process_updated = CVI_TRUE;

	UNUSED(algoResult);

	return ret;
}

#if 0
static CVI_S32 isp_crosstalk_ctrl_process(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_crosstalk_ctrl_runtime *runtime = _get_crosstalk_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (runtime->process_updated == CVI_FALSE)
		return ret;

	ret = isp_algo_crosstalk_main(
		(struct crosstalk_param_in *)&runtime->crosstalk_param_in,
		(struct crosstalk_param_out *)&runtime->crosstalk_param_out
	);

	runtime->process_updated = CVI_FALSE;

	return ret;
}
#endif

static CVI_S32 isp_crosstalk_ctrl_postprocess(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_crosstalk_ctrl_runtime *runtime = _get_crosstalk_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_ge_config *ge_cfg =
							(struct sop_vip_isp_ge_config *)&(post_addr->tun_cfg[tun_idx].ge_cfg);

	struct sop_vip_isp_ge_tun_cfg *burst_cfg = &(ge_cfg->burst_cfg);

	const ISP_CROSSTALK_ATTR_S *crosstalk_attr = NULL;

	isp_crosstalk_ctrl_get_crosstalk_attr(ViPipe, &crosstalk_attr);

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	if (is_postprocess_update == CVI_FALSE) {
		ge_cfg->update = 0;
	} else {
		ge_cfg->update = 1;
		ge_cfg->ge_enable = crosstalk_attr->Enable && !runtime->is_module_bypass;

		burst_cfg->ge_config.bits.ge_strength = runtime->crosstalk_attr.Strength;
		burst_cfg->ge_config.bits.ge_combineweight = 4;

		burst_cfg->ge_threshold0.bits.ge_thre1 = crosstalk_attr->GrGbDiffThreSec[0];
		burst_cfg->ge_threshold0.bits.ge_thre2 = crosstalk_attr->GrGbDiffThreSec[1];
		burst_cfg->ge_threshold1.bits.ge_thre3 = crosstalk_attr->GrGbDiffThreSec[2];
		burst_cfg->ge_threshold1.bits.ge_thre4 = crosstalk_attr->GrGbDiffThreSec[3];
		burst_cfg->ge_threshold1_0.bits.ge_thre11 = crosstalk_attr->FlatThre[0];
		burst_cfg->ge_threshold1_0.bits.ge_thre21 = crosstalk_attr->FlatThre[1];
		burst_cfg->ge_threshold1_1.bits.ge_thre31 = crosstalk_attr->FlatThre[2];
		burst_cfg->ge_threshold1_1.bits.ge_thre41 = crosstalk_attr->FlatThre[3];
		burst_cfg->ge_threshold2_0.bits.ge_thre12 = 128;
		burst_cfg->ge_threshold2_0.bits.ge_thre22 = 192;
		burst_cfg->ge_threshold2_1.bits.ge_thre32 = 224;
		burst_cfg->ge_threshold2_1.bits.ge_thre42 = 256;
	}

	runtime->postprocess_updated = CVI_FALSE;
	return ret;
}

