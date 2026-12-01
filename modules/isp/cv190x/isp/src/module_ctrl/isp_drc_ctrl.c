/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_drc_ctrl.c
 * Description:
 *
 */

#include <stdlib.h>
#include "cvi_comm_isp.h"
#include "isp_main_local.h"
#include "isp_debug.h"
#include "isp_defines.h"
#include "isp_ioctl.h"

#include "isp_sts_ref.h"
#include "isp_tun_buf_ctrl.h"
#include "isp_interpolate.h"
#include "cvi_isp.h"
#include "cvi_ae.h"
#include "isp_3a.h"
#include "isp_sts_ctrl.h"

#include "isp_drc_ctrl.h"
#include "isp_rgbgamma_ctrl.h"
#include "isp_mgr_buf.h"

static CVI_S32 isp_drc_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_drc_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_drc_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_drc_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_drc_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl drc_mod = {
	.init = isp_drc_ctrl_init,
	.uninit = isp_drc_ctrl_uninit,
	.suspend = isp_drc_ctrl_suspend,
	.resume = isp_drc_ctrl_resume,
	.ctrl = isp_drc_ctrl_ctrl
};

static CVI_S32 isp_drc_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_drc_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_drc_ctrl_process(VI_PIPE ViPipe);
static CVI_S32 isp_drc_ctrl_postprocess(VI_PIPE ViPipe);

static CVI_S32 isp_drc_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_drc_ctrl_runtime *runtime = _get_drc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;
	runtime->drc_param_in.UpdateLut = CVI_TRUE;

	isp_algo_drc_init();

	return ret;
}

static CVI_S32 isp_drc_ctrl_uninit(VI_PIPE ViPipe)
{
	UNUSED(ViPipe);
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	isp_algo_drc_uninit();

	return ret;
}

static CVI_S32 isp_drc_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_drc_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_drc_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_drc_ctrl_runtime *runtime = _get_drc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_drc_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassDrc;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassDrc = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_drc_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_drc_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_drc_ctrl_process(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_drc_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_drc_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_drc_ctrl_runtime *runtime = _get_drc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_DRC_ATTR_S *drc_attr = NULL;

	isp_drc_ctrl_get_drc_attr(ViPipe, &drc_attr);

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(drc_attr->UpdateInterval, 1);

	is_preprocess_update = (runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0);

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	// No need to update parameters if disable. Because its meaningless
	if (!drc_attr->Enable || runtime->is_module_bypass)
		return ret;

	if (drc_attr->enOpType == OP_TYPE_MANUAL) {
		#define MANUAL(_attr, _param) \
		runtime->_attr._param = _attr->stManual._param

		MANUAL(drc_attr, Strength);
		MANUAL(drc_attr, StrengthMin);
		MANUAL(drc_attr, StrengthMax);

		#undef MANUAL
	} else {
		#define AUTO(_attr, _param, type) \
		runtime->_attr._param = INTERPOLATE_LINEAR(ViPipe, type, _attr->stAuto._param)

		AUTO(drc_attr, Strength, INTPLT_LV);
		AUTO(drc_attr, StrengthMin, INTPLT_LV);
		AUTO(drc_attr, StrengthMax, INTPLT_LV);

		#undef AUTO
	}

	runtime->drc_param_in.SaturationLow = drc_attr->SaturationLow;
	runtime->drc_param_in.SaturationHigh = drc_attr->SaturationHigh;
	runtime->drc_param_in.ContrastLow = drc_attr->ContrastLow;
	runtime->drc_param_in.ContrastHigh = drc_attr->ContrastHigh;
	runtime->drc_param_in.AdaptiveRatio = drc_attr->AdaptiveRatio;
	runtime->drc_param_in.AdaptiveLowStr = drc_attr->AdaptiveLowStr;
	runtime->drc_param_in.AdaptiveHighStr = drc_attr->AdaptiveHighStr;
	runtime->drc_param_in.ColorSuppStr = drc_attr->ColorSuppStr;

	runtime->drc_param_in.AutoMode = drc_attr->AutoMode;
	runtime->drc_param_in.frame_idx = algoResult->u32FrameIdx;
	runtime->drc_param_in.Strength = runtime->drc_attr.Strength;
	runtime->drc_param_in.StrengthMin = runtime->drc_attr.StrengthMin;
	runtime->drc_param_in.StrengthMax = runtime->drc_attr.StrengthMax;

	ISP_RLSC_STATISTICS_S *p_rlsc_sts = NULL;

	isp_sts_ctrl_get_rlsc_sts(ViPipe, &p_rlsc_sts);

	if (p_rlsc_sts != NULL) {
		runtime->drc_param_in.rlsc_g_hist = ISP_PTR_CAST_PTR(p_rlsc_sts->hist_g);
	} else {
		runtime->drc_param_in.rlsc_g_hist = ISP_PTR_CAST_PTR(NULL);
	}

	runtime->process_updated = CVI_TRUE;

	return ret;
}

