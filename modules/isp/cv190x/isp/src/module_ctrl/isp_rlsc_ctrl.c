/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_rlsc_ctrl.c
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

#include "isp_rlsc_ctrl.h"
#include "isp_mgr_buf.h"

static CVI_S32 isp_rlsc_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_rlsc_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_rlsc_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_rlsc_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_rlsc_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl rlsc_mod = {
	.init = isp_rlsc_ctrl_init,
	.uninit = isp_rlsc_ctrl_uninit,
	.suspend = isp_rlsc_ctrl_suspend,
	.resume = isp_rlsc_ctrl_resume,
	.ctrl = isp_rlsc_ctrl_ctrl
};

static CVI_S32 isp_rlsc_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_rlsc_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_rlsc_ctrl_process(VI_PIPE ViPipe);
static CVI_S32 isp_rlsc_ctrl_postprocess(VI_PIPE ViPipe);

static CVI_S32 isp_rlsc_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	struct isp_rlsc_ctrl_runtime *runtime = _get_rlsc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}


	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_rlsc_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_rlsc_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_rlsc_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_rlsc_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_rlsc_ctrl_runtime *runtime = _get_rlsc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}


	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_rlsc_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassRlsc;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassRlsc = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_rlsc_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_rlsc_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_rlsc_ctrl_process(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_rlsc_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_rlsc_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_rlsc_ctrl_runtime *runtime = _get_rlsc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_RADIAL_SHADING_ATTR_S *rlsc_attr = NULL;
	const ISP_RADIAL_SHADING_GAIN_LUT_ATTR_S *rlsc_gain_attr = NULL;

	isp_rlsc_ctrl_get_radial_shading_attr(ViPipe, &rlsc_attr);
	isp_rlsc_ctrl_get_radial_shading_gain_lut_attr(ViPipe, &rlsc_gain_attr);

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(rlsc_attr->UpdateInterval, 1);

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0));

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	// No need to update parameters if disable. Because its meaningless
	if (!rlsc_attr->Enable || runtime->is_module_bypass)
		return ret;

	if (rlsc_attr->enOpType == OP_TYPE_MANUAL) {
		#define MANUAL(_attr, _param) \
		runtime->_attr._param = _attr->stManual._param

		MANUAL(rlsc_attr, RadiusStr);
		MANUAL(rlsc_attr, NDStr);
		MANUAL(rlsc_attr, NDThr);

		#undef MANUAL
	} else {
		#define AUTO(_attr, _param, type) \
		runtime->_attr._param = INTERPOLATE_LINEAR(ViPipe, type, _attr->stAuto._param)

		AUTO(rlsc_attr, RadiusStr, INTPLT_POST_ISO);
		AUTO(rlsc_attr, NDThr, INTPLT_POST_ISO);
		AUTO(rlsc_attr, NDStr, INTPLT_POST_ISO);

		#undef AUTO
	}

	runtime->rlsc_param_in.radius_str = runtime->rlsc_attr.RadiusStr;
	runtime->rlsc_param_in.window_size = ISP_RLSC_WINDOW_SIZE;

	runtime->rlsc_param_in.rlsc_lut_g = ISP_PTR_CAST_PTR(rlsc_gain_attr->GGain);

	runtime->rlsc_param_out.rlsc_lut_g = ISP_PTR_CAST_PTR(runtime->rlsc_gain_attr.GGain);

	runtime->process_updated = CVI_TRUE;

	return ret;
}

