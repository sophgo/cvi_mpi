/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_ccm_ctrl.c
 * Description:
 *
 */

#include "cvi_comm_isp.h"
#include "isp_main_local.h"
#include "isp_debug.h"
#include "isp_defines.h"

#include "isp_tun_buf_ctrl.h"
#include "isp_interpolate.h"

#include "isp_ccm_ctrl.h"
#include "isp_mgr_buf.h"

#define AWB_SATURATION_BASE		(0x80)
#define CCM_COEF_MIN			(-8192)	/* 14-bit signed Q10 coefficient domain */
#define CCM_COEF_MAX			(8191)

static CVI_S32 isp_ccm_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_ccm_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_ccm_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_ccm_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_ccm_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl ccm_mod = {
	.init = isp_ccm_ctrl_init,
	.uninit = isp_ccm_ctrl_uninit,
	.suspend = isp_ccm_ctrl_suspend,
	.resume = isp_ccm_ctrl_resume,
	.ctrl = isp_ccm_ctrl_ctrl
};

static CVI_S32 isp_ccm_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_ccm_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_ccm_ctrl_process(VI_PIPE ViPipe);
static CVI_S32 isp_ccm_ctrl_postprocess(VI_PIPE ViPipe);

static CVI_S32 isp_ccm_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	struct isp_ccm_ctrl_runtime *runtime = _get_ccm_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	runtime->ccm_param_out.CCM = ISP_PTR_CAST_PTR(&(runtime->ccm_attr.stManual.CCM[0]));

	return ret;
}

static CVI_S32 isp_ccm_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_ccm_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_ccm_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_ccm_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ccm_ctrl_runtime *runtime = _get_ccm_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_ccm_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassCcm;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassCcm = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_ccm_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_ccm_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_ccm_ctrl_process(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_ccm_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_ccm_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ccm_ctrl_runtime *runtime = _get_ccm_ctrl_runtime(ViPipe);
	ISP_CTX_S *pstIspCtx = NULL;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_CCM_ATTR_S *ccm_attr = NULL;
	const ISP_CCM_SATURATION_ATTR_S *ccm_saturation_attr = NULL;
	const ISP_SATURATION_ATTR_S *saturation_attr = NULL;

	isp_ccm_ctrl_get_ccm_attr(ViPipe, &ccm_attr);
	isp_ccm_ctrl_get_ccm_saturation_attr(ViPipe, &ccm_saturation_attr);
	isp_ccm_ctrl_get_saturation_attr(ViPipe, &saturation_attr);
	if (saturation_attr == CVI_NULL)
		return CVI_FAILURE;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(ccm_attr->UpdateInterval, 1);

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0));

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	// No need to update parameters if disable. Because its meaningless
	if (!ccm_attr->Enable || runtime->is_module_bypass)
		return ret;

	memcpy(&(runtime->ccm_attr), ccm_attr, sizeof(ISP_CCM_ATTR_S));


	ISP_SATURATION_ATTR_S *pSaturation;
	CVI_U8 u8AWBAdjSaturation;
	CVI_U8 u8UserSaturationLvl;
	CVI_U8 u8UserSaturation[ISP_AUTO_ISO_STRENGTH_NUM];
	CVI_U32 u32Saturation;

	u8AWBAdjSaturation = pstIspCtx->stAwbResult.u8Saturation[ISP_CHANNEL_LE];

	// TODO HGJ
	if (u8AWBAdjSaturation == 0) {
		u8AWBAdjSaturation = 0x80;
	}

	/* Resolve the user saturation (CVI_ISP_SetSaturationAttr): 0x80 (128) is
	 * neutral, > 128 boosts saturation and < 128 reduces it.
	 * u8UserSaturationLvl is the user level used by the manual CCM path; in auto
	 * mode it is the ISO-interpolated level and u8UserSaturation[] holds the
	 * per-ISO levels.
	 */
	/* any value other than OP_TYPE_MANUAL is treated as AUTO */
	if (saturation_attr->enOpType == OP_TYPE_MANUAL) {
		u8UserSaturationLvl = saturation_attr->stManual.Saturation;
		for (CVI_U32 idx = 0 ; idx < ISP_AUTO_ISO_STRENGTH_NUM ; idx++)
			u8UserSaturation[idx] = u8UserSaturationLvl;
	} else {
		u8UserSaturationLvl =
			INTERPOLATE_LINEAR(ViPipe, INTPLT_POST_ISO, saturation_attr->stAuto.Saturation);
		for (CVI_U32 idx = 0 ; idx < ISP_AUTO_ISO_STRENGTH_NUM ; idx++)
			u8UserSaturation[idx] = saturation_attr->stAuto.Saturation[idx];
	}

	pSaturation = &(runtime->saturation_attr);

	/* Merge the CCM table saturation with the AWB and the user saturation:
	 *   final = ccm_table * awb / 128 * user / 128
	 *         = ccm_table * awb * user / (128 * 128)
	 * 0x80 (128) is neutral for both the AWB and the user saturation, so with
	 * the default user level the result equals the original ccm * awb / 128.
	 * A single division is used so the two scaling stages do not stack
	 * truncation errors; the CVI_U32 product (max 255^3) cannot overflow.
	 */
	u32Saturation = (CVI_U32)ccm_saturation_attr->stManual.SaturationLE *
		(CVI_U32)u8AWBAdjSaturation * (CVI_U32)u8UserSaturationLvl;
	u32Saturation /= (AWB_SATURATION_BASE * AWB_SATURATION_BASE);
	pSaturation->stManual.Saturation = (u32Saturation > 0xFF) ? 0xFF : (CVI_U8)u32Saturation;

	for (CVI_U32 idx = 0 ; idx < ISP_AUTO_ISO_STRENGTH_NUM ; idx++) {
		u32Saturation = (CVI_U32)ccm_saturation_attr->stAuto.SaturationLE[idx] *
			(CVI_U32)u8AWBAdjSaturation * (CVI_U32)u8UserSaturation[idx];
		u32Saturation /= (AWB_SATURATION_BASE * AWB_SATURATION_BASE);
		pSaturation->stAuto.Saturation[idx] = (u32Saturation > 0xFF) ? 0xFF : (CVI_U8)u32Saturation;
	}

	// ParamIn
	runtime->ccm_param_in.ccm_attr = ISP_PTR_CAST_PTR(&(runtime->ccm_attr));
	runtime->ccm_param_in.saturation_attr = ISP_PTR_CAST_PTR(&(runtime->saturation_attr));
	runtime->ccm_param_in.iso = algoResult->u32PostIso;
	runtime->ccm_param_in.color_temp = algoResult->u32ColorTemp;
	// ParamOut
	runtime->process_updated = CVI_TRUE;

	return ret;
}

