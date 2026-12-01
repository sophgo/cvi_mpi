/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_gamma_ctrl.c
 * Description:
 *
 */

#include "cvi_comm_isp.h"
#include "isp_main_local.h"
#include "isp_debug.h"
#include "isp_defines.h"

#include "isp_tun_buf_ctrl.h"
#include "isp_interpolate.h"

#include "isp_rgbgamma_ctrl.h"
#include "isp_algo_rgbgamma.h"
#include "isp_mgr_buf.h"

#define GAMMA_CUSTOMIZE_BASE		(10000)

// RGBGAMMA
static CVI_S32 isp_gamma_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_gamma_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_gamma_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_gamma_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_gamma_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl gamma_mod = {
	.init = isp_gamma_ctrl_init,
	.uninit = isp_gamma_ctrl_uninit,
	.suspend = isp_gamma_ctrl_suspend,
	.resume = isp_gamma_ctrl_resume,
	.ctrl = isp_gamma_ctrl_ctrl
};

static CVI_S32 isp_gamma_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_gamma_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
// static CVI_S32 isp_gamma_ctrl_process(VI_PIPE ViPipe);
static CVI_S32 isp_gamma_ctrl_postprocess(VI_PIPE ViPipe);

static CVI_S32 isp_gamma_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_rgbgamma_ctrl_runtime *runtime = _get_rgbgamma_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_gamma_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_gamma_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_gamma_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_gamma_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_rgbgamma_ctrl_runtime *runtime = _get_rgbgamma_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_gamma_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassGamma;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassGamma = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  Static functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_gamma_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_gamma_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	//ret = isp_gamma_ctrl_process(ViPipe);
	//if (ret != CVI_SUCCESS)
	//	return ret;

	ret = isp_gamma_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_gamma_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_rgbgamma_ctrl_runtime *runtime = _get_rgbgamma_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_GAMMA_ATTR_S *gamma_attr = NULL;

	isp_rgbgamma_ctrl_get_gamma_attr(ViPipe, &gamma_attr);

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(gamma_attr->UpdateInterval, 1);

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0));

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	if (!gamma_attr->Enable || runtime->is_module_bypass) {
		isp_rgbgamma_ctrl_get_gamma_curve_by_type(ViPipe, ISP_GAMMA_CURVE_BYPASS, runtime->au16RealGamma);
	} else {
		isp_rgbgamma_ctrl_get_gamma_curve_by_type(ViPipe, gamma_attr->enCurveType, runtime->au16RealGamma);
	}

	runtime->process_updated = CVI_TRUE;

	return ret;
}

//static CVI_S32 isp_gamma_ctrl_process(VI_PIPE ViPipe)
//{
//	CVI_S32 ret = CVI_SUCCESS;
//	struct isp_rgbgamma_ctrl_runtime *runtime = _get_rgbgamma_ctrl_runtime(ViPipe);
//
//	if (runtime == CVI_NULL) {
//		return CVI_FAILURE;
//	}
//
//	if (runtime->process_updated == CVI_FALSE)
//		return ret;
//
//	ret = isp_algo_gamma_main(
//		(struct gamma_param_in *)&runtime->gamma_param_in,
//		(struct gamma_param_out *)&runtime->gamma_param_out
//	);
//
//	runtime->process_updated = CVI_FALSE;
//
//	return ret;
//}

