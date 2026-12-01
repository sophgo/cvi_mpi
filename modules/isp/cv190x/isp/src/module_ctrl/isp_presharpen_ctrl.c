/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_presharpen_ctrl.c
 * Description:
 *
 */

#include "isp_presharpen_ctrl.h"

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

static CVI_S32 isp_presharpen_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_presharpen_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_presharpen_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_presharpen_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_presharpen_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl presharpen_mod = {
	.init = isp_presharpen_ctrl_init,
	.uninit = isp_presharpen_ctrl_uninit,
	.suspend = isp_presharpen_ctrl_suspend,
	.resume = isp_presharpen_ctrl_resume,
	.ctrl = isp_presharpen_ctrl_ctrl
};

static CVI_S32 isp_presharpen_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_presharpen_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_presharpen_ctrl_process(VI_PIPE ViPipe);
static CVI_S32 isp_presharpen_ctrl_postprocess(VI_PIPE ViPipe);


CVI_U8 PresharpenGammaLut[65] = {0, 10, 22, 34, 44, 54, 64, 73, 81, 89, 96, 104, 110, 117, 123, 129, 134,
							140, 145, 150, 155, 159, 164, 168, 172, 176, 180, 184, 188, 191, 195, 198, 202, 205,
							208, 211, 214, 217, 220, 222, 225, 227, 230, 232, 234, 236, 238, 240, 242, 243, 245,
							246, 248, 249, 250, 251, 252, 253, 254, 254, 255, 255, 255, 255, 255};