static CVI_S32 isp_drc_ctrl_process(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_drc_ctrl_runtime *runtime = _get_drc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (runtime->process_updated == CVI_FALSE)
		return ret;

	ret = isp_algo_drc_main(
		(struct drc_param_in *)&runtime->drc_param_in,
		(struct drc_param_out *)&runtime->drc_param_out
	);

	runtime->process_updated = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_drc_ctrl_postprocess(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_drc_ctrl_runtime *runtime = _get_drc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_drc_config *drc_cfg =
		(struct sop_vip_isp_drc_config *)&(post_addr->tun_cfg[tun_idx].drc_cfg);

	const ISP_DRC_ATTR_S *drc_attr = NULL;

	isp_drc_ctrl_get_drc_attr(ViPipe, &drc_attr);

	// subimg calculation
	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	CVI_U32 BlockNumH = drc_attr->BlockNumW * pstIspCtx->stSysRect.u32Height / pstIspCtx->stSysRect.u32Width;

	BlockNumH = MINMAX(BlockNumH, 7, 47);

	int sub_img_width = drc_attr->BlockNumW + 1;
	int sub_img_height = BlockNumH + 1;
	int img_width = pstIspCtx->stSysRect.u32Width;
	int img_height = pstIspCtx->stSysRect.u32Height;
	int subimg_ratio_hori = img_width * 64 / sub_img_width;
	int subimg_ratio_vert = img_height * 64 / sub_img_height;

	unsigned int subimg_ratio_hori_div = sub_img_width * 65536 / img_width;
	unsigned int subimg_ratio_vert_div = sub_img_height * 65536 / img_height;

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	if (is_postprocess_update == CVI_FALSE) {
		drc_cfg->update = 0;
	} else {
		drc_cfg->update = 1;
		drc_cfg->drc_enable = drc_attr->Enable && !runtime->is_module_bypass;
		drc_cfg->drc_subimg_width = drc_attr->BlockNumW;
		drc_cfg->drc_subimg_height = BlockNumH;
		drc_cfg->drc_subimg_ratio_hori = subimg_ratio_hori;
		drc_cfg->drc_subimg_ratio_vert = subimg_ratio_vert;
		drc_cfg->drc_subimg_ratio_hori_div = subimg_ratio_hori_div;
		drc_cfg->drc_subimg_ratio_vert_div = subimg_ratio_vert_div;
		drc_cfg->drc_subimg_lpf_mode = 2;
		drc_cfg->drc_intensity_mode = 0;
		drc_cfg->drc_tone_curve_enable = 0;
		drc_cfg->drc_strength = runtime->drc_param_out.reg_drc_strength;

		struct sop_vip_isp_drc_tun_0_cfg *drc_tun_cfg_0 = &(drc_cfg->burst_cfg_0);
		struct sop_vip_isp_drc_tun_1_cfg *drc_tun_cfg_1 = &(drc_cfg->burst_cfg_1);

		drc_tun_cfg_0->hori_lpf_th12.bits.lpf_th1 = 1536;
		drc_tun_cfg_0->hori_lpf_th12.bits.lpf_th2 = 2048;
		drc_tun_cfg_0->hori_lpf_th34.bits.lpf_th3 = 2560;
		drc_tun_cfg_0->hori_lpf_th34.bits.lpf_th4 = 3072;
		drc_tun_cfg_0->hori_lpf_th56.bits.lpf_th5 = 3200;
		drc_tun_cfg_0->hori_lpf_th56.bits.lpf_th6 = 3500;

		drc_tun_cfg_1->fbc_mode.bits.fbc_en = 1;
		drc_tun_cfg_1->fbc_mode.bits.fbc_raito = drc_attr->FSBPstr;
		drc_tun_cfg_1->anti_halo.bits.anti_halo = drc_attr->DeFlareMode;
		drc_tun_cfg_1->anti_halo.bits.anti_halo_ratio = drc_attr->DeFlareRatio;
		drc_tun_cfg_1->anti_halo.bits.anti_halo_slope = drc_attr->DeFlareSlope;

		drc_tun_cfg_1->ltm_en.bits.oc_en = 1;
		drc_tun_cfg_1->ltm_en.bits.gain_ctrl_en = 1;
		drc_tun_cfg_1->gain_ctrl.bits.max_gain = drc_attr->GainUB;
		drc_tun_cfg_1->gain_ctrl.bits.min_gain = drc_attr->GainLB;
		// REMOVED: gain_protect field removed from hardware
		drc_tun_cfg_1->sat_threshold.bits.sat_th = drc_attr->ColorSuppThr;
		drc_tun_cfg_1->sat_reduction_delta.bits.sat_delta = runtime->drc_param_out.reg_drc_sat_delta;
		drc_tun_cfg_1->sat_reduction_delta.bits.sat_wt_low = drc_attr->ColorSuppLow;

		drc_tun_cfg_1->yv_bld_lut_0_4.bits.yvbld_lut_0 = runtime->drc_param_out.reg_drc_yv_bld_lut[0];
		drc_tun_cfg_1->yv_bld_lut_0_4.bits.yvbld_lut_1 = runtime->drc_param_out.reg_drc_yv_bld_lut[1];
		drc_tun_cfg_1->yv_bld_lut_0_4.bits.yvbld_lut_2 = runtime->drc_param_out.reg_drc_yv_bld_lut[2];
		drc_tun_cfg_1->yv_bld_lut_0_4.bits.yvbld_lut_3 = runtime->drc_param_out.reg_drc_yv_bld_lut[3];
		drc_tun_cfg_1->yv_bld_lut_0_4.bits.yvbld_lut_4 = runtime->drc_param_out.reg_drc_yv_bld_lut[4];
		drc_tun_cfg_1->yv_bld_lut_5_8.bits.yvbld_lut_5 = runtime->drc_param_out.reg_drc_yv_bld_lut[5];
		drc_tun_cfg_1->yv_bld_lut_5_8.bits.yvbld_lut_6 = runtime->drc_param_out.reg_drc_yv_bld_lut[6];
		drc_tun_cfg_1->yv_bld_lut_5_8.bits.yvbld_lut_7 = runtime->drc_param_out.reg_drc_yv_bld_lut[7];
		drc_tun_cfg_1->yv_bld_lut_5_8.bits.yvbld_lut_8 = runtime->drc_param_out.reg_drc_yv_bld_lut[8];

		drc_tun_cfg_1->input_bld_lut_0_3.bits.inbld_lut_0 =
			runtime->drc_param_out.reg_drc_input_bld_lut[0];
		drc_tun_cfg_1->input_bld_lut_0_3.bits.inbld_lut_1 =
			runtime->drc_param_out.reg_drc_input_bld_lut[1];
		drc_tun_cfg_1->input_bld_lut_0_3.bits.inbld_lut_2 =
			runtime->drc_param_out.reg_drc_input_bld_lut[2];
		drc_tun_cfg_1->input_bld_lut_0_3.bits.inbld_lut_3 =
			runtime->drc_param_out.reg_drc_input_bld_lut[3];
		drc_tun_cfg_1->input_bld_lut_4_7.bits.inbld_lut_4 =
			runtime->drc_param_out.reg_drc_input_bld_lut[4];
		drc_tun_cfg_1->input_bld_lut_4_7.bits.inbld_lut_5 =
			runtime->drc_param_out.reg_drc_input_bld_lut[5];
		drc_tun_cfg_1->input_bld_lut_4_7.bits.inbld_lut_6 =
			runtime->drc_param_out.reg_drc_input_bld_lut[6];
		drc_tun_cfg_1->input_bld_lut_4_7.bits.inbld_lut_7 =
			runtime->drc_param_out.reg_drc_input_bld_lut[7];
		drc_tun_cfg_1->input_bld_lut_8.bits.inbld_lut_8 =
			runtime->drc_param_out.reg_drc_input_bld_lut[8];

		drc_tun_cfg_1->outbld_curve_l_lut_0_3.bits.oc_l_lut_0 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[0];
		drc_tun_cfg_1->outbld_curve_l_lut_0_3.bits.oc_l_lut_1 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[1];
		drc_tun_cfg_1->outbld_curve_l_lut_0_3.bits.oc_l_lut_2 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[2];
		drc_tun_cfg_1->outbld_curve_l_lut_0_3.bits.oc_l_lut_3 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[3];

		drc_tun_cfg_1->outbld_curve_l_lut_4_7.bits.oc_l_lut_4 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[4];
		drc_tun_cfg_1->outbld_curve_l_lut_4_7.bits.oc_l_lut_5 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[5];
		drc_tun_cfg_1->outbld_curve_l_lut_4_7.bits.oc_l_lut_6 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[6];
		drc_tun_cfg_1->outbld_curve_l_lut_4_7.bits.oc_l_lut_7 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[7];

		drc_tun_cfg_1->outbld_curve_l_lut_8_11.bits.oc_l_lut_8 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[8];
		drc_tun_cfg_1->outbld_curve_l_lut_8_11.bits.oc_l_lut_9 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[9];
		drc_tun_cfg_1->outbld_curve_l_lut_8_11.bits.oc_l_lut_10 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[10];
		drc_tun_cfg_1->outbld_curve_l_lut_8_11.bits.oc_l_lut_11 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[11];

		drc_tun_cfg_1->outbld_curve_l_lut_12_15.bits.oc_l_lut_12 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[12];
		drc_tun_cfg_1->outbld_curve_l_lut_12_15.bits.oc_l_lut_13 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[13];
		drc_tun_cfg_1->outbld_curve_l_lut_12_15.bits.oc_l_lut_14 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[14];
		drc_tun_cfg_1->outbld_curve_l_lut_12_15.bits.oc_l_lut_15 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[15];

		drc_tun_cfg_1->outbld_curve_l_lut_16_19.bits.oc_l_lut_16 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[16];
		drc_tun_cfg_1->outbld_curve_l_lut_16_19.bits.oc_l_lut_17 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[17];
		drc_tun_cfg_1->outbld_curve_l_lut_16_19.bits.oc_l_lut_18 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[18];
		drc_tun_cfg_1->outbld_curve_l_lut_16_19.bits.oc_l_lut_19 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[19];

		drc_tun_cfg_1->outbld_curve_l_lut_20_23.bits.oc_l_lut_20 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[20];
		drc_tun_cfg_1->outbld_curve_l_lut_20_23.bits.oc_l_lut_21 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[21];
		drc_tun_cfg_1->outbld_curve_l_lut_20_23.bits.oc_l_lut_22 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[22];
		drc_tun_cfg_1->outbld_curve_l_lut_20_23.bits.oc_l_lut_23 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[23];

		drc_tun_cfg_1->outbld_curve_l_lut_24_27.bits.oc_l_lut_24 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[24];
		drc_tun_cfg_1->outbld_curve_l_lut_24_27.bits.oc_l_lut_25 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[25];
		drc_tun_cfg_1->outbld_curve_l_lut_24_27.bits.oc_l_lut_26 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[26];
		drc_tun_cfg_1->outbld_curve_l_lut_24_27.bits.oc_l_lut_27 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[27];

		drc_tun_cfg_1->outbld_curve_l_lut_28_31.bits.oc_l_lut_28 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[28];
		drc_tun_cfg_1->outbld_curve_l_lut_28_31.bits.oc_l_lut_29 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[29];
		drc_tun_cfg_1->outbld_curve_l_lut_28_31.bits.oc_l_lut_30 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[30];
		drc_tun_cfg_1->outbld_curve_l_lut_28_31.bits.oc_l_lut_31 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[31];

		drc_tun_cfg_1->outbld_curve_l_lut_32.bits.oc_l_lut_32 = runtime->drc_param_out.reg_drc_outbld_curve_l_lut[32];

		drc_tun_cfg_1->outbld_curve_r_lut_0_3.bits.oc_r_lut_0 = runtime->drc_param_out.reg_drc_outbld_curve_r_lut[0];
		drc_tun_cfg_1->outbld_curve_r_lut_0_3.bits.oc_r_lut_1 = runtime->drc_param_out.reg_drc_outbld_curve_r_lut[1];
		drc_tun_cfg_1->outbld_curve_r_lut_0_3.bits.oc_r_lut_2 = runtime->drc_param_out.reg_drc_outbld_curve_r_lut[2];
		drc_tun_cfg_1->outbld_curve_r_lut_0_3.bits.oc_r_lut_3 = runtime->drc_param_out.reg_drc_outbld_curve_r_lut[3];

		drc_tun_cfg_1->outbld_curve_r_lut_4_7.bits.oc_r_lut_4 = runtime->drc_param_out.reg_drc_outbld_curve_r_lut[4];
		drc_tun_cfg_1->outbld_curve_r_lut_4_7.bits.oc_r_lut_5 = runtime->drc_param_out.reg_drc_outbld_curve_r_lut[5];
		drc_tun_cfg_1->outbld_curve_r_lut_4_7.bits.oc_r_lut_6 = runtime->drc_param_out.reg_drc_outbld_curve_r_lut[6];
		drc_tun_cfg_1->outbld_curve_r_lut_4_7.bits.oc_r_lut_7 = runtime->drc_param_out.reg_drc_outbld_curve_r_lut[7];

		drc_tun_cfg_1->outbld_curve_r_lut_8.bits.oc_r_lut_8 = runtime->drc_param_out.reg_drc_outbld_curve_r_lut[8];

	}

	runtime->postprocess_updated = CVI_FALSE;

	return ret;
}
