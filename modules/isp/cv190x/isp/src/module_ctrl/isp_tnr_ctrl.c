/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_tnr_ctrl.c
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

#include "isp_tnr_ctrl.h"
#include "isp_mgr_buf.h"
#include "isp_interpolate.h"

static CVI_S32 isp_tnr_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_tnr_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_tnr_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_tnr_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_tnr_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl tnr_mod = {
	.init = isp_tnr_ctrl_init,
	.uninit = isp_tnr_ctrl_uninit,
	.suspend = isp_tnr_ctrl_suspend,
	.resume = isp_tnr_ctrl_resume,
	.ctrl = isp_tnr_ctrl_ctrl
};

static CVI_S32 isp_tnr_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_tnr_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_tnr_ctrl_postprocess(VI_PIPE ViPipe);

static CVI_S32 isp_tnr_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_tnr_ctrl_runtime *runtime = _get_tnr_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_tnr_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_tnr_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_tnr_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_tnr_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_tnr_ctrl_runtime *runtime = _get_tnr_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_tnr_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypass3dnr;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypass3dnr = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_tnr_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_tnr_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_tnr_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_tnr_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_tnr_ctrl_runtime *runtime = _get_tnr_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_TNR_ATTR_S *tnr_attr = NULL;
	const ISP_TNR_MD_ATTR_S *tnr_md_attr = NULL;
	const ISP_TNR_NR_ATTR_S *tnr_nr_attr = NULL;

	isp_tnr_ctrl_get_tnr_attr(ViPipe, &tnr_attr);
	isp_tnr_ctrl_get_tnr_md_attr(ViPipe, &tnr_md_attr);
	isp_tnr_ctrl_get_tnr_nr_attr(ViPipe, &tnr_nr_attr);

	if (tnr_attr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(tnr_attr->UpdateInterval, 1);

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0));

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	// No need to update parameters if disable. Because its meaningless
	if (!tnr_attr->Enable || runtime->is_module_bypass)
		return ret;

	if (tnr_attr->enOpType == OP_TYPE_MANUAL) {
		#define MANUAL(_attr, _param) \
			runtime->_attr._param = _attr->stManual._param

		MANUAL(tnr_md_attr, MotionFactorYLow);
		MANUAL(tnr_md_attr, MotionFactorYHigh);
		MANUAL(tnr_md_attr, MotionFactorCLow);
		MANUAL(tnr_md_attr, MotionFactorCHigh);
		MANUAL(tnr_md_attr, SadBlurStrengthY);
		for (CVI_U32 idx = 0; idx < TNR_LUMA_ZONE_NUM; idx++) {
			MANUAL(tnr_md_attr, NoiseModelYA[idx]);
			MANUAL(tnr_md_attr, NoiseModelYB[idx]);
			MANUAL(tnr_md_attr, NoiseModelYStd[idx]);
			MANUAL(tnr_md_attr, NoiseModelUMean[idx]);
			MANUAL(tnr_md_attr, NoiseModelUStd[idx]);
			MANUAL(tnr_md_attr, NoiseModelVMean[idx]);
			MANUAL(tnr_md_attr, NoiseModelVStd[idx]);
		}

		MANUAL(tnr_nr_attr, MotionDspThresholdLow);
		MANUAL(tnr_nr_attr, MotionDspThresholdHigh);
		MANUAL(tnr_nr_attr, YnrStrength3D);
		MANUAL(tnr_nr_attr, YnrStrength2D);
		MANUAL(tnr_nr_attr, CnrStrength3D);
		MANUAL(tnr_nr_attr, CnrStrength2D);
		MANUAL(tnr_nr_attr, TdWeight);
		for (CVI_U32 idx = 0; idx < TNR_LUMA_ZONE_NUM; idx++)
			MANUAL(tnr_nr_attr, NoiseModelYBase[idx]);
		MANUAL(tnr_nr_attr, CenterWtExcludeY2DEnable);
		MANUAL(tnr_nr_attr, CenterWtExcludeY3DEnable);
		MANUAL(tnr_nr_attr, YnrGrainNoiseSuppEnable);
		MANUAL(tnr_nr_attr, YnrResidualThreshold);
		MANUAL(tnr_nr_attr, CnrResidualThreshold);
		for (CVI_U32 idx = 0; idx < TNR_FLT_LUT_LEVEL_NUM; idx++) {
			MANUAL(tnr_nr_attr, YnrFilterThr2DLut[idx]);
			MANUAL(tnr_nr_attr, YnrFilterThr3DLut0[idx]);
			MANUAL(tnr_nr_attr, YnrFilterThr3DLut1[idx]);
			MANUAL(tnr_nr_attr, CnrFilterThr2DLut[idx]);
			MANUAL(tnr_nr_attr, CnrFilterThr3DLut[idx]);
		}
		MANUAL(tnr_nr_attr, HiEdge2DTh1);
		MANUAL(tnr_nr_attr, HiEdge2DTh2);
		MANUAL(tnr_nr_attr, HiEdge2DPenalty1);
		MANUAL(tnr_nr_attr, HiEdge2DPenalty2);

		#undef MANUAL
	} else {
		#define AUTO(_attr, _param, type) \
			runtime->_attr._param = INTERPOLATE_LINEAR(ViPipe, type, _attr->stAuto._param)
		#define AUTO_LUT_U8(_attr, _param, _len) \
			intrplt_line_u8(ViPipe, INTPLT_POST_ISO, &(_attr->stAuto._param[0][0]), \
					_len, runtime->_attr._param)
		#define AUTO_LUT_U16(_attr, _param, _len) \
			intrplt_line_u16(ViPipe, INTPLT_POST_ISO, &(_attr->stAuto._param[0][0]), \
					_len, runtime->_attr._param)

		AUTO(tnr_md_attr, MotionFactorYLow, INTPLT_POST_ISO);
		AUTO(tnr_md_attr, MotionFactorYHigh, INTPLT_POST_ISO);
		AUTO(tnr_md_attr, MotionFactorCLow, INTPLT_POST_ISO);
		AUTO(tnr_md_attr, MotionFactorCHigh, INTPLT_POST_ISO);
		AUTO(tnr_md_attr, SadBlurStrengthY, INTPLT_POST_ISO);
		AUTO_LUT_U8(tnr_md_attr, NoiseModelYA, TNR_LUMA_ZONE_NUM);
		AUTO_LUT_U16(tnr_md_attr, NoiseModelYB, TNR_LUMA_ZONE_NUM);
		AUTO_LUT_U16(tnr_md_attr, NoiseModelYStd, TNR_LUMA_ZONE_NUM);
		AUTO_LUT_U16(tnr_md_attr, NoiseModelUMean, TNR_LUMA_ZONE_NUM);
		AUTO_LUT_U16(tnr_md_attr, NoiseModelUStd, TNR_LUMA_ZONE_NUM);
		AUTO_LUT_U16(tnr_md_attr, NoiseModelVMean, TNR_LUMA_ZONE_NUM);
		AUTO_LUT_U16(tnr_md_attr, NoiseModelVStd, TNR_LUMA_ZONE_NUM);

		AUTO(tnr_nr_attr, MotionDspThresholdLow, INTPLT_POST_ISO);
		AUTO(tnr_nr_attr, MotionDspThresholdHigh, INTPLT_POST_ISO);
		AUTO(tnr_nr_attr, YnrStrength3D, INTPLT_POST_ISO);
		AUTO(tnr_nr_attr, YnrStrength2D, INTPLT_POST_ISO);
		AUTO(tnr_nr_attr, CnrStrength3D, INTPLT_POST_ISO);
		AUTO(tnr_nr_attr, CnrStrength2D, INTPLT_POST_ISO);
		AUTO(tnr_nr_attr, TdWeight, INTPLT_POST_ISO);
		AUTO_LUT_U16(tnr_nr_attr, NoiseModelYBase, TNR_LUMA_ZONE_NUM);
		AUTO(tnr_nr_attr, CenterWtExcludeY2DEnable, INTPLT_POST_ISO);
		AUTO(tnr_nr_attr, CenterWtExcludeY3DEnable, INTPLT_POST_ISO);
		AUTO(tnr_nr_attr, YnrGrainNoiseSuppEnable, INTPLT_POST_ISO);
		AUTO(tnr_nr_attr, YnrResidualThreshold, INTPLT_POST_ISO);
		AUTO(tnr_nr_attr, CnrResidualThreshold, INTPLT_POST_ISO);
		AUTO_LUT_U8(tnr_nr_attr, YnrFilterThr2DLut, TNR_FLT_LUT_LEVEL_NUM);
		AUTO_LUT_U8(tnr_nr_attr, YnrFilterThr3DLut0, TNR_FLT_LUT_LEVEL_NUM);
		AUTO_LUT_U8(tnr_nr_attr, YnrFilterThr3DLut1, TNR_FLT_LUT_LEVEL_NUM);
		AUTO_LUT_U8(tnr_nr_attr, CnrFilterThr2DLut, TNR_FLT_LUT_LEVEL_NUM);
		AUTO_LUT_U8(tnr_nr_attr, CnrFilterThr3DLut, TNR_FLT_LUT_LEVEL_NUM);
		AUTO(tnr_nr_attr, HiEdge2DTh1, INTPLT_POST_ISO);
		AUTO(tnr_nr_attr, HiEdge2DTh2, INTPLT_POST_ISO);
		AUTO(tnr_nr_attr, HiEdge2DPenalty1, INTPLT_POST_ISO);
		AUTO(tnr_nr_attr, HiEdge2DPenalty2, INTPLT_POST_ISO);

		#undef AUTO_LUT_U16
		#undef AUTO_LUT_U8
		#undef AUTO
	}

	runtime->process_updated = CVI_TRUE;

	return ret;
}