static CVI_S32 isp_gamma_ctrl_postprocess(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_rgbgamma_ctrl_runtime *runtime = _get_rgbgamma_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_gamma_config *gamma_cfg =
		(struct sop_vip_isp_gamma_config *)&(post_addr->tun_cfg[tun_idx].gamma_cfg);

	const ISP_GAMMA_ATTR_S *gamma_attr = NULL;

	isp_rgbgamma_ctrl_get_gamma_attr(ViPipe, &gamma_attr);

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	if (is_postprocess_update == CVI_FALSE) {
		gamma_cfg->update = 0;
	} else {
		gamma_cfg->enable = gamma_attr->Enable && !runtime->is_module_bypass;
		gamma_cfg->update = 1;
		gamma_cfg->max = 1024;

#if 0 /* [Linear mapping] 82 LUT points, breakpoint at lut[64]/lut[65] (output value 512):
		 *   Index 0..64  -> output 0..512    (segment 1, 65 points, step 512/64 = 8)
		 *   Index 65..81 -> output 512..1023 (segment 2, 17 points, step 511/16 ≈ 32)
		 */
		for (int i = 0; i <= 64; i++) {
			/* Segment 1: output = 512 * i / 64 (round to nearest) */
			gamma_cfg->lut[i] = (CVI_U16)((512 * i + 32) / 64);
		}
		for (int i = 65; i < GAMMA_HW_LUT_NUM; i++) {
			/* Segment 2: output = 512 + (1023 - 512) * (i - 65) / 16 (round to nearest) */
			int j = i - 65;
			gamma_cfg->lut[i] = (CVI_U16)(512 + ((1023 - 512) * j + 8) / 16);
		}
		/* lut[64] == lut[65] == 512 (boundary overlap) */
		gamma_cfg->lut[65] = gamma_cfg->lut[64];
#endif

		if (gamma_attr->enCurveType != ISP_GAMMA_CURVE_USER_DEFINE) {
			ISP_GAMMA_CURVE_TYPE_E curveType = gamma_attr->enCurveType;

			/* [Built-in curves] gamma_table_set holds final 10-bit hardware LUT
			 * values already, copy them directly and skip the 256 -> 82 downsampling.
			 * enCurveType is already rejected by the set-side validation, so a failure
			 * here only means a corrupted tuning bin: fall back to the default curve
			 * and keep the log at DEBUG on purpose (no WARNING flood per frame, no
			 * static rate limiter).
			 */
			if (isp_rgbgamma_ctrl_get_hw_lut_by_type(curveType, gamma_cfg->lut) !=
			    CVI_SUCCESS) {
				ISP_LOG_DEBUG("gamma: no built-in LUT for type %d\n", curveType);
				isp_rgbgamma_ctrl_get_hw_lut_by_type(ISP_GAMMA_CURVE_DEFAULT,
								     gamma_cfg->lut);
			}
		} else {
			/* [Sampling] Downsample au16RealGamma (256-point 12-bit gamma curve) to
			 * the 82-point 10-bit HW LUT.
			 * Breakpoint: lut[64] and lut[65] overlap at output value 512
			 * (corresponding to au16RealGamma[128] >> 2).
			 * Measured hardware geometry: lut[0..64] covers input 0..2048 and
			 * lut[65..80] covers input 2176..4096; node 81 (input 4224) is
			 * unreachable.
			 * The user table still keeps the legacy 2048-start mapping on purpose;
			 * only the built-in path uses the measured geometry (GAM-02 is not
			 * addressed here).
			 * Segment 2 uses linear interpolation because src_idx = 128 + j * 127 / 16
			 * is non-integer.
			 */
			/* Segment 1: lut[0..64], sample au16RealGamma[0..128] with step 2 */
			for (int i = 0; i <= 64; i++) {
				gamma_cfg->lut[i] = runtime->au16RealGamma[i * 2] >> 2;
			}
			/* Segment 2: lut[65..81], sample au16RealGamma[128..255] with linear
			 * interpolation
			 */
			CVI_U16 base_val = gamma_cfg->lut[64];	/* Boundary value (512) */
			CVI_U16 anchor = runtime->au16RealGamma[128];	/* Start of segment 2 */

			for (int i = 65; i < GAMMA_HW_LUT_NUM; i++) {
				int j = i - 65;	/* j from 0 to 16 */
				/* src_pos = 128 + j * 127 / 16 is non-integer, use fixed-point */
				int src_pos_scaled = 128 * 16 + j * 127;
				int src_lo = src_pos_scaled / 16;
				int frac = src_pos_scaled % 16;	/* 0-15 fractional part */
				/* value = (g[src_lo] * (16 - frac) + g[src_lo + 1] * frac) / 16 */
				CVI_U16 val_lo = runtime->au16RealGamma[src_lo];
				CVI_U16 val_hi = runtime->au16RealGamma[src_lo + 1];
				/* Round to nearest */
				CVI_U16 interp_val = (val_lo * (16 - frac) +
						      val_hi * frac + 8) / 16;

				gamma_cfg->lut[i] = base_val + ((interp_val - anchor) >> 2);
			}
			/* Ensure lut[64] == lut[65] (boundary overlap) */
			gamma_cfg->lut[65] = gamma_cfg->lut[64];
			/* Node 81 is unreachable by construction, force it to max anyway */
			gamma_cfg->lut[81] = MAX_GAMMA_LUT_VALUE;
		}
	}

	runtime->postprocess_updated = CVI_FALSE;
	return ret;
}