static CVI_S32 isp_ccm_ctrl_process(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ccm_ctrl_runtime *runtime = _get_ccm_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (runtime->process_updated == CVI_FALSE)
		return ret;

	ret = isp_algo_ccm_main(&runtime->ccm_param_in, &runtime->ccm_param_out);

	runtime->process_updated = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_ccm_ctrl_postprocess(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ccm_ctrl_runtime *runtime = _get_ccm_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_CCM_ATTR_S *ccm_attr = NULL;

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_ccm_config *ccm_cfg =
		(struct sop_vip_isp_ccm_config *)&(post_addr->tun_cfg[tun_idx].ccm_cfg);

	isp_ccm_ctrl_get_ccm_attr(ViPipe, &ccm_attr);

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	if (is_postprocess_update == CVI_FALSE) {
		ccm_cfg->update = 0;
	} else {
		ccm_cfg->update = 1;
		ccm_cfg->enable = ccm_attr->Enable && !runtime->is_module_bypass;
		/* The hardware coefficients are 14-bit signed Q10; a value outside
		 * [-8192, 8191] is truncated and flips sign instead of saturating
		 * (e.g. 12288 -> -4096). Clamp at the single write path so every
		 * producer (manual, auto, bin) stays inside the domain.
		 */
		for (CVI_U32 i = 0; i < 9; i++) {
			CVI_S16 coef = runtime->ccm_attr.stManual.CCM[i];

			coef = MIN(MAX(coef, CCM_COEF_MIN), CCM_COEF_MAX);
			ccm_cfg->coef[i / 3][i % 3] = (CVI_U16)coef;
		}
		ccm_cfg->over_str = ccm_attr->CCMOverStr;
		ccm_cfg->over_thr = ccm_attr->CCMOverThr;
	}

	runtime->postprocess_updated = CVI_FALSE;

	return ret;
}