static CVI_S32 isp_presharpen_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_presharpen_ctrl_runtime *runtime = _get_presharpen_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_presharpen_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_presharpen_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_presharpen_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_presharpen_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_presharpen_ctrl_runtime *runtime = _get_presharpen_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_presharpen_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassPreyee;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassPreyee = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_presharpen_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_presharpen_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_presharpen_ctrl_process(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_presharpen_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_presharpen_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_presharpen_ctrl_runtime *runtime = _get_presharpen_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_PRESHARPEN_ATTR_S *presharpen_attr = NULL;
	const ISP_PRESHARPEN_EDGE_EXT_ATTR_S *edge_ext_attr = NULL;
	const ISP_PRESHARPEN_REFINE_ATTR_S *refine_attr = NULL;

	isp_presharpen_ctrl_get_presharpen_attr(ViPipe, &presharpen_attr);
	isp_presharpen_ctrl_get_presharpen_edge_ext_attr(ViPipe, &edge_ext_attr);
	isp_presharpen_ctrl_get_presharpen_refine_attr(ViPipe, &refine_attr);

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(presharpen_attr->UpdateInterval, 1);

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0));

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	// No need to update parameters if disable. Because its meaningless
	if (!presharpen_attr->Enable || runtime->is_module_bypass)
		return ret;

	if (presharpen_attr->enOpType == OP_TYPE_MANUAL) {
		#define MANUAL(_attr, _param) \
		runtime->_attr._param = _attr->stManual._param

		MANUAL(edge_ext_attr, E5aEnhance);
		MANUAL(edge_ext_attr, E5bEnhance);
		MANUAL(edge_ext_attr, E5cEnhance);
		MANUAL(edge_ext_attr, E7Enhance);

		MANUAL(presharpen_attr, FlatThr);
		MANUAL(presharpen_attr, EdgeThr);
		MANUAL(presharpen_attr, StrFlatSlope);
		MANUAL(presharpen_attr, StrEdgeSlope);
		MANUAL(presharpen_attr, FlatThrHLD);
		MANUAL(presharpen_attr, EdgeThrHLD);
		MANUAL(presharpen_attr, LumaThrHLD);
		MANUAL(presharpen_attr, ThinStr);
		MANUAL(presharpen_attr, RobustStr);
		MANUAL(presharpen_attr, FlatStr);
		MANUAL(presharpen_attr, EdgeStr);
		MANUAL(edge_ext_attr, ThinWgtFlat);
		MANUAL(edge_ext_attr, ThinWgtEdge);
		MANUAL(edge_ext_attr, ThinWgtUHF_HF);
		MANUAL(edge_ext_attr, RobustWgtHF_SHF);
		MANUAL(edge_ext_attr, ThinWgtAgainstSHF);
		MANUAL(edge_ext_attr, RobustWgtAgainstMF);
		MANUAL(edge_ext_attr, ThinWgtFlatHLD);
		MANUAL(edge_ext_attr, ThinWgtEdgeHLD);
		MANUAL(edge_ext_attr, ThinWgtUHF_HF_HLD);
		MANUAL(edge_ext_attr, RobustWgtHF_SHF_HLD);
		MANUAL(edge_ext_attr, ThinWgtAgainstSHF_HLD);
		MANUAL(edge_ext_attr, RobustWgtAgainstMF_HLD);

		MANUAL(refine_attr, OvershootThr);
		MANUAL(refine_attr, OshootSlope);
		MANUAL(refine_attr, OshootWgtHigh);
		MANUAL(refine_attr, UndershootThr);
		MANUAL(refine_attr, UshootSlope);
		MANUAL(refine_attr, UshootWgtHigh);
		MANUAL(refine_attr, UshootLumThrHigh);
		MANUAL(refine_attr, UshootLumThrLow);
		MANUAL(refine_attr, UshootLumClampWgt);
		MANUAL(refine_attr, UshootEngThrLow);
		MANUAL(refine_attr, UshootEngThrHigh);
		MANUAL(refine_attr, UshootEngClampWgt);
		MANUAL(refine_attr, UshootLumEngStr);
		MANUAL(refine_attr, UshootLumEngNorm);
		MANUAL(refine_attr, LumaLowThr);
		MANUAL(refine_attr, LumaHighThr);
		MANUAL(refine_attr, LumaLowStep);
		MANUAL(refine_attr, LumaHighStep);
		for (CVI_U32 i = 0; i < PRE_EE_REFINE_LUT_NUM; i++) {
			MANUAL(refine_attr, LumaLowLut[i]);
			MANUAL(refine_attr, LumaHighLut[i]);
		}
		MANUAL(refine_attr, EdgeLowThr);
		MANUAL(refine_attr, EdgeHighThr);
		MANUAL(refine_attr, EdgeLowStep);
		MANUAL(refine_attr, EdgeHighStep);
		for (CVI_U32 i = 0; i < PRE_EE_REFINE_LUT_NUM; i++) {
			MANUAL(refine_attr, EdgeLowLut[i]);
			MANUAL(refine_attr, EdgeHighLut[i]);
		}

		MANUAL(presharpen_attr, ConEngBlendWt);
		MANUAL(presharpen_attr, EdgeLowEndThr);
		MANUAL(presharpen_attr, EdgeMidEndThr);
		MANUAL(presharpen_attr, EdgeHighEndThr);
		MANUAL(edge_ext_attr, BlendThrLow);
		MANUAL(edge_ext_attr, BlendThrHigh);
		MANUAL(edge_ext_attr, BlendWgtLow);
		MANUAL(edge_ext_attr, BlendWgtHigh);

		for (CVI_U32 i = 0; i < SHARPEN_LUT_NUM; i++) {
			MANUAL(presharpen_attr, HueShtCtrl[i]);
		}
		for (CVI_U32 i = 0; i < EE_LUT_NODE; i++) {
			MANUAL(presharpen_attr, SatShtGainIn[i]);
			MANUAL(presharpen_attr, SatShtGainOut[i]);
		}

		#undef MANUAL
	} else {
		#define AUTO_A(_attr, _param) \
		runtime->_attr._param = _attr->stAuto._param
		#define AUTO(_attr, _param, type) \
		runtime->_attr._param = INTERPOLATE_LINEAR(ViPipe, type, _attr->stAuto._param)
		#define AUTO_LUT_U8(_attr, _param, _len) \
		intrplt_line_u8(ViPipe, INTPLT_POST_ISO, &(_attr->stAuto._param[0][0]), \
				_len, runtime->_attr._param)

		AUTO(presharpen_attr, FlatThr, INTPLT_POST_ISO);
		AUTO(presharpen_attr, EdgeThr, INTPLT_POST_ISO);
		AUTO(presharpen_attr, StrFlatSlope, INTPLT_POST_ISO);
		AUTO(presharpen_attr, StrEdgeSlope, INTPLT_POST_ISO);
		AUTO(presharpen_attr, FlatThrHLD, INTPLT_POST_ISO);
		AUTO(presharpen_attr, EdgeThrHLD, INTPLT_POST_ISO);
		AUTO(presharpen_attr, LumaThrHLD, INTPLT_POST_ISO);
		AUTO(presharpen_attr, ThinStr, INTPLT_POST_ISO);
		AUTO(presharpen_attr, RobustStr, INTPLT_POST_ISO);
		AUTO(presharpen_attr, FlatStr, INTPLT_POST_ISO);
		AUTO(presharpen_attr, EdgeStr, INTPLT_POST_ISO);
		AUTO(edge_ext_attr, E5aEnhance, INTPLT_POST_ISO);
		AUTO(edge_ext_attr, E5bEnhance, INTPLT_POST_ISO);
		AUTO(edge_ext_attr, E5cEnhance, INTPLT_POST_ISO);
		AUTO(edge_ext_attr, E7Enhance, INTPLT_POST_ISO);

		AUTO(edge_ext_attr, ThinWgtFlat, INTPLT_POST_ISO);
		AUTO(edge_ext_attr, ThinWgtEdge, INTPLT_POST_ISO);
		AUTO(edge_ext_attr, ThinWgtUHF_HF, INTPLT_POST_ISO);
		AUTO(edge_ext_attr, RobustWgtHF_SHF, INTPLT_POST_ISO);
		AUTO(edge_ext_attr, ThinWgtAgainstSHF, INTPLT_POST_ISO);
		AUTO(edge_ext_attr, RobustWgtAgainstMF, INTPLT_POST_ISO);
		AUTO(edge_ext_attr, ThinWgtFlatHLD, INTPLT_POST_ISO);
		AUTO(edge_ext_attr, ThinWgtEdgeHLD, INTPLT_POST_ISO);
		AUTO(edge_ext_attr, ThinWgtUHF_HF_HLD, INTPLT_POST_ISO);
		AUTO(edge_ext_attr, RobustWgtHF_SHF_HLD, INTPLT_POST_ISO);
		AUTO(edge_ext_attr, ThinWgtAgainstSHF_HLD, INTPLT_POST_ISO);
		AUTO(edge_ext_attr, RobustWgtAgainstMF_HLD, INTPLT_POST_ISO);

		AUTO(refine_attr, OvershootThr, INTPLT_POST_ISO);
		AUTO(refine_attr, OshootSlope, INTPLT_POST_ISO);
		AUTO(refine_attr, OshootWgtHigh, INTPLT_POST_ISO);
		AUTO(refine_attr, UndershootThr, INTPLT_POST_ISO);
		AUTO(refine_attr, UshootSlope, INTPLT_POST_ISO);
		AUTO(refine_attr, UshootWgtHigh, INTPLT_POST_ISO);
		AUTO(refine_attr, UshootLumThrHigh, INTPLT_POST_ISO);
		AUTO(refine_attr, UshootLumThrLow, INTPLT_POST_ISO);
		AUTO(refine_attr, UshootLumClampWgt, INTPLT_POST_ISO);
		AUTO(refine_attr, UshootEngThrLow, INTPLT_POST_ISO);
		AUTO(refine_attr, UshootEngThrHigh, INTPLT_POST_ISO);
		AUTO(refine_attr, UshootEngClampWgt, INTPLT_POST_ISO);
		AUTO(refine_attr, UshootLumEngStr, INTPLT_POST_ISO);
		AUTO(refine_attr, UshootLumEngNorm, INTPLT_POST_ISO);
		AUTO(refine_attr, LumaLowThr, INTPLT_POST_ISO);
		AUTO(refine_attr, LumaHighThr, INTPLT_POST_ISO);
		AUTO(refine_attr, LumaLowStep, INTPLT_POST_ISO);
		AUTO(refine_attr, LumaHighStep, INTPLT_POST_ISO);
		AUTO_LUT_U8(refine_attr, LumaLowLut, PRE_EE_REFINE_LUT_NUM);
		AUTO_LUT_U8(refine_attr, LumaHighLut, PRE_EE_REFINE_LUT_NUM);
		AUTO(refine_attr, EdgeLowThr, INTPLT_POST_ISO);
		AUTO(refine_attr, EdgeHighThr, INTPLT_POST_ISO);
		AUTO(refine_attr, EdgeLowStep, INTPLT_POST_ISO);
		AUTO(refine_attr, EdgeHighStep, INTPLT_POST_ISO);
		AUTO_LUT_U8(refine_attr, EdgeLowLut, PRE_EE_REFINE_LUT_NUM);
		AUTO_LUT_U8(refine_attr, EdgeHighLut, PRE_EE_REFINE_LUT_NUM);
		AUTO(presharpen_attr, ConEngBlendWt, INTPLT_POST_ISO);
		AUTO(presharpen_attr, EdgeLowEndThr, INTPLT_POST_ISO);
		AUTO(presharpen_attr, EdgeMidEndThr, INTPLT_POST_ISO);
		AUTO(presharpen_attr, EdgeHighEndThr, INTPLT_POST_ISO);
		AUTO(edge_ext_attr, BlendThrLow, INTPLT_POST_ISO);
		AUTO(edge_ext_attr, BlendThrHigh, INTPLT_POST_ISO);
		AUTO(edge_ext_attr, BlendWgtLow, INTPLT_POST_ISO);
		AUTO(edge_ext_attr, BlendWgtHigh, INTPLT_POST_ISO);
		AUTO_LUT_U8(presharpen_attr, HueShtCtrl, SHARPEN_LUT_NUM);
		AUTO_LUT_U8(presharpen_attr, SatShtGainIn, EE_LUT_NODE);
		AUTO_LUT_U8(presharpen_attr, SatShtGainOut, EE_LUT_NODE);
		#undef AUTO_LUT_U8
		#undef AUTO
	}

	runtime->presharpen_param_in.UshootLumThrLow = runtime->refine_attr.UshootLumThrLow;
	runtime->presharpen_param_in.UshootLumThrHigh = runtime->refine_attr.UshootLumThrHigh;
	runtime->presharpen_param_in.UshootLumClampWgt = runtime->refine_attr.UshootLumClampWgt;
	runtime->presharpen_param_in.UshootEngThrLow = runtime->refine_attr.UshootEngThrLow;
	runtime->presharpen_param_in.UshootEngThrHigh = runtime->refine_attr.UshootEngThrHigh;
	runtime->presharpen_param_in.UshootEngClampWgt = runtime->refine_attr.UshootEngClampWgt;
	runtime->presharpen_param_in.BlendThrLow = runtime->edge_ext_attr.BlendThrLow;
	runtime->presharpen_param_in.BlendThrHigh = runtime->edge_ext_attr.BlendThrHigh;
	runtime->presharpen_param_in.BlendWgtLow = runtime->edge_ext_attr.BlendWgtLow;
	runtime->presharpen_param_in.BlendWgtHigh = runtime->edge_ext_attr.BlendWgtHigh;
	runtime->presharpen_param_in.ThinWgtFlat = runtime->edge_ext_attr.ThinWgtFlat;
	runtime->presharpen_param_in.ThinWgtEdge = runtime->edge_ext_attr.ThinWgtEdge;
	runtime->presharpen_param_in.ThinWgtFlatHLD = runtime->edge_ext_attr.ThinWgtFlatHLD;
	runtime->presharpen_param_in.ThinWgtEdgeHLD = runtime->edge_ext_attr.ThinWgtEdgeHLD;
	runtime->presharpen_param_in.FlatThr = runtime->presharpen_attr.FlatThr;
	runtime->presharpen_param_in.EdgeThr = runtime->presharpen_attr.EdgeThr;
	runtime->presharpen_param_in.FlatThrHLD = runtime->presharpen_attr.FlatThrHLD;
	runtime->presharpen_param_in.EdgeThrHLD = runtime->presharpen_attr.EdgeThrHLD;
	runtime->presharpen_param_in.FlatStr = runtime->presharpen_attr.FlatStr;
	runtime->presharpen_param_in.EdgeStr = runtime->presharpen_attr.EdgeStr;
	for (CVI_U32 i = 0; i < EE_LUT_NODE; i++) {
		runtime->presharpen_param_in.SatShtGainIn[i] = runtime->presharpen_attr.SatShtGainIn[i];
		runtime->presharpen_param_in.SatShtGainOut[i] = runtime->presharpen_attr.SatShtGainOut[i];
	}

	if (presharpen_attr->ReduceByEvRatioStr > 0) {
		float ev_ratio = algoResult->afAEEVRatio[ISP_CHANNEL_LE];

		if (ev_ratio < 1.0) {
			ev_ratio = 1.0 / ev_ratio;
		}

		uint16_t str = 0;
		uint16_t ratio = (uint16_t) (ev_ratio * 64.0);

		if (ratio > presharpen_attr->ReduceByEvRatioThr) {
			str = runtime->presharpen_attr.ThinStr;
			str = str * (255 - presharpen_attr->ReduceByEvRatioStr) / 255;
			runtime->presharpen_attr.ThinStr = str;

			str = runtime->presharpen_attr.RobustStr;
			str = str * (255 - presharpen_attr->ReduceByEvRatioStr) / 255;
			runtime->presharpen_attr.RobustStr = str;
		}
	}

	runtime->process_updated = CVI_TRUE;

	return ret;
}