static CVI_S32 isp_rlsc_ctrl_process(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_rlsc_ctrl_runtime *runtime = _get_rlsc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}


	if (runtime->process_updated == CVI_FALSE)
		return ret;

	runtime->process_updated = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_rlsc_ctrl_postprocess(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_rlsc_ctrl_runtime *runtime = _get_rlsc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_lscr_config *rlsc_cfg =
		(struct sop_vip_isp_lscr_config *)&(post_addr->tun_cfg[tun_idx].lscr_cfg);

	struct sop_vip_isp_lscr_tun_cfg *burst_cfg = &(rlsc_cfg->burst_cfg);

	const ISP_RADIAL_SHADING_ATTR_S *rlsc_attr = NULL;
	const ISP_RADIAL_SHADING_GAIN_LUT_ATTR_S *rlsc_gain_attr = NULL;

	isp_rlsc_ctrl_get_radial_shading_attr(ViPipe, &rlsc_attr);
	isp_rlsc_ctrl_get_radial_shading_gain_lut_attr(ViPipe, &rlsc_gain_attr);

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	if (is_postprocess_update == CVI_FALSE) {
		rlsc_cfg->update = 0;
	} else {
		rlsc_cfg->update = 1;
		rlsc_cfg->lscr_enable = rlsc_attr->Enable && !runtime->is_module_bypass;
		rlsc_cfg->norm = rlsc_attr->RadiusScaleRGB;
		rlsc_cfg->centerx = rlsc_attr->CenterX;
		rlsc_cfg->centery = rlsc_attr->CenterY;
		rlsc_cfg->strength = runtime->rlsc_attr.RadiusStr;
		rlsc_cfg->lscr_nd_str = runtime->rlsc_attr.NDStr;
		rlsc_cfg->lscr_nd_thr = runtime->rlsc_attr.NDThr;
		// TODO: add debug mode later in driver
		//rlsc_cfg->reg_lscr_debug = 0;

		burst_cfg->lscr_sc_wrap_6.bits.lsc_radius_ggain0 = rlsc_gain_attr->GGain[0];
		burst_cfg->lscr_sc_wrap_6.bits.lsc_radius_ggain1 = rlsc_gain_attr->GGain[1];
		burst_cfg->lscr_sc_wrap_7.bits.lsc_radius_ggain2 = rlsc_gain_attr->GGain[2];
		burst_cfg->lscr_sc_wrap_7.bits.lsc_radius_ggain3 = rlsc_gain_attr->GGain[3];
		burst_cfg->lscr_sc_wrap_8.bits.lsc_radius_ggain4 = rlsc_gain_attr->GGain[4];
		burst_cfg->lscr_sc_wrap_8.bits.lsc_radius_ggain5 = rlsc_gain_attr->GGain[5];
		burst_cfg->lscr_sc_wrap_9.bits.lsc_radius_ggain6 = rlsc_gain_attr->GGain[6];
		burst_cfg->lscr_sc_wrap_9.bits.lsc_radius_ggain7 = rlsc_gain_attr->GGain[7];
		burst_cfg->lscr_sc_wrap_10.bits.lsc_radius_ggain8 = rlsc_gain_attr->GGain[8];
		burst_cfg->lscr_sc_wrap_10.bits.lsc_radius_ggain9 = rlsc_gain_attr->GGain[9];
		burst_cfg->lscr_sc_wrap_11.bits.lsc_radius_ggain10 = rlsc_gain_attr->GGain[10];
		burst_cfg->lscr_sc_wrap_11.bits.lsc_radius_ggain11 = rlsc_gain_attr->GGain[11];
		burst_cfg->lscr_sc_wrap_12.bits.lsc_radius_ggain12 = rlsc_gain_attr->GGain[12];
		burst_cfg->lscr_sc_wrap_12.bits.lsc_radius_ggain13 = rlsc_gain_attr->GGain[13];
		burst_cfg->lscr_sc_wrap_13.bits.lsc_radius_ggain14 = rlsc_gain_attr->GGain[14];
		burst_cfg->lscr_sc_wrap_13.bits.lsc_radius_ggain15 = rlsc_gain_attr->GGain[15];
		burst_cfg->lscr_sc_wrap_14.bits.lsc_radius_ggain16 = rlsc_gain_attr->GGain[16];
		burst_cfg->lscr_sc_wrap_14.bits.lsc_radius_ggain17 = rlsc_gain_attr->GGain[17];
		burst_cfg->lscr_sc_wrap_15.bits.lsc_radius_ggain18 = rlsc_gain_attr->GGain[18];
		burst_cfg->lscr_sc_wrap_15.bits.lsc_radius_ggain19 = rlsc_gain_attr->GGain[19];
		burst_cfg->lscr_sc_wrap_16.bits.lsc_radius_ggain20 = rlsc_gain_attr->GGain[20];
		burst_cfg->lscr_sc_wrap_16.bits.lsc_radius_ggain21 = rlsc_gain_attr->GGain[21];
		burst_cfg->lscr_sc_wrap_17.bits.lsc_radius_ggain22 = rlsc_gain_attr->GGain[22];
		burst_cfg->lscr_sc_wrap_17.bits.lsc_radius_ggain23 = rlsc_gain_attr->GGain[23];
		burst_cfg->lscr_sc_wrap_18.bits.lsc_radius_ggain24 = rlsc_gain_attr->GGain[24];
		burst_cfg->lscr_sc_wrap_18.bits.lsc_radius_ggain25 = rlsc_gain_attr->GGain[25];
		burst_cfg->lscr_sc_wrap_19.bits.lsc_radius_ggain26 = rlsc_gain_attr->GGain[26];
		burst_cfg->lscr_sc_wrap_19.bits.lsc_radius_ggain27 = rlsc_gain_attr->GGain[27];
		burst_cfg->lscr_sc_wrap_20.bits.lsc_radius_ggain28 = rlsc_gain_attr->GGain[28];
		burst_cfg->lscr_sc_wrap_20.bits.lsc_radius_ggain29 = rlsc_gain_attr->GGain[29];
		burst_cfg->lscr_sc_wrap_21.bits.lsc_radius_ggain30 = rlsc_gain_attr->GGain[30];
		burst_cfg->lscr_sc_wrap_21.bits.lsc_radius_ggain31 = rlsc_gain_attr->GGain[31];
	}

	runtime->postprocess_updated = CVI_FALSE;

	return ret;
}

