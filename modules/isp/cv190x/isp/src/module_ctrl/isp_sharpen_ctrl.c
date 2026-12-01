/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_sharpen_ctrl.c
 * Description:
 *
 */

#include "isp_sharpen_ctrl.h"

#include "cvi_comm_isp.h"
#include "isp_algo_drc.h"
#include "isp_debug.h"
#include "isp_defines.h"
#include "isp_drc_ctrl.h"
#include "isp_interpolate.h"
#include "isp_ioctl.h"
#include "isp_main_local.h"
#include "isp_mgr_buf.h"
#include "isp_tun_buf_ctrl.h"

static CVI_S32 isp_sharpen_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_sharpen_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_sharpen_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_sharpen_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_sharpen_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl sharpen_mod = {
	.init = isp_sharpen_ctrl_init,
	.uninit = isp_sharpen_ctrl_uninit,
	.suspend = isp_sharpen_ctrl_suspend,
	.resume = isp_sharpen_ctrl_resume,
	.ctrl = isp_sharpen_ctrl_ctrl
};

static CVI_S32 isp_sharpen_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_sharpen_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_sharpen_ctrl_process(VI_PIPE ViPipe);
static CVI_S32 isp_sharpen_ctrl_postprocess(VI_PIPE ViPipe);

static CVI_S32 isp_sharpen_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sharpen_ctrl_runtime *runtime = _get_sharpen_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_sharpen_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_sharpen_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_sharpen_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_sharpen_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sharpen_ctrl_runtime *runtime = _get_sharpen_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_sharpen_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassYee;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassYee = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_sharpen_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_sharpen_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_sharpen_ctrl_process(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_sharpen_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_sharpen_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sharpen_ctrl_runtime *runtime = _get_sharpen_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_SHARPEN_ATTR_S *sharpen_attr = NULL;

	isp_sharpen_ctrl_get_sharpen_attr(ViPipe, &sharpen_attr);

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(sharpen_attr->UpdateInterval, 1);

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0));

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	// No need to update parameters if disable. Because its meaningless
	if (!sharpen_attr->Enable || runtime->is_module_bypass)
		return ret;

	if (sharpen_attr->enOpType == OP_TYPE_MANUAL) {
#define MANUAL(_attr, _param) runtime->_attr._param = _attr->stManual._param

		MANUAL(sharpen_attr, EE1CoringThr);
		MANUAL(sharpen_attr, NoiseBase);
		MANUAL(sharpen_attr, EE2BalanceRatio);
		MANUAL(sharpen_attr, EE2SharpStr);
		MANUAL(sharpen_attr, EE2CoringThr);
		MANUAL(sharpen_attr, OverShootRatio);
		MANUAL(sharpen_attr, UnderShootRatio);
		MANUAL(sharpen_attr, EE1BlendWgt);
		MANUAL(sharpen_attr, EE1FlatThr);
		MANUAL(sharpen_attr, EE1EdgeThr);
		MANUAL(sharpen_attr, EE1FlatRegionStr);
		MANUAL(sharpen_attr, EE1EdgeRegionStr);
		MANUAL(sharpen_attr, EE1MotionStr);
		MANUAL(sharpen_attr, EE1StaticStr);
		MANUAL(sharpen_attr, EE1TransStr);

		for (CVI_U32 i = 0; i < EE_NOISE_LUT_NUM; i++) {
			MANUAL(sharpen_attr, NoiseLut[i]);
		}
		for (CVI_U32 i = 0; i < SHARPEN_LUT_NUM; i++) {
			MANUAL(sharpen_attr, HueShtCtrl[i]);
		}
		for (CVI_U32 i = 0; i < EE_LUT_NODE; i++) {
			MANUAL(sharpen_attr, SatShtGainIn[i]);
			MANUAL(sharpen_attr, SatShtGainOut[i]);
		}

#undef MANUAL
	} else {
#define AUTO(_attr, _param, type) runtime->_attr._param = INTERPOLATE_LINEAR(ViPipe, type, _attr->stAuto._param)
#define AUTO_LUT_U8(_attr, _param, _len) \
	intrplt_line_u8(ViPipe, INTPLT_POST_ISO, &(_attr->stAuto._param[0][0]), _len, runtime->_attr._param)

		AUTO(sharpen_attr, EE1CoringThr, INTPLT_POST_ISO);
		AUTO(sharpen_attr, NoiseBase, INTPLT_POST_ISO);
		AUTO(sharpen_attr, EE2BalanceRatio, INTPLT_POST_ISO);
		AUTO(sharpen_attr, EE2SharpStr, INTPLT_POST_ISO);
		AUTO(sharpen_attr, EE2CoringThr, INTPLT_POST_ISO);
		AUTO(sharpen_attr, OverShootRatio, INTPLT_POST_ISO);
		AUTO(sharpen_attr, UnderShootRatio, INTPLT_POST_ISO);
		AUTO(sharpen_attr, EE1BlendWgt, INTPLT_POST_ISO);
		AUTO(sharpen_attr, EE1FlatThr, INTPLT_POST_ISO);
		AUTO(sharpen_attr, EE1EdgeThr, INTPLT_POST_ISO);
		AUTO(sharpen_attr, EE1FlatRegionStr, INTPLT_POST_ISO);
		AUTO(sharpen_attr, EE1EdgeRegionStr, INTPLT_POST_ISO);
		AUTO(sharpen_attr, EE1MotionStr, INTPLT_POST_ISO);
		AUTO(sharpen_attr, EE1StaticStr, INTPLT_POST_ISO);
		AUTO(sharpen_attr, EE1TransStr, INTPLT_POST_ISO);

		AUTO_LUT_U8(sharpen_attr, NoiseLut, EE_NOISE_LUT_NUM);
		AUTO_LUT_U8(sharpen_attr, HueShtCtrl, SHARPEN_LUT_NUM);
		AUTO_LUT_U8(sharpen_attr, SatShtGainIn, EE_LUT_NODE);
		AUTO_LUT_U8(sharpen_attr, SatShtGainOut, EE_LUT_NODE);

#undef AUTO_LUT_U8
#undef AUTO
	}

	for (CVI_U32 i = 0; i < EE_LUT_NODE; i++) {
		runtime->sharpen_param_in.SatShtGainIn[i] = runtime->sharpen_attr.SatShtGainIn[i];
		runtime->sharpen_param_in.SatShtGainOut[i] = runtime->sharpen_attr.SatShtGainOut[i];
	}
	runtime->sharpen_param_in.EE1EdgeRegionStr = runtime->sharpen_attr.EE1EdgeRegionStr;
	runtime->sharpen_param_in.EE1EdgeThr = runtime->sharpen_attr.EE1EdgeThr;
	runtime->sharpen_param_in.EE1FlatRegionStr = runtime->sharpen_attr.EE1FlatRegionStr;
	runtime->sharpen_param_in.EE1FlatThr = runtime->sharpen_attr.EE1FlatThr;

	// ParamIn
	// ParamOut

	runtime->process_updated = CVI_TRUE;

	return ret;
}