static CVI_S32 isp_tnr_ctrl_postprocess(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;

	struct isp_tnr_ctrl_runtime *runtime = _get_tnr_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_TNR_ATTR_S *tnr_attr = NULL;
	const ISP_TNR_MD_ATTR_S *tnr_md_attr = NULL;
	const ISP_TNR_NR_ATTR_S *tnr_nr_attr = NULL;

	isp_tnr_ctrl_get_tnr_attr(ViPipe, &tnr_attr);
	isp_tnr_ctrl_get_tnr_md_attr(ViPipe, &tnr_md_attr);
	isp_tnr_ctrl_get_tnr_nr_attr(ViPipe, &tnr_nr_attr);

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_tnr_config *tnr_cfg =
		(struct sop_vip_isp_tnr_config *)&(post_addr->tun_cfg[tun_idx].tnr_cfg);

	if (is_postprocess_update == CVI_TRUE) {
		struct sop_vip_isp_tnr_tun_cfg *tnr_tun_cfg = &(tnr_cfg->burst_cfg);

		tnr_cfg->update = 1;

		/* config scalars: enable flags and thresholds */
		tnr_cfg->tnr_enable = tnr_attr->Enable && !runtime->is_module_bypass;
		tnr_cfg->tnr_ynr_enable = tnr_attr->YNREnable;
		tnr_cfg->tnr_cnr_enable = tnr_attr->CNREnable;
		tnr_cfg->tnr_debug_mode = tnr_md_attr->DebugMoodeSel;
		tnr_cfg->tnr_motion_downsample_threshold_y_low = runtime->tnr_nr_attr.MotionDspThresholdLow;
		tnr_cfg->tnr_motion_downsample_threshold_y_high = runtime->tnr_nr_attr.MotionDspThresholdHigh;
		tnr_cfg->tnr_diff_blur_strength_y = runtime->tnr_md_attr.SadBlurStrengthY;
		tnr_cfg->tnr_ynr_2d_center_weight_zero_enable = runtime->tnr_nr_attr.CenterWtExcludeY2DEnable;
		tnr_cfg->tnr_ynr_3d_center_weight_zero_enable = runtime->tnr_nr_attr.CenterWtExcludeY3DEnable;
		tnr_cfg->tnr_ynr_small_vibration_suppression_enable = runtime->tnr_nr_attr.YnrGrainNoiseSuppEnable;
		tnr_cfg->tnr_ynr_residual_threshold = runtime->tnr_nr_attr.YnrResidualThreshold;
		tnr_cfg->tnr_cnr_residual_threshold = runtime->tnr_nr_attr.CnrResidualThreshold;

		/* matf_2: strength */
		tnr_tun_cfg->matf_2.bits.tnr_ynr_strength_2d = runtime->tnr_nr_attr.YnrStrength2D;
		tnr_tun_cfg->matf_2.bits.tnr_ynr_strength_3d = runtime->tnr_nr_attr.YnrStrength3D;
		tnr_tun_cfg->matf_2.bits.tnr_cnr_strength_2d = runtime->tnr_nr_attr.CnrStrength2D;
		tnr_tun_cfg->matf_2.bits.tnr_cnr_strength_3d = runtime->tnr_nr_attr.CnrStrength3D;

		/* matf_3: motion thresholds (mono_value written by isp_mono_ctrl_postprocess) */
		tnr_tun_cfg->matf_3.bits.tnr_motion_threshold_y_low = runtime->tnr_md_attr.MotionFactorYLow;
		tnr_tun_cfg->matf_3.bits.tnr_motion_threshold_y_high = runtime->tnr_md_attr.MotionFactorYHigh;
		tnr_tun_cfg->matf_3.bits.tnr_motion_threshold_c_low = runtime->tnr_md_attr.MotionFactorCLow;
		tnr_tun_cfg->matf_3.bits.tnr_motion_threshold_c_high = runtime->tnr_md_attr.MotionFactorCHigh;

		/* matf_4~8: filter threshold LUTs */
		tnr_tun_cfg->matf_4.bits.tnr_ynr_thr_2d_lut_0 = runtime->tnr_nr_attr.YnrFilterThr2DLut[0];
		tnr_tun_cfg->matf_4.bits.tnr_ynr_thr_2d_lut_1 = runtime->tnr_nr_attr.YnrFilterThr2DLut[1];
		tnr_tun_cfg->matf_4.bits.tnr_ynr_thr_2d_lut_2 = runtime->tnr_nr_attr.YnrFilterThr2DLut[2];
		tnr_tun_cfg->matf_4.bits.tnr_ynr_thr_2d_lut_3 = runtime->tnr_nr_attr.YnrFilterThr2DLut[3];

		tnr_tun_cfg->matf_5.bits.tnr_ynr_thr_3d_lut0_0 = runtime->tnr_nr_attr.YnrFilterThr3DLut0[0];
		tnr_tun_cfg->matf_5.bits.tnr_ynr_thr_3d_lut0_1 = runtime->tnr_nr_attr.YnrFilterThr3DLut0[1];
		tnr_tun_cfg->matf_5.bits.tnr_ynr_thr_3d_lut0_2 = runtime->tnr_nr_attr.YnrFilterThr3DLut0[2];
		tnr_tun_cfg->matf_5.bits.tnr_ynr_thr_3d_lut0_3 = runtime->tnr_nr_attr.YnrFilterThr3DLut0[3];

		tnr_tun_cfg->matf_6.bits.tnr_ynr_thr_3d_lut1_0 = runtime->tnr_nr_attr.YnrFilterThr3DLut1[0];
		tnr_tun_cfg->matf_6.bits.tnr_ynr_thr_3d_lut1_1 = runtime->tnr_nr_attr.YnrFilterThr3DLut1[1];
		tnr_tun_cfg->matf_6.bits.tnr_ynr_thr_3d_lut1_2 = runtime->tnr_nr_attr.YnrFilterThr3DLut1[2];
		tnr_tun_cfg->matf_6.bits.tnr_ynr_thr_3d_lut1_3 = runtime->tnr_nr_attr.YnrFilterThr3DLut1[3];

		tnr_tun_cfg->matf_7.bits.tnr_cnr_thr_2d_lut_0 = runtime->tnr_nr_attr.CnrFilterThr2DLut[0];
		tnr_tun_cfg->matf_7.bits.tnr_cnr_thr_2d_lut_1 = runtime->tnr_nr_attr.CnrFilterThr2DLut[1];
		tnr_tun_cfg->matf_7.bits.tnr_cnr_thr_2d_lut_2 = runtime->tnr_nr_attr.CnrFilterThr2DLut[2];
		tnr_tun_cfg->matf_7.bits.tnr_cnr_thr_2d_lut_3 = runtime->tnr_nr_attr.CnrFilterThr2DLut[3];

		tnr_tun_cfg->matf_8.bits.tnr_cnr_thr_3d_lut_0 = runtime->tnr_nr_attr.CnrFilterThr3DLut[0];
		tnr_tun_cfg->matf_8.bits.tnr_cnr_thr_3d_lut_1 = runtime->tnr_nr_attr.CnrFilterThr3DLut[1];
		tnr_tun_cfg->matf_8.bits.tnr_cnr_thr_3d_lut_2 = runtime->tnr_nr_attr.CnrFilterThr3DLut[2];
		tnr_tun_cfg->matf_8.bits.tnr_cnr_thr_3d_lut_3 = runtime->tnr_nr_attr.CnrFilterThr3DLut[3];

		/* matf_9~12: noise_model_y_base[0..7] */
		tnr_tun_cfg->matf_9.bits.tnr_noise_model_y_base_0 = runtime->tnr_nr_attr.NoiseModelYBase[0];
		tnr_tun_cfg->matf_9.bits.tnr_noise_model_y_base_1 = runtime->tnr_nr_attr.NoiseModelYBase[1];
		tnr_tun_cfg->matf_10.bits.tnr_noise_model_y_base_2 = runtime->tnr_nr_attr.NoiseModelYBase[2];
		tnr_tun_cfg->matf_10.bits.tnr_noise_model_y_base_3 = runtime->tnr_nr_attr.NoiseModelYBase[3];
		tnr_tun_cfg->matf_11.bits.tnr_noise_model_y_base_4 = runtime->tnr_nr_attr.NoiseModelYBase[4];
		tnr_tun_cfg->matf_11.bits.tnr_noise_model_y_base_5 = runtime->tnr_nr_attr.NoiseModelYBase[5];
		tnr_tun_cfg->matf_12.bits.tnr_noise_model_y_base_6 = runtime->tnr_nr_attr.NoiseModelYBase[6];
		tnr_tun_cfg->matf_12.bits.tnr_noise_model_y_base_7 = runtime->tnr_nr_attr.NoiseModelYBase[7];

		/* matf_13~20: noise_model_y_a[0..7] */
		tnr_tun_cfg->matf_13.bits.tnr_noise_model_y_a_0 = runtime->tnr_md_attr.NoiseModelYA[0];
		tnr_tun_cfg->matf_13.bits.tnr_noise_model_y_a_1 = runtime->tnr_md_attr.NoiseModelYA[1];
		tnr_tun_cfg->matf_14.bits.tnr_noise_model_y_a_2 = runtime->tnr_md_attr.NoiseModelYA[2];
		tnr_tun_cfg->matf_14.bits.tnr_noise_model_y_a_3 = runtime->tnr_md_attr.NoiseModelYA[3];
		tnr_tun_cfg->matf_15.bits.tnr_noise_model_y_a_4 = runtime->tnr_md_attr.NoiseModelYA[4];
		tnr_tun_cfg->matf_15.bits.tnr_noise_model_y_a_5 = runtime->tnr_md_attr.NoiseModelYA[5];
		tnr_tun_cfg->matf_16.bits.tnr_noise_model_y_a_6 = runtime->tnr_md_attr.NoiseModelYA[6];
		tnr_tun_cfg->matf_16.bits.tnr_noise_model_y_a_7 = runtime->tnr_md_attr.NoiseModelYA[7];

		/* matf_17~24: noise_model_y_b[0..7] */
		tnr_tun_cfg->matf_17.bits.tnr_noise_model_y_b_0 = runtime->tnr_md_attr.NoiseModelYB[0];
		tnr_tun_cfg->matf_17.bits.tnr_noise_model_y_b_1 = runtime->tnr_md_attr.NoiseModelYB[1];
		tnr_tun_cfg->matf_18.bits.tnr_noise_model_y_b_2 = runtime->tnr_md_attr.NoiseModelYB[2];
		tnr_tun_cfg->matf_18.bits.tnr_noise_model_y_b_3 = runtime->tnr_md_attr.NoiseModelYB[3];
		tnr_tun_cfg->matf_19.bits.tnr_noise_model_y_b_4 = runtime->tnr_md_attr.NoiseModelYB[4];
		tnr_tun_cfg->matf_19.bits.tnr_noise_model_y_b_5 = runtime->tnr_md_attr.NoiseModelYB[5];
		tnr_tun_cfg->matf_20.bits.tnr_noise_model_y_b_6 = runtime->tnr_md_attr.NoiseModelYB[6];
		tnr_tun_cfg->matf_20.bits.tnr_noise_model_y_b_7 = runtime->tnr_md_attr.NoiseModelYB[7];

		/* matf_21~28: noise_model_y_std[0..7] */
		tnr_tun_cfg->matf_21.bits.tnr_noise_model_y_std_0 = runtime->tnr_md_attr.NoiseModelYStd[0];
		tnr_tun_cfg->matf_21.bits.tnr_noise_model_y_std_1 = runtime->tnr_md_attr.NoiseModelYStd[1];
		tnr_tun_cfg->matf_22.bits.tnr_noise_model_y_std_2 = runtime->tnr_md_attr.NoiseModelYStd[2];
		tnr_tun_cfg->matf_22.bits.tnr_noise_model_y_std_3 = runtime->tnr_md_attr.NoiseModelYStd[3];
		tnr_tun_cfg->matf_23.bits.tnr_noise_model_y_std_4 = runtime->tnr_md_attr.NoiseModelYStd[4];
		tnr_tun_cfg->matf_23.bits.tnr_noise_model_y_std_5 = runtime->tnr_md_attr.NoiseModelYStd[5];
		tnr_tun_cfg->matf_24.bits.tnr_noise_model_y_std_6 = runtime->tnr_md_attr.NoiseModelYStd[6];
		tnr_tun_cfg->matf_24.bits.tnr_noise_model_y_std_7 = runtime->tnr_md_attr.NoiseModelYStd[7];

		/* matf_25~28: noise_model_u_mean[0..7] */
		tnr_tun_cfg->matf_25.bits.tnr_noise_model_u_mean_0 = runtime->tnr_md_attr.NoiseModelUMean[0];
		tnr_tun_cfg->matf_25.bits.tnr_noise_model_u_mean_1 = runtime->tnr_md_attr.NoiseModelUMean[1];
		tnr_tun_cfg->matf_26.bits.tnr_noise_model_u_mean_2 = runtime->tnr_md_attr.NoiseModelUMean[2];
		tnr_tun_cfg->matf_26.bits.tnr_noise_model_u_mean_3 = runtime->tnr_md_attr.NoiseModelUMean[3];
		tnr_tun_cfg->matf_27.bits.tnr_noise_model_u_mean_4 = runtime->tnr_md_attr.NoiseModelUMean[4];
		tnr_tun_cfg->matf_27.bits.tnr_noise_model_u_mean_5 = runtime->tnr_md_attr.NoiseModelUMean[5];
		tnr_tun_cfg->matf_28.bits.tnr_noise_model_u_mean_6 = runtime->tnr_md_attr.NoiseModelUMean[6];
		tnr_tun_cfg->matf_28.bits.tnr_noise_model_u_mean_7 = runtime->tnr_md_attr.NoiseModelUMean[7];

		/* matf_29~32: noise_model_u_std[0..7] */
		tnr_tun_cfg->matf_29.bits.tnr_noise_model_u_std_0 = runtime->tnr_md_attr.NoiseModelUStd[0];
		tnr_tun_cfg->matf_29.bits.tnr_noise_model_u_std_1 = runtime->tnr_md_attr.NoiseModelUStd[1];
		tnr_tun_cfg->matf_30.bits.tnr_noise_model_u_std_2 = runtime->tnr_md_attr.NoiseModelUStd[2];
		tnr_tun_cfg->matf_30.bits.tnr_noise_model_u_std_3 = runtime->tnr_md_attr.NoiseModelUStd[3];
		tnr_tun_cfg->matf_31.bits.tnr_noise_model_u_std_4 = runtime->tnr_md_attr.NoiseModelUStd[4];
		tnr_tun_cfg->matf_31.bits.tnr_noise_model_u_std_5 = runtime->tnr_md_attr.NoiseModelUStd[5];
		tnr_tun_cfg->matf_32.bits.tnr_noise_model_u_std_6 = runtime->tnr_md_attr.NoiseModelUStd[6];
		tnr_tun_cfg->matf_32.bits.tnr_noise_model_u_std_7 = runtime->tnr_md_attr.NoiseModelUStd[7];

		/* matf_33~36: noise_model_v_mean[0..7] */
		tnr_tun_cfg->matf_33.bits.tnr_noise_model_v_mean_0 = runtime->tnr_md_attr.NoiseModelVMean[0];
		tnr_tun_cfg->matf_33.bits.tnr_noise_model_v_mean_1 = runtime->tnr_md_attr.NoiseModelVMean[1];
		tnr_tun_cfg->matf_34.bits.tnr_noise_model_v_mean_2 = runtime->tnr_md_attr.NoiseModelVMean[2];
		tnr_tun_cfg->matf_34.bits.tnr_noise_model_v_mean_3 = runtime->tnr_md_attr.NoiseModelVMean[3];
		tnr_tun_cfg->matf_35.bits.tnr_noise_model_v_mean_4 = runtime->tnr_md_attr.NoiseModelVMean[4];
		tnr_tun_cfg->matf_35.bits.tnr_noise_model_v_mean_5 = runtime->tnr_md_attr.NoiseModelVMean[5];
		tnr_tun_cfg->matf_36.bits.tnr_noise_model_v_mean_6 = runtime->tnr_md_attr.NoiseModelVMean[6];
		tnr_tun_cfg->matf_36.bits.tnr_noise_model_v_mean_7 = runtime->tnr_md_attr.NoiseModelVMean[7];

		/* matf_37~40: noise_model_v_std[0..7] */
		tnr_tun_cfg->matf_37.bits.tnr_noise_model_v_std_0 = runtime->tnr_md_attr.NoiseModelVStd[0];
		tnr_tun_cfg->matf_37.bits.tnr_noise_model_v_std_1 = runtime->tnr_md_attr.NoiseModelVStd[1];
		tnr_tun_cfg->matf_38.bits.tnr_noise_model_v_std_2 = runtime->tnr_md_attr.NoiseModelVStd[2];
		tnr_tun_cfg->matf_38.bits.tnr_noise_model_v_std_3 = runtime->tnr_md_attr.NoiseModelVStd[3];
		tnr_tun_cfg->matf_39.bits.tnr_noise_model_v_std_4 = runtime->tnr_md_attr.NoiseModelVStd[4];
		tnr_tun_cfg->matf_39.bits.tnr_noise_model_v_std_5 = runtime->tnr_md_attr.NoiseModelVStd[5];
		tnr_tun_cfg->matf_40.bits.tnr_noise_model_v_std_6 = runtime->tnr_md_attr.NoiseModelVStd[6];
		tnr_tun_cfg->matf_40.bits.tnr_noise_model_v_std_7 = runtime->tnr_md_attr.NoiseModelVStd[7];

		tnr_tun_cfg->matf_40.bits.tnr_td_weight = runtime->tnr_nr_attr.TdWeight;

		/* matf_44: edge thresholds */
		tnr_tun_cfg->matf_44.bits.tnr_ynr_hedge_2d_th1 = runtime->tnr_nr_attr.HiEdge2DTh1;
		tnr_tun_cfg->matf_44.bits.tnr_ynr_hedge_2d_th2 = runtime->tnr_nr_attr.HiEdge2DTh2;
		tnr_tun_cfg->matf_44.bits.tnr_ynr_hedge_2d_penalty1 = runtime->tnr_nr_attr.HiEdge2DPenalty1;
		tnr_tun_cfg->matf_44.bits.tnr_ynr_hedge_2d_penalty2 = runtime->tnr_nr_attr.HiEdge2DPenalty2;
	} else {
		tnr_cfg->update = 0;
	}

	runtime->postprocess_updated = CVI_FALSE;

	return ret;
}