static CVI_S32 isp_presharpen_ctrl_process(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_presharpen_ctrl_runtime *runtime = _get_presharpen_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (runtime->process_updated == CVI_FALSE)
		return ret;

	ret = isp_algo_presharpen_main(
		(struct presharpen_param_in *)&runtime->presharpen_param_in,
		(struct presharpen_param_out *)&runtime->presharpen_param_out
	);

	runtime->process_updated = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_presharpen_ctrl_postprocess(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_presharpen_ctrl_runtime *runtime = _get_presharpen_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_pre_ee_config *presharpen_cfg =
		(struct sop_vip_isp_pre_ee_config *)&(post_addr->tun_cfg[tun_idx].pre_ee_cfg);

	struct sop_vip_isp_pre_ee_tun_cfg *burst_cfg = &(presharpen_cfg->burst_cfg);

	struct sop_vip_isp_ee_ext_config *ee_ext_cfg =
		(struct sop_vip_isp_ee_ext_config  *)&(post_addr->tun_cfg[tun_idx].ee_ext_cfg);

	struct sop_vip_isp_ee_ext_gamma_tun_cfg *gamma_burst_cfg = &(ee_ext_cfg->gamma_burst_cfg);
	struct sop_vip_isp_ee_ext_coef_tun_cfg *cpef_burst_cfg = &(ee_ext_cfg->cpef_burst_cfg);
	struct sop_vip_isp_ee_ext_region_0_tun_cfg *reg0_burst_cfg = &(ee_ext_cfg->reg0_burst_cfg);
	struct sop_vip_isp_ee_ext_region_1_tun_cfg *reg1_burst_cfg = &(ee_ext_cfg->reg1_burst_cfg);

	const ISP_PRESHARPEN_ATTR_S *presharpen_attr = NULL;
	const ISP_PRESHARPEN_EDGE_EXT_ATTR_S *edge_ext_attr = NULL;
	const ISP_PRESHARPEN_REFINE_ATTR_S *refine_attr = NULL;

	isp_presharpen_ctrl_get_presharpen_attr(ViPipe, &presharpen_attr);
	isp_presharpen_ctrl_get_presharpen_edge_ext_attr(ViPipe, &edge_ext_attr);
	isp_presharpen_ctrl_get_presharpen_refine_attr(ViPipe, &refine_attr);

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	if (is_postprocess_update == CVI_FALSE) {
		presharpen_cfg->update = 0;
		ee_ext_cfg->update = 0;
	} else {
		presharpen_cfg->update = 1;
		ee_ext_cfg->update = 1;
		presharpen_cfg->ee_enable = presharpen_attr->Enable && !runtime->is_module_bypass;
		presharpen_cfg->ee_debug_mode = presharpen_attr->TuningMode;

		ee_ext_cfg->enable = presharpen_attr->Enable && !runtime->is_module_bypass;
		ee_ext_cfg->ee_gamma_selection = presharpen_attr->GammaSelection;
		ee_ext_cfg->ee_ch_selection = presharpen_attr->ChnSelection;
		ee_ext_cfg->ee_debug_mode = presharpen_attr->TuningMode;
		ee_ext_cfg->gamma_lut[0] = PresharpenGammaLut[0];
		ee_ext_cfg->gamma_lut[1] = PresharpenGammaLut[1];

		gamma_burst_cfg->ee_ext_gamma_0.bits.ee_gamma_lut_u10_2 = PresharpenGammaLut[2];
		gamma_burst_cfg->ee_ext_gamma_0.bits.ee_gamma_lut_u10_3 = PresharpenGammaLut[3];
		gamma_burst_cfg->ee_ext_gamma_0.bits.ee_gamma_lut_u10_4 = PresharpenGammaLut[4];
		gamma_burst_cfg->ee_ext_gamma_1.bits.ee_gamma_lut_u10_5 = PresharpenGammaLut[5];
		gamma_burst_cfg->ee_ext_gamma_1.bits.ee_gamma_lut_u10_6 = PresharpenGammaLut[6];
		gamma_burst_cfg->ee_ext_gamma_1.bits.ee_gamma_lut_u10_7 = PresharpenGammaLut[7];
		gamma_burst_cfg->ee_ext_gamma_2.bits.ee_gamma_lut_u10_8 = PresharpenGammaLut[8];
		gamma_burst_cfg->ee_ext_gamma_2.bits.ee_gamma_lut_u10_9 = PresharpenGammaLut[9];
		gamma_burst_cfg->ee_ext_gamma_2.bits.ee_gamma_lut_u10_10 = PresharpenGammaLut[10];
		gamma_burst_cfg->ee_ext_gamma_3.bits.ee_gamma_lut_u10_11 = PresharpenGammaLut[11];
		gamma_burst_cfg->ee_ext_gamma_3.bits.ee_gamma_lut_u10_12 = PresharpenGammaLut[12];
		gamma_burst_cfg->ee_ext_gamma_3.bits.ee_gamma_lut_u10_13 = PresharpenGammaLut[13];
		gamma_burst_cfg->ee_ext_gamma_4.bits.ee_gamma_lut_u10_14 = PresharpenGammaLut[14];
		gamma_burst_cfg->ee_ext_gamma_4.bits.ee_gamma_lut_u10_15 = PresharpenGammaLut[15];
		gamma_burst_cfg->ee_ext_gamma_4.bits.ee_gamma_lut_u10_16 = PresharpenGammaLut[16];
		gamma_burst_cfg->ee_ext_gamma_5.bits.ee_gamma_lut_u10_17 = PresharpenGammaLut[17];
		gamma_burst_cfg->ee_ext_gamma_5.bits.ee_gamma_lut_u10_18 = PresharpenGammaLut[18];
		gamma_burst_cfg->ee_ext_gamma_5.bits.ee_gamma_lut_u10_19 = PresharpenGammaLut[19];
		gamma_burst_cfg->ee_ext_gamma_6.bits.ee_gamma_lut_u10_20 = PresharpenGammaLut[20];
		gamma_burst_cfg->ee_ext_gamma_6.bits.ee_gamma_lut_u10_21 = PresharpenGammaLut[21];
		gamma_burst_cfg->ee_ext_gamma_6.bits.ee_gamma_lut_u10_22 = PresharpenGammaLut[22];
		gamma_burst_cfg->ee_ext_gamma_7.bits.ee_gamma_lut_u10_23 = PresharpenGammaLut[23];
		gamma_burst_cfg->ee_ext_gamma_7.bits.ee_gamma_lut_u10_24 = PresharpenGammaLut[24];
		gamma_burst_cfg->ee_ext_gamma_7.bits.ee_gamma_lut_u10_25 = PresharpenGammaLut[25];
		gamma_burst_cfg->ee_ext_gamma_8.bits.ee_gamma_lut_u10_26 = PresharpenGammaLut[26];
		gamma_burst_cfg->ee_ext_gamma_8.bits.ee_gamma_lut_u10_27 = PresharpenGammaLut[27];
		gamma_burst_cfg->ee_ext_gamma_8.bits.ee_gamma_lut_u10_28 = PresharpenGammaLut[28];
		gamma_burst_cfg->ee_ext_gamma_9.bits.ee_gamma_lut_u10_29 = PresharpenGammaLut[29];
		gamma_burst_cfg->ee_ext_gamma_9.bits.ee_gamma_lut_u10_30 = PresharpenGammaLut[30];
		gamma_burst_cfg->ee_ext_gamma_9.bits.ee_gamma_lut_u10_31 = PresharpenGammaLut[31];
		gamma_burst_cfg->ee_ext_gamma_10.bits.ee_gamma_lut_u10_32 = PresharpenGammaLut[32];
		gamma_burst_cfg->ee_ext_gamma_10.bits.ee_gamma_lut_u10_33 = PresharpenGammaLut[33];
		gamma_burst_cfg->ee_ext_gamma_10.bits.ee_gamma_lut_u10_34 = PresharpenGammaLut[34];
		gamma_burst_cfg->ee_ext_gamma_11.bits.ee_gamma_lut_u10_35 = PresharpenGammaLut[35];
		gamma_burst_cfg->ee_ext_gamma_11.bits.ee_gamma_lut_u10_36 = PresharpenGammaLut[36];
		gamma_burst_cfg->ee_ext_gamma_11.bits.ee_gamma_lut_u10_37 = PresharpenGammaLut[37];
		gamma_burst_cfg->ee_ext_gamma_12.bits.ee_gamma_lut_u10_38 = PresharpenGammaLut[38];
		gamma_burst_cfg->ee_ext_gamma_12.bits.ee_gamma_lut_u10_39 = PresharpenGammaLut[39];
		gamma_burst_cfg->ee_ext_gamma_12.bits.ee_gamma_lut_u10_40 = PresharpenGammaLut[40];
		gamma_burst_cfg->ee_ext_gamma_13.bits.ee_gamma_lut_u10_41 = PresharpenGammaLut[41];
		gamma_burst_cfg->ee_ext_gamma_13.bits.ee_gamma_lut_u10_42 = PresharpenGammaLut[42];
		gamma_burst_cfg->ee_ext_gamma_13.bits.ee_gamma_lut_u10_43 = PresharpenGammaLut[43];
		gamma_burst_cfg->ee_ext_gamma_14.bits.ee_gamma_lut_u10_44 = PresharpenGammaLut[44];
		gamma_burst_cfg->ee_ext_gamma_14.bits.ee_gamma_lut_u10_45 = PresharpenGammaLut[45];
		gamma_burst_cfg->ee_ext_gamma_14.bits.ee_gamma_lut_u10_46 = PresharpenGammaLut[46];
		gamma_burst_cfg->ee_ext_gamma_15.bits.ee_gamma_lut_u10_47 = PresharpenGammaLut[47];
		gamma_burst_cfg->ee_ext_gamma_15.bits.ee_gamma_lut_u10_48 = PresharpenGammaLut[48];
		gamma_burst_cfg->ee_ext_gamma_15.bits.ee_gamma_lut_u10_49 = PresharpenGammaLut[49];
		gamma_burst_cfg->ee_ext_gamma_16.bits.ee_gamma_lut_u10_50 = PresharpenGammaLut[50];
		gamma_burst_cfg->ee_ext_gamma_16.bits.ee_gamma_lut_u10_51 = PresharpenGammaLut[51];
		gamma_burst_cfg->ee_ext_gamma_16.bits.ee_gamma_lut_u10_52 = PresharpenGammaLut[52];
		gamma_burst_cfg->ee_ext_gamma_17.bits.ee_gamma_lut_u10_53 = PresharpenGammaLut[53];
		gamma_burst_cfg->ee_ext_gamma_17.bits.ee_gamma_lut_u10_54 = PresharpenGammaLut[54];
		gamma_burst_cfg->ee_ext_gamma_17.bits.ee_gamma_lut_u10_55 = PresharpenGammaLut[55];
		gamma_burst_cfg->ee_ext_gamma_18.bits.ee_gamma_lut_u10_56 = PresharpenGammaLut[56];
		gamma_burst_cfg->ee_ext_gamma_18.bits.ee_gamma_lut_u10_57 = PresharpenGammaLut[57];
		gamma_burst_cfg->ee_ext_gamma_18.bits.ee_gamma_lut_u10_58 = PresharpenGammaLut[58];
		gamma_burst_cfg->ee_ext_gamma_19.bits.ee_gamma_lut_u10_59 = PresharpenGammaLut[59];
		gamma_burst_cfg->ee_ext_gamma_19.bits.ee_gamma_lut_u10_60 = PresharpenGammaLut[60];
		gamma_burst_cfg->ee_ext_gamma_19.bits.ee_gamma_lut_u10_61 = PresharpenGammaLut[61];
		gamma_burst_cfg->ee_ext_gamma_20.bits.ee_gamma_lut_u10_62 = PresharpenGammaLut[62];
		gamma_burst_cfg->ee_ext_gamma_20.bits.ee_gamma_lut_u10_63 = PresharpenGammaLut[63];
		gamma_burst_cfg->ee_ext_gamma_20.bits.ee_gamma_lut_u10_64 = PresharpenGammaLut[64];

			/* HW removed: coef registers no longer exist */
			// cpef_burst_cfg->ee_ext_e5c_0.bits.ee_e5c_coef_s11_0 = 256;
			/* HW removed: coef registers no longer exist */
			// cpef_burst_cfg->ee_ext_e5c_0.bits.ee_e5c_coef_s11_1 = -32;
			/* HW removed: coef registers no longer exist */
			// cpef_burst_cfg->ee_ext_e5c_1.bits.ee_e5c_coef_s11_2 = -32;
			/* HW removed: coef registers no longer exist */
			// cpef_burst_cfg->ee_ext_e5c_1.bits.ee_e5c_coef_s11_3 = 0;
			/* HW removed: coef registers no longer exist */
			// cpef_burst_cfg->ee_ext_e5c_2.bits.ee_e5c_coef_s11_4 = 0;
			/* HW removed: coef registers no longer exist */
			// cpef_burst_cfg->ee_ext_e5c_2.bits.ee_e5c_coef_s11_5 = 0;

		cpef_burst_cfg->ee_ext_e5c_2.bits.ee_e5c_enh = runtime->edge_ext_attr.E5cEnhance;

			/* HW removed: coef registers no longer exist */
			// cpef_burst_cfg->ee_ext_e5a_0.bits.ee_e5a_coef_s11_0 = 164;
			/* HW removed: coef registers no longer exist */
			// cpef_burst_cfg->ee_ext_e5a_0.bits.ee_e5a_coef_s11_1 = 22;
			/* HW removed: coef registers no longer exist */
			// cpef_burst_cfg->ee_ext_e5a_1.bits.ee_e5a_coef_s11_2 = -13;
			/* HW removed: coef registers no longer exist */
			// cpef_burst_cfg->ee_ext_e5a_1.bits.ee_e5a_coef_s11_3 = -22;
			/* HW removed: coef registers no longer exist */
			// cpef_burst_cfg->ee_ext_e5a_2.bits.ee_e5a_coef_s11_4 = -15;
			/* HW removed: coef registers no longer exist */
			// cpef_burst_cfg->ee_ext_e5a_2.bits.ee_e5a_coef_s11_5 = 2;

		cpef_burst_cfg->ee_ext_e5a_2.bits.ee_e5a_enh = runtime->edge_ext_attr.E5aEnhance;

			/* HW removed: coef registers no longer exist */
			// cpef_burst_cfg->ee_ext_e5b_0.bits.ee_e5b_coef_s11_0 = 104;
			/* HW removed: coef registers no longer exist */
			// cpef_burst_cfg->ee_ext_e5b_0.bits.ee_e5b_coef_s11_1 = 35;
			/* HW removed: coef registers no longer exist */
			// cpef_burst_cfg->ee_ext_e5b_1.bits.ee_e5b_coef_s11_2 = 4;
			/* HW removed: coef registers no longer exist */
			// cpef_burst_cfg->ee_ext_e5b_1.bits.ee_e5b_coef_s11_3 = -18;
			/* HW removed: coef registers no longer exist */
			// cpef_burst_cfg->ee_ext_e5b_2.bits.ee_e5b_coef_s11_4 = -20;
			/* HW removed: coef registers no longer exist */
			// cpef_burst_cfg->ee_ext_e5b_2.bits.ee_e5b_coef_s11_5 = -7;

		cpef_burst_cfg->ee_ext_e5b_2.bits.ee_e5b_enh = runtime->edge_ext_attr.E5bEnhance;

		cpef_burst_cfg->ee_ext_e7_0.bits.ee_e5b2_coef_s11_0 = 104;
		cpef_burst_cfg->ee_ext_e7_0.bits.ee_e5b2_coef_s11_1 = 35;
		cpef_burst_cfg->ee_ext_e7_1.bits.ee_e5b2_coef_s11_2 = 4;
		cpef_burst_cfg->ee_ext_e7_1.bits.ee_e5b2_coef_s11_3 = -18;
		cpef_burst_cfg->ee_ext_e7_2.bits.ee_e5b2_coef_s11_4 = -20;
		cpef_burst_cfg->ee_ext_e7_2.bits.ee_e5b2_coef_s11_5 = -7;

		cpef_burst_cfg->ee_ext_e7_2.bits.ee_e5b2_enh = runtime->edge_ext_attr.E7Enhance;

		reg0_burst_cfg->ee_ext_norm.bits.ee_e5c_norm = 8;
		reg0_burst_cfg->ee_ext_norm.bits.ee_e5a_norm = 8;
		reg0_burst_cfg->ee_ext_norm.bits.ee_e5b_norm = 8;
		reg0_burst_cfg->ee_ext_norm.bits.ee_e5b2_norm = 8;
		reg0_burst_cfg->ee_ext_norm.bits.ee_eng_norm = 0;
		reg0_burst_cfg->ee_ext_norm.bits.ee_con_norm = 0;
		reg0_burst_cfg->ee_ext_norm.bits.ee_con_eng_wt = runtime->presharpen_attr.ConEngBlendWt;

		reg0_burst_cfg->ee_ext_luma_blend.bits.ee_blend_th = runtime->edge_ext_attr.BlendThrLow;
		reg0_burst_cfg->ee_ext_luma_blend.bits.ee_blend_slope = runtime->presharpen_param_out.ExtBlendSlope;
		reg0_burst_cfg->ee_ext_luma_blend.bits.ee_blend_w1 = runtime->edge_ext_attr.BlendWgtLow;
		reg0_burst_cfg->ee_ext_luma_blend.bits.ee_blend_w2 = runtime->edge_ext_attr.BlendWgtHigh;

		reg0_burst_cfg->ee_ext_region_0.bits.ee_th_flat = runtime->presharpen_attr.FlatThr;
		reg0_burst_cfg->ee_ext_region_0.bits.ee_th_edge = runtime->presharpen_attr.EdgeThr;
		reg0_burst_cfg->ee_ext_region_0.bits.ee_th_flat_hld = runtime->presharpen_attr.FlatThrHLD;
		reg0_burst_cfg->ee_ext_region_1.bits.ee_th_edge_hld = runtime->presharpen_attr.EdgeThrHLD;
		reg0_burst_cfg->ee_ext_region_1.bits.ee_th_lum_hld = runtime->presharpen_attr.LumaThrHLD;

		reg1_burst_cfg->ee_ext_region_2.bits.ee_thin_wt_for_flat = runtime->edge_ext_attr.ThinWgtFlat;
		reg1_burst_cfg->ee_ext_region_2.bits.ee_thin_wt_for_edge = runtime->edge_ext_attr.ThinWgtEdge;
		reg1_burst_cfg->ee_ext_region_2.bits.ee_thin_wt_hld_flat = runtime->edge_ext_attr.ThinWgtFlatHLD;
		reg1_burst_cfg->ee_ext_region_2.bits.ee_thin_wt_hld_edge = runtime->edge_ext_attr.ThinWgtEdgeHLD;
		reg1_burst_cfg->ee_ext_region_2.bits.ee_region_str_enable = edge_ext_attr->RegionStrEn;

		reg1_burst_cfg->ee_ext_region_3.bits.ee_str_flat_region = runtime->presharpen_attr.FlatStr;
		reg1_burst_cfg->ee_ext_region_3.bits.ee_str_edge_region = runtime->presharpen_attr.EdgeStr;
		reg1_burst_cfg->ee_ext_region_3.bits.ee_thin_enh = runtime->presharpen_attr.ThinStr;
		reg1_burst_cfg->ee_ext_region_3.bits.ee_robust_enh = runtime->presharpen_attr.RobustStr;

		reg1_burst_cfg->ee_ext_region_4.bits.ee_slope_con_eng_hld = runtime->presharpen_param_out.ConEngSlopeHLD;
		reg1_burst_cfg->ee_ext_region_4.bits.ee_slope_con_eng = runtime->presharpen_param_out.ConEngSlope;

		reg1_burst_cfg->ee_ext_region_5.bits.ee_slope_flat_region = runtime->presharpen_attr.StrFlatSlope;
		reg1_burst_cfg->ee_ext_region_5.bits.ee_slope_edge_region = runtime->presharpen_attr.StrEdgeSlope;

		reg1_burst_cfg->ee_ext_region_6.bits.ee_thin_wt_uhf_hf = runtime->edge_ext_attr.ThinWgtUHF_HF;
		reg1_burst_cfg->ee_ext_region_6.bits.ee_robust_wt_hf_shf = runtime->edge_ext_attr.RobustWgtHF_SHF;
		reg1_burst_cfg->ee_ext_region_6.bits.ee_thin_wt_against_shf = runtime->edge_ext_attr.ThinWgtAgainstSHF;
		reg1_burst_cfg->ee_ext_region_6.bits.ee_robust_wt_against_mf =
			runtime->edge_ext_attr.RobustWgtAgainstMF;
		reg1_burst_cfg->ee_ext_region_6.bits.ee_thin_hld_wt_uhf_hf = runtime->edge_ext_attr.ThinWgtUHF_HF_HLD;
		reg1_burst_cfg->ee_ext_region_6.bits.ee_robust_hld_wt_hf_shf =
			runtime->edge_ext_attr.RobustWgtHF_SHF_HLD;
		reg1_burst_cfg->ee_ext_region_6.bits.ee_thin_hld_wt_against_shf =
			runtime->edge_ext_attr.ThinWgtAgainstSHF_HLD;
		reg1_burst_cfg->ee_ext_region_6.bits.ee_robust_hld_wt_against_mf =
			runtime->edge_ext_attr.RobustWgtAgainstMF_HLD;

		burst_cfg->ee_add_overshoot_0.bits.ee_th_overshoot = runtime->refine_attr.OvershootThr;
		burst_cfg->ee_add_overshoot_0.bits.ee_th_undershoot_lum = runtime->refine_attr.UshootLumThrLow;
		burst_cfg->ee_add_overshoot_0.bits.ee_th_undershoot_eng = runtime->refine_attr.UshootEngThrLow;
		burst_cfg->ee_add_overshoot_0.bits.ee_th_undershoot = runtime->refine_attr.UndershootThr;

		burst_cfg->ee_add_overshoot_1.bits.ee_over_under_shoot_enable = refine_attr->OverUnderShootEn;
		burst_cfg->ee_add_overshoot_1.bits.ee_wt_overshoot = runtime->refine_attr.OshootWgtHigh;
		burst_cfg->ee_add_overshoot_1.bits.ee_wt_undershoot = runtime->refine_attr.UshootWgtHigh;

		burst_cfg->ee_add_overshoot_2.bits.ee_slope_overshoot = runtime->refine_attr.OshootSlope;
		burst_cfg->ee_add_overshoot_2.bits.ee_slope_undershoot = runtime->refine_attr.UshootSlope;

		burst_cfg->ee_add_overshoot_3.bits.ee_slope_undershoot_lum =
			runtime->presharpen_param_out.UshootLumSlope;
		burst_cfg->ee_add_overshoot_3.bits.ee_slope_undershoot_eng =
			runtime->presharpen_param_out.UshootEngSlope;

		burst_cfg->ee_add_overshoot_4.bits.ee_ushoot_clampwt_lum = runtime->refine_attr.UshootLumClampWgt;
		burst_cfg->ee_add_overshoot_4.bits.ee_ushoot_clampwt_eng = runtime->refine_attr.UshootEngClampWgt;
		burst_cfg->ee_add_overshoot_4.bits.ee_ushoot_str_lum_eng = runtime->refine_attr.UshootLumEngStr;
		burst_cfg->ee_add_overshoot_4.bits.ee_ushoot_norm_lum_eng = runtime->refine_attr.UshootLumEngNorm;

		burst_cfg->ee_add_refine_0.bits.ee_refine_by_lum_th_low = runtime->refine_attr.LumaLowThr;
		burst_cfg->ee_add_refine_0.bits.ee_refine_by_lum_th_high = runtime->refine_attr.LumaHighThr;
		burst_cfg->ee_add_refine_0.bits.ee_refine_by_lum_step_low = runtime->refine_attr.LumaLowStep;
		burst_cfg->ee_add_refine_0.bits.ee_refine_by_lum_step_high = runtime->refine_attr.LumaHighStep;

		burst_cfg->ee_add_refine_1.bits.ee_refine_edge_type_sel = refine_attr->RefineEdgeType;
		burst_cfg->ee_add_refine_1.bits.ee_refine_by_edge_th_low = runtime->refine_attr.EdgeLowThr;
		burst_cfg->ee_add_refine_1.bits.ee_refine_by_edge_th_high = runtime->refine_attr.EdgeHighThr;
		burst_cfg->ee_add_refine_1.bits.ee_refine_by_edge_step_low = runtime->refine_attr.EdgeLowStep;
		burst_cfg->ee_add_refine_1.bits.ee_refine_by_edge_step_high = runtime->refine_attr.EdgeHighStep;

		burst_cfg->ee_add_refine_2.bits.ee_refine_by_lum_lut_low_u8_0 = runtime->refine_attr.LumaLowLut[0];
		burst_cfg->ee_add_refine_2.bits.ee_refine_by_lum_lut_low_u8_1 = runtime->refine_attr.LumaLowLut[1];
		burst_cfg->ee_add_refine_2.bits.ee_refine_by_lum_lut_low_u8_2 = runtime->refine_attr.LumaLowLut[2];
		burst_cfg->ee_add_refine_2.bits.ee_refine_by_lum_lut_low_u8_3 = runtime->refine_attr.LumaLowLut[3];
		burst_cfg->ee_add_refine_3.bits.ee_refine_by_lum_lut_low_u8_4 = runtime->refine_attr.LumaLowLut[4];
		burst_cfg->ee_add_refine_3.bits.ee_refine_by_lum_lut_low_u8_5 = runtime->refine_attr.LumaLowLut[5];
		burst_cfg->ee_add_refine_3.bits.ee_refine_by_lum_lut_low_u8_6 = runtime->refine_attr.LumaLowLut[6];
		burst_cfg->ee_add_refine_3.bits.ee_refine_by_lum_lut_low_u8_7 = runtime->refine_attr.LumaLowLut[7];

		burst_cfg->ee_add_refine_4.bits.ee_refine_by_lum_lut_high_u8_0 = runtime->refine_attr.LumaHighLut[0];
		burst_cfg->ee_add_refine_4.bits.ee_refine_by_lum_lut_high_u8_1 = runtime->refine_attr.LumaHighLut[1];
		burst_cfg->ee_add_refine_4.bits.ee_refine_by_lum_lut_high_u8_2 = runtime->refine_attr.LumaHighLut[2];
		burst_cfg->ee_add_refine_4.bits.ee_refine_by_lum_lut_high_u8_3 = runtime->refine_attr.LumaHighLut[3];
		burst_cfg->ee_add_refine_5.bits.ee_refine_by_lum_lut_high_u8_4 = runtime->refine_attr.LumaHighLut[4];
		burst_cfg->ee_add_refine_5.bits.ee_refine_by_lum_lut_high_u8_5 = runtime->refine_attr.LumaHighLut[5];
		burst_cfg->ee_add_refine_5.bits.ee_refine_by_lum_lut_high_u8_6 = runtime->refine_attr.LumaHighLut[6];
		burst_cfg->ee_add_refine_5.bits.ee_refine_by_lum_lut_high_u8_7 = runtime->refine_attr.LumaHighLut[7];

		burst_cfg->ee_add_refine_6.bits.ee_refine_by_edge_lut_low_u8_0 = runtime->refine_attr.EdgeLowLut[0];
		burst_cfg->ee_add_refine_6.bits.ee_refine_by_edge_lut_low_u8_1 = runtime->refine_attr.EdgeLowLut[1];
		burst_cfg->ee_add_refine_6.bits.ee_refine_by_edge_lut_low_u8_2 = runtime->refine_attr.EdgeLowLut[2];
		burst_cfg->ee_add_refine_6.bits.ee_refine_by_edge_lut_low_u8_3 = runtime->refine_attr.EdgeLowLut[3];
		burst_cfg->ee_add_refine_7.bits.ee_refine_by_edge_lut_low_u8_4 = runtime->refine_attr.EdgeLowLut[4];
		burst_cfg->ee_add_refine_7.bits.ee_refine_by_edge_lut_low_u8_5 = runtime->refine_attr.EdgeLowLut[5];
		burst_cfg->ee_add_refine_7.bits.ee_refine_by_edge_lut_low_u8_6 = runtime->refine_attr.EdgeLowLut[6];
		burst_cfg->ee_add_refine_7.bits.ee_refine_by_edge_lut_low_u8_7 = runtime->refine_attr.EdgeLowLut[7];

		burst_cfg->ee_add_refine_8.bits.ee_refine_by_edge_lut_high_u8_0 = runtime->refine_attr.EdgeHighLut[0];
		burst_cfg->ee_add_refine_8.bits.ee_refine_by_edge_lut_high_u8_1 = runtime->refine_attr.EdgeHighLut[1];
		burst_cfg->ee_add_refine_8.bits.ee_refine_by_edge_lut_high_u8_2 = runtime->refine_attr.EdgeHighLut[2];
		burst_cfg->ee_add_refine_8.bits.ee_refine_by_edge_lut_high_u8_3 = runtime->refine_attr.EdgeHighLut[3];
		burst_cfg->ee_add_refine_9.bits.ee_refine_by_edge_lut_high_u8_4 = runtime->refine_attr.EdgeHighLut[4];
		burst_cfg->ee_add_refine_9.bits.ee_refine_by_edge_lut_high_u8_5 = runtime->refine_attr.EdgeHighLut[5];
		burst_cfg->ee_add_refine_9.bits.ee_refine_by_edge_lut_high_u8_6 = runtime->refine_attr.EdgeHighLut[6];
		burst_cfg->ee_add_refine_9.bits.ee_refine_by_edge_lut_high_u8_7 = runtime->refine_attr.EdgeHighLut[7];

		/* PRE_EE_FRONT only exposes 32 6-bit slots (lut_00..lut_31);
		 * ee_add_chroma_6 bit12 is ee_chroma_adptctrl_en. So
		 * HueShtCtrl[32] has no register here and is ignored, while
		 * Sharpen (POST_EE) does have 33 slots. The array stays 33 on
		 * purpose: it is shared API / PQ bin ABI, shrinking it to 32
		 * would break the bin layout for zero benefit.
		 */
		burst_cfg->ee_add_chroma_0.bits.ee_chroma_adptctrl_lut_00 = runtime->presharpen_attr.HueShtCtrl[0];
		burst_cfg->ee_add_chroma_0.bits.ee_chroma_adptctrl_lut_01 = runtime->presharpen_attr.HueShtCtrl[1];
		burst_cfg->ee_add_chroma_0.bits.ee_chroma_adptctrl_lut_02 = runtime->presharpen_attr.HueShtCtrl[2];
		burst_cfg->ee_add_chroma_0.bits.ee_chroma_adptctrl_lut_03 = runtime->presharpen_attr.HueShtCtrl[3];
		burst_cfg->ee_add_chroma_0.bits.ee_chroma_adptctrl_lut_04 = runtime->presharpen_attr.HueShtCtrl[4];
		burst_cfg->ee_add_chroma_1.bits.ee_chroma_adptctrl_lut_05 = runtime->presharpen_attr.HueShtCtrl[5];
		burst_cfg->ee_add_chroma_1.bits.ee_chroma_adptctrl_lut_06 = runtime->presharpen_attr.HueShtCtrl[6];
		burst_cfg->ee_add_chroma_1.bits.ee_chroma_adptctrl_lut_07 = runtime->presharpen_attr.HueShtCtrl[7];
		burst_cfg->ee_add_chroma_1.bits.ee_chroma_adptctrl_lut_08 = runtime->presharpen_attr.HueShtCtrl[8];
		burst_cfg->ee_add_chroma_1.bits.ee_chroma_adptctrl_lut_09 = runtime->presharpen_attr.HueShtCtrl[9];
		burst_cfg->ee_add_chroma_2.bits.ee_chroma_adptctrl_lut_10 = runtime->presharpen_attr.HueShtCtrl[10];
		burst_cfg->ee_add_chroma_2.bits.ee_chroma_adptctrl_lut_11 = runtime->presharpen_attr.HueShtCtrl[11];
		burst_cfg->ee_add_chroma_2.bits.ee_chroma_adptctrl_lut_12 = runtime->presharpen_attr.HueShtCtrl[12];
		burst_cfg->ee_add_chroma_2.bits.ee_chroma_adptctrl_lut_13 = runtime->presharpen_attr.HueShtCtrl[13];
		burst_cfg->ee_add_chroma_2.bits.ee_chroma_adptctrl_lut_14 = runtime->presharpen_attr.HueShtCtrl[14];
		burst_cfg->ee_add_chroma_3.bits.ee_chroma_adptctrl_lut_15 = runtime->presharpen_attr.HueShtCtrl[15];
		burst_cfg->ee_add_chroma_3.bits.ee_chroma_adptctrl_lut_16 = runtime->presharpen_attr.HueShtCtrl[16];
		burst_cfg->ee_add_chroma_3.bits.ee_chroma_adptctrl_lut_17 = runtime->presharpen_attr.HueShtCtrl[17];
		burst_cfg->ee_add_chroma_3.bits.ee_chroma_adptctrl_lut_18 = runtime->presharpen_attr.HueShtCtrl[18];
		burst_cfg->ee_add_chroma_3.bits.ee_chroma_adptctrl_lut_19 = runtime->presharpen_attr.HueShtCtrl[19];
		burst_cfg->ee_add_chroma_4.bits.ee_chroma_adptctrl_lut_20 = runtime->presharpen_attr.HueShtCtrl[20];
		burst_cfg->ee_add_chroma_4.bits.ee_chroma_adptctrl_lut_21 = runtime->presharpen_attr.HueShtCtrl[21];
		burst_cfg->ee_add_chroma_4.bits.ee_chroma_adptctrl_lut_22 = runtime->presharpen_attr.HueShtCtrl[22];
		burst_cfg->ee_add_chroma_4.bits.ee_chroma_adptctrl_lut_23 = runtime->presharpen_attr.HueShtCtrl[23];
		burst_cfg->ee_add_chroma_4.bits.ee_chroma_adptctrl_lut_24 = runtime->presharpen_attr.HueShtCtrl[24];
		burst_cfg->ee_add_chroma_5.bits.ee_chroma_adptctrl_lut_25 = runtime->presharpen_attr.HueShtCtrl[25];
		burst_cfg->ee_add_chroma_5.bits.ee_chroma_adptctrl_lut_26 = runtime->presharpen_attr.HueShtCtrl[26];
		burst_cfg->ee_add_chroma_5.bits.ee_chroma_adptctrl_lut_27 = runtime->presharpen_attr.HueShtCtrl[27];
		burst_cfg->ee_add_chroma_5.bits.ee_chroma_adptctrl_lut_28 = runtime->presharpen_attr.HueShtCtrl[28];
		burst_cfg->ee_add_chroma_5.bits.ee_chroma_adptctrl_lut_29 = runtime->presharpen_attr.HueShtCtrl[29];
		burst_cfg->ee_add_chroma_6.bits.ee_chroma_adptctrl_lut_30 = runtime->presharpen_attr.HueShtCtrl[30];
		burst_cfg->ee_add_chroma_6.bits.ee_chroma_adptctrl_lut_31 = runtime->presharpen_attr.HueShtCtrl[31];

		burst_cfg->ee_add_chroma_6.bits.ee_chroma_adptctrl_en = presharpen_attr->SatShtCtrlEn;
		burst_cfg->ee_add_chroma_6.bits.ee_chroma_amp_lut_slope_0 =
			runtime->presharpen_param_out.SatShtGainSlope[0];

		burst_cfg->ee_add_chroma_7.bits.ee_chroma_amp_lut_slope_1 =
			runtime->presharpen_param_out.SatShtGainSlope[1];
		burst_cfg->ee_add_chroma_7.bits.ee_chroma_amp_lut_slope_2 =
			runtime->presharpen_param_out.SatShtGainSlope[2];
		burst_cfg->ee_add_chroma_8.bits.ee_chroma_amp_lut_in_0 = runtime->presharpen_attr.SatShtGainIn[0];
		burst_cfg->ee_add_chroma_8.bits.ee_chroma_amp_lut_in_1 = runtime->presharpen_attr.SatShtGainIn[1];
		burst_cfg->ee_add_chroma_8.bits.ee_chroma_amp_lut_in_2 = runtime->presharpen_attr.SatShtGainIn[2];
		burst_cfg->ee_add_chroma_8.bits.ee_chroma_amp_lut_in_3 = runtime->presharpen_attr.SatShtGainIn[3];
		burst_cfg->ee_add_chroma_9.bits.ee_chroma_amp_lut_out_0 = runtime->presharpen_attr.SatShtGainOut[0];
		burst_cfg->ee_add_chroma_9.bits.ee_chroma_amp_lut_out_1 = runtime->presharpen_attr.SatShtGainOut[1];
		burst_cfg->ee_add_chroma_9.bits.ee_chroma_amp_lut_out_2 = runtime->presharpen_attr.SatShtGainOut[2];
		burst_cfg->ee_add_chroma_9.bits.ee_chroma_amp_lut_out_3 = runtime->presharpen_attr.SatShtGainOut[3];

		// TODO: reg not found
		//presharpen_cfg->ee_param_auto_enable = presharpen_attr->ParamAutoEn;
		//presharpen_cfg->ee_edge_th_low = runtime->presharpen_attr.EdgeLowEndThr;
		//presharpen_cfg->ee_edge_th_mid = runtime->presharpen_attr.EdgeMidEndThr;
		//presharpen_cfg->ee_edge_th_high = runtime->presharpen_attr.EdgeHighEndThr;
		//presharpen_cfg->ee_edge_th_out_format = presharpen_attr->EdgeOutFormat;
	}

	runtime->postprocess_updated = CVI_FALSE;
	return ret;
}