static CVI_S32 isp_sharpen_ctrl_process(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sharpen_ctrl_runtime *runtime = _get_sharpen_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (runtime->process_updated == CVI_FALSE)
		return ret;

	ret = isp_algo_sharpen_main((struct sharpen_param_in *)&runtime->sharpen_param_in,
								(struct sharpen_param_out *)&runtime->sharpen_param_out);

	runtime->process_updated = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_sharpen_ctrl_postprocess(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sharpen_ctrl_runtime *runtime = _get_sharpen_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_ee_config *sharpen_cfg =
		(struct sop_vip_isp_ee_config *)&(post_addr->tun_cfg[tun_idx].ee_cfg);

	struct sop_vip_isp_ee_nlut_tun_cfg *nlut_burst_cfg = &(sharpen_cfg->nlut_burst_cfg);
	struct sop_vip_isp_chroma_lut_tun_cfg *chra_burst_cfg = &(sharpen_cfg->chra_burst_cfg);

	const ISP_SHARPEN_ATTR_S *sharpen_attr = NULL;

	isp_sharpen_ctrl_get_sharpen_attr(ViPipe, &sharpen_attr);

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	if (is_postprocess_update == CVI_FALSE) {
		sharpen_cfg->update = 0;
	} else {
		sharpen_cfg->update = 1;
		sharpen_cfg->ee_enable = sharpen_attr->Enable && !runtime->is_module_bypass;
		sharpen_cfg->ee_debug_mode = sharpen_attr->TuningMode;
		sharpen_cfg->ee_delta_wt_src_opt = sharpen_attr->EE1SrcType;
		sharpen_cfg->ee_noise_level = runtime->sharpen_attr.NoiseBase;
		sharpen_cfg->ee_delta_wt_coring_th = runtime->sharpen_attr.EE1CoringThr;
		sharpen_cfg->ee_delta_wt_gain = 175;
		sharpen_cfg->ee_coring_th = runtime->sharpen_attr.EE2CoringThr;
		sharpen_cfg->ee_blend_degamma = runtime->sharpen_attr.EE2BalanceRatio;
		sharpen_cfg->ee_overshoot_clip_ratio = runtime->sharpen_attr.OverShootRatio;
		sharpen_cfg->ee_undershoot_clip_ratio = runtime->sharpen_attr.UnderShootRatio;
		sharpen_cfg->ee_sharp_str = runtime->sharpen_attr.EE2SharpStr;
		sharpen_cfg->ee_chroma_adptctrl_en = sharpen_attr->SatShtCtrlEn;

		nlut_burst_cfg->reg_a4.bits.ee_noise_lut_u8_0 = runtime->sharpen_attr.NoiseLut[0];
		nlut_burst_cfg->reg_a4.bits.ee_noise_lut_u8_1 = runtime->sharpen_attr.NoiseLut[1];
		nlut_burst_cfg->reg_a4.bits.ee_noise_lut_u8_2 = runtime->sharpen_attr.NoiseLut[2];
		nlut_burst_cfg->reg_a4.bits.ee_noise_lut_u8_3 = runtime->sharpen_attr.NoiseLut[3];
		nlut_burst_cfg->reg_a8.bits.ee_noise_lut_u8_4 = runtime->sharpen_attr.NoiseLut[4];
		nlut_burst_cfg->reg_a8.bits.ee_noise_lut_u8_5 = runtime->sharpen_attr.NoiseLut[5];
		nlut_burst_cfg->reg_a8.bits.ee_noise_lut_u8_6 = runtime->sharpen_attr.NoiseLut[6];
		nlut_burst_cfg->reg_a8.bits.ee_noise_lut_u8_7 = runtime->sharpen_attr.NoiseLut[7];
		nlut_burst_cfg->reg_ac.bits.ee_noise_lut_u8_8 = runtime->sharpen_attr.NoiseLut[8];
		nlut_burst_cfg->reg_ac.bits.ee_noise_lut_u8_9 = runtime->sharpen_attr.NoiseLut[9];
		nlut_burst_cfg->reg_ac.bits.ee_noise_lut_u8_10 = runtime->sharpen_attr.NoiseLut[10];
		nlut_burst_cfg->reg_ac.bits.ee_noise_lut_u8_11 = runtime->sharpen_attr.NoiseLut[11];
		nlut_burst_cfg->reg_b0.bits.ee_noise_lut_u8_12 = runtime->sharpen_attr.NoiseLut[12];
		nlut_burst_cfg->reg_b0.bits.ee_noise_lut_u8_13 = runtime->sharpen_attr.NoiseLut[13];
		nlut_burst_cfg->reg_b0.bits.ee_noise_lut_u8_14 = runtime->sharpen_attr.NoiseLut[14];
		nlut_burst_cfg->reg_b0.bits.ee_noise_lut_u8_15 = runtime->sharpen_attr.NoiseLut[15];
		nlut_burst_cfg->reg_b4.bits.ee_noise_lut_u8_16 = runtime->sharpen_attr.NoiseLut[16];

		nlut_burst_cfg->reg_b8.bits.ee_con_eng_wt = runtime->sharpen_attr.EE1BlendWgt;
		nlut_burst_cfg->reg_b8.bits.ee_flat_th = runtime->sharpen_attr.EE1FlatThr;
		nlut_burst_cfg->reg_b8.bits.ee_edge_th = runtime->sharpen_attr.EE1EdgeThr;

		nlut_burst_cfg->reg_bc.bits.ee_con_eng_slope = runtime->sharpen_param_out.TransitionRegionSlope;
		nlut_burst_cfg->reg_bc.bits.ee_flat_region_str = runtime->sharpen_attr.EE1FlatRegionStr;
		nlut_burst_cfg->reg_bc.bits.ee_edge_region_str = runtime->sharpen_attr.EE1EdgeRegionStr;

		nlut_burst_cfg->reg_c0.bits.ee_motion_enable = sharpen_attr->MotionEn;
		nlut_burst_cfg->reg_c0.bits.ee_motion_delta_wt_str = runtime->sharpen_attr.EE1MotionStr;

		nlut_burst_cfg->reg_c4.bits.ee_static_delta_wt_str = runtime->sharpen_attr.EE1StaticStr;
		nlut_burst_cfg->reg_c4.bits.ee_trans_delta_wt_str = runtime->sharpen_attr.EE1TransStr;
		nlut_burst_cfg->reg_c4.bits.ee_filter_size_opt = sharpen_attr->enFilterType;

		nlut_burst_cfg->reg_c8.bits.ee_delta_wt_gain_lut_u11_0 = 0;
		nlut_burst_cfg->reg_c8.bits.ee_delta_wt_gain_lut_u11_1 = 4;
		nlut_burst_cfg->reg_hcc.bits.ee_delta_wt_gain_lut_u11_2 = 8;
		nlut_burst_cfg->reg_hcc.bits.ee_delta_wt_gain_lut_u11_3 = 40;
		nlut_burst_cfg->reg_hd0.bits.ee_delta_wt_gain_lut_u11_4 = 128;
		nlut_burst_cfg->reg_hd0.bits.ee_delta_wt_gain_lut_u11_5 = 312;
		nlut_burst_cfg->reg_hd4.bits.ee_delta_wt_gain_lut_u11_6 = 648;
		nlut_burst_cfg->reg_hd4.bits.ee_delta_wt_gain_lut_u11_7 = 1200;
		nlut_burst_cfg->reg_hd8.bits.ee_delta_wt_gain_lut_u11_8 = 2016;

		chra_burst_cfg->reg_178.bits.ee_chroma_adptctrl_lut_00 = runtime->sharpen_attr.HueShtCtrl[0];
		chra_burst_cfg->reg_178.bits.ee_chroma_adptctrl_lut_01 = runtime->sharpen_attr.HueShtCtrl[1];
		chra_burst_cfg->reg_178.bits.ee_chroma_adptctrl_lut_02 = runtime->sharpen_attr.HueShtCtrl[2];
		chra_burst_cfg->reg_178.bits.ee_chroma_adptctrl_lut_03 = runtime->sharpen_attr.HueShtCtrl[3];
		chra_burst_cfg->reg_17c.bits.ee_chroma_adptctrl_lut_04 = runtime->sharpen_attr.HueShtCtrl[4];
		chra_burst_cfg->reg_17c.bits.ee_chroma_adptctrl_lut_05 = runtime->sharpen_attr.HueShtCtrl[5];
		chra_burst_cfg->reg_17c.bits.ee_chroma_adptctrl_lut_06 = runtime->sharpen_attr.HueShtCtrl[6];
		chra_burst_cfg->reg_17c.bits.ee_chroma_adptctrl_lut_07 = runtime->sharpen_attr.HueShtCtrl[7];
		chra_burst_cfg->reg_180.bits.ee_chroma_adptctrl_lut_08 = runtime->sharpen_attr.HueShtCtrl[8];
		chra_burst_cfg->reg_180.bits.ee_chroma_adptctrl_lut_09 = runtime->sharpen_attr.HueShtCtrl[9];
		chra_burst_cfg->reg_180.bits.ee_chroma_adptctrl_lut_10 = runtime->sharpen_attr.HueShtCtrl[10];
		chra_burst_cfg->reg_180.bits.ee_chroma_adptctrl_lut_11 = runtime->sharpen_attr.HueShtCtrl[11];
		chra_burst_cfg->reg_184.bits.ee_chroma_adptctrl_lut_12 = runtime->sharpen_attr.HueShtCtrl[12];
		chra_burst_cfg->reg_184.bits.ee_chroma_adptctrl_lut_13 = runtime->sharpen_attr.HueShtCtrl[13];
		chra_burst_cfg->reg_184.bits.ee_chroma_adptctrl_lut_14 = runtime->sharpen_attr.HueShtCtrl[14];
		chra_burst_cfg->reg_184.bits.ee_chroma_adptctrl_lut_15 = runtime->sharpen_attr.HueShtCtrl[15];
		chra_burst_cfg->reg_188.bits.ee_chroma_adptctrl_lut_16 = runtime->sharpen_attr.HueShtCtrl[16];
		chra_burst_cfg->reg_188.bits.ee_chroma_adptctrl_lut_17 = runtime->sharpen_attr.HueShtCtrl[17];
		chra_burst_cfg->reg_188.bits.ee_chroma_adptctrl_lut_18 = runtime->sharpen_attr.HueShtCtrl[18];
		chra_burst_cfg->reg_188.bits.ee_chroma_adptctrl_lut_19 = runtime->sharpen_attr.HueShtCtrl[19];
		chra_burst_cfg->reg_18c.bits.ee_chroma_adptctrl_lut_20 = runtime->sharpen_attr.HueShtCtrl[20];
		chra_burst_cfg->reg_18c.bits.ee_chroma_adptctrl_lut_21 = runtime->sharpen_attr.HueShtCtrl[21];
		chra_burst_cfg->reg_18c.bits.ee_chroma_adptctrl_lut_22 = runtime->sharpen_attr.HueShtCtrl[22];
		chra_burst_cfg->reg_18c.bits.ee_chroma_adptctrl_lut_23 = runtime->sharpen_attr.HueShtCtrl[23];
		chra_burst_cfg->reg_190.bits.ee_chroma_adptctrl_lut_24 = runtime->sharpen_attr.HueShtCtrl[24];
		chra_burst_cfg->reg_190.bits.ee_chroma_adptctrl_lut_25 = runtime->sharpen_attr.HueShtCtrl[25];
		chra_burst_cfg->reg_190.bits.ee_chroma_adptctrl_lut_26 = runtime->sharpen_attr.HueShtCtrl[26];
		chra_burst_cfg->reg_190.bits.ee_chroma_adptctrl_lut_27 = runtime->sharpen_attr.HueShtCtrl[27];
		chra_burst_cfg->reg_194.bits.ee_chroma_adptctrl_lut_28 = runtime->sharpen_attr.HueShtCtrl[28];
		chra_burst_cfg->reg_194.bits.ee_chroma_adptctrl_lut_29 = runtime->sharpen_attr.HueShtCtrl[29];
		chra_burst_cfg->reg_194.bits.ee_chroma_adptctrl_lut_30 = runtime->sharpen_attr.HueShtCtrl[30];
		chra_burst_cfg->reg_194.bits.ee_chroma_adptctrl_lut_31 = runtime->sharpen_attr.HueShtCtrl[31];
		chra_burst_cfg->reg_198.bits.ee_chroma_adptctrl_lut_32 = runtime->sharpen_attr.HueShtCtrl[32];

		chra_burst_cfg->reg_19c.bits.ee_chroma_amp_lut_in_0 = runtime->sharpen_attr.SatShtGainIn[0];
		chra_burst_cfg->reg_19c.bits.ee_chroma_amp_lut_in_1 = runtime->sharpen_attr.SatShtGainIn[1];
		chra_burst_cfg->reg_19c.bits.ee_chroma_amp_lut_in_2 = runtime->sharpen_attr.SatShtGainIn[2];
		chra_burst_cfg->reg_19c.bits.ee_chroma_amp_lut_in_3 = runtime->sharpen_attr.SatShtGainIn[3];

		chra_burst_cfg->reg_1a0.bits.ee_chroma_amp_lut_out_0 = runtime->sharpen_attr.SatShtGainOut[0];
		chra_burst_cfg->reg_1a0.bits.ee_chroma_amp_lut_out_1 = runtime->sharpen_attr.SatShtGainOut[1];
		chra_burst_cfg->reg_1a0.bits.ee_chroma_amp_lut_out_2 = runtime->sharpen_attr.SatShtGainOut[2];
		chra_burst_cfg->reg_1a0.bits.ee_chroma_amp_lut_out_3 = runtime->sharpen_attr.SatShtGainOut[3];

		chra_burst_cfg->reg_1a4.bits.ee_chroma_amp_lut_slope_0 = runtime->sharpen_param_out.SatShtGainSlope[0];
		chra_burst_cfg->reg_1a4.bits.ee_chroma_amp_lut_slope_1 = runtime->sharpen_param_out.SatShtGainSlope[1];
		chra_burst_cfg->reg_1a8.bits.ee_chroma_amp_lut_slope_2 = runtime->sharpen_param_out.SatShtGainSlope[2];
	}

	runtime->postprocess_updated = CVI_FALSE;
	return ret;
}

