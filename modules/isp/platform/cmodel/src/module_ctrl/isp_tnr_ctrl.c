#include "isp_module_ctrl_ini.h"

CVI_S32 isp_tnr_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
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

	isp_ini_fill_section("tnr");

	// not in cmodel, but in rtl
	//isp_ini_fill_value("tnr:reg_force_mono_enable", 0);

	/* reg_matf_1 */
	isp_ini_fill_value("tnr:reg_tnr_enable", tnr_attr->Enable);
	isp_ini_fill_value("tnr:reg_tnr_ynr_enable", tnr_attr->YNREnable);
	isp_ini_fill_value("tnr:reg_tnr_cnr_enable", tnr_attr->CNREnable);
	isp_ini_fill_value("tnr:reg_tnr_motion_downsample_threshold_y_low", runtime->tnr_nr_attr.MotionDspThresholdLow);
	isp_ini_fill_value("tnr:reg_tnr_motion_downsample_threshold_y_high",
		runtime->tnr_nr_attr.MotionDspThresholdHigh);
	isp_ini_fill_value("tnr:reg_tnr_diff_blur_strength_y", runtime->tnr_md_attr.SadBlurStrengthY);
	isp_ini_fill_value("tnr:reg_tnr_ynr_2d_center_weight_zero_enable", runtime->tnr_nr_attr.CenterWtExcludeY2DEnable);
	isp_ini_fill_value("tnr:reg_tnr_ynr_3d_center_weight_zero_enable", runtime->tnr_nr_attr.CenterWtExcludeY3DEnable);
	isp_ini_fill_value("tnr:reg_tnr_ynr_small_vibration_suppression_enable",
			     runtime->tnr_nr_attr.YnrGrainNoiseSuppEnable);
	isp_ini_fill_value("tnr:reg_tnr_ynr_residual_threshold", runtime->tnr_nr_attr.YnrResidualThreshold);
	isp_ini_fill_value("tnr:reg_tnr_cnr_residual_threshold", runtime->tnr_nr_attr.CnrResidualThreshold);
	isp_ini_fill_value("tnr:reg_tnr_debug_mode", tnr_md_attr->DebugMoodeSel);

	/* reg_matf_2 */
	isp_ini_fill_value("tnr:reg_tnr_ynr_strength_2d", runtime->tnr_nr_attr.YnrStrength2D);
	isp_ini_fill_value("tnr:reg_tnr_ynr_strength_3d", runtime->tnr_nr_attr.YnrStrength3D);
	isp_ini_fill_value("tnr:reg_tnr_cnr_strength_2d", runtime->tnr_nr_attr.CnrStrength2D);
	isp_ini_fill_value("tnr:reg_tnr_cnr_strength_3d", runtime->tnr_nr_attr.CnrStrength3D);

	/* reg_matf_3 */
	isp_ini_fill_value("tnr:reg_tnr_motion_threshold_y_low", runtime->tnr_md_attr.MotionFactorYLow);
	isp_ini_fill_value("tnr:reg_tnr_motion_threshold_y_high", runtime->tnr_md_attr.MotionFactorYHigh);
	isp_ini_fill_value("tnr:reg_tnr_motion_threshold_c_low", runtime->tnr_md_attr.MotionFactorCLow);
	isp_ini_fill_value("tnr:reg_tnr_motion_threshold_c_high", runtime->tnr_md_attr.MotionFactorCHigh);
	// not in cmodel, but in rtl
	// isp_ini_fill_value("tnr:reg_mono_value", 0);

	/* reg_matf_4 ~ matf_8: filter threshold LUTs */
	isp_ini_fill_lut("tnr:reg_tnr_ynr_thr_2d_lut", runtime->tnr_nr_attr.YnrFilterThr2DLut, TNR_FLT_LUT_LEVEL_NUM);
	isp_ini_fill_lut("tnr:reg_tnr_ynr_thr_3d_lut0", runtime->tnr_nr_attr.YnrFilterThr3DLut0, TNR_FLT_LUT_LEVEL_NUM);
	isp_ini_fill_lut("tnr:reg_tnr_ynr_thr_3d_lut1", runtime->tnr_nr_attr.YnrFilterThr3DLut1, TNR_FLT_LUT_LEVEL_NUM);
	isp_ini_fill_lut("tnr:reg_tnr_cnr_thr_2d_lut", runtime->tnr_nr_attr.CnrFilterThr2DLut, TNR_FLT_LUT_LEVEL_NUM);
	isp_ini_fill_lut("tnr:reg_tnr_cnr_thr_3d_lut", runtime->tnr_nr_attr.CnrFilterThr3DLut, TNR_FLT_LUT_LEVEL_NUM);

	/* reg_matf_9 ~ matf_12: noise_model_y_base */
	isp_ini_fill_lut("tnr:reg_tnr_noise_model_y_base", runtime->tnr_nr_attr.NoiseModelYBase, TNR_LUMA_ZONE_NUM);

	/* reg_matf_13 ~ matf_16: noise_model_y_a */
	isp_ini_fill_lut("tnr:reg_tnr_noise_model_y_a", runtime->tnr_md_attr.NoiseModelYA, TNR_LUMA_ZONE_NUM);

	/* reg_matf_17 ~ matf_20: noise_model_y_b */
	isp_ini_fill_lut("tnr:reg_tnr_noise_model_y_b", runtime->tnr_md_attr.NoiseModelYB, TNR_LUMA_ZONE_NUM);

	/* reg_matf_21 ~ matf_24: noise_model_y_std */
	isp_ini_fill_lut("tnr:reg_tnr_noise_model_y_std", runtime->tnr_md_attr.NoiseModelYStd, TNR_LUMA_ZONE_NUM);

	/* reg_matf_25 ~ matf_28: noise_model_u_mean */
	isp_ini_fill_lut("tnr:reg_tnr_noise_model_u_mean", runtime->tnr_md_attr.NoiseModelUMean, TNR_LUMA_ZONE_NUM);

	/* reg_matf_29 ~ matf_32: noise_model_u_std */
	isp_ini_fill_lut("tnr:reg_tnr_noise_model_u_std", runtime->tnr_md_attr.NoiseModelUStd, TNR_LUMA_ZONE_NUM);

	/* reg_matf_33 ~ matf_36: noise_model_v_mean */
	isp_ini_fill_lut("tnr:reg_tnr_noise_model_v_mean", runtime->tnr_md_attr.NoiseModelVMean, TNR_LUMA_ZONE_NUM);

	/* reg_matf_37 ~ matf_40: noise_model_v_std + tnr_td_weight */
	isp_ini_fill_lut("tnr:reg_tnr_noise_model_v_std", runtime->tnr_md_attr.NoiseModelVStd, TNR_LUMA_ZONE_NUM);
	isp_ini_fill_value("tnr:reg_tnr_td_Weight", runtime->tnr_nr_attr.TdWeight);

	/* reg_matf_41 */
	isp_ini_fill_value("tnr:reg_tnr_ynr_merge_enable", 1);
	isp_ini_fill_value("tnr:reg_tnr_cnr_merge_enable", 1);
	isp_ini_fill_value("tnr:reg_tnr_ynr_prev_w", 0);
	isp_ini_fill_value("tnr:reg_tnr_cnr_prev_w", 0);
	isp_ini_fill_value("tnr:reg_tnr_ynr_merge_edge_str1", 2);
	isp_ini_fill_value("tnr:reg_tnr_cnr_merge_edge_str1", 2);
	isp_ini_fill_value("tnr:reg_tnr_ynr_merge_edge_str2", 3);
	isp_ini_fill_value("tnr:reg_tnr_cnr_merge_edge_str2", 3);
	isp_ini_fill_value("tnr:reg_tnr_ynr_merge_edge_t1", 3);
	isp_ini_fill_value("tnr:reg_tnr_ynr_merge_edge_t2", 5);

	/* reg_matf_42 */
	isp_ini_fill_value("tnr:reg_tnr_cnr_merge_edge_t1", 3);
	isp_ini_fill_value("tnr:reg_tnr_cnr_merge_edge_t2", 5);
	isp_ini_fill_value("tnr:reg_tnr_ynr_static_2d_t1", 3);
	isp_ini_fill_value("tnr:reg_tnr_cnr_static_2d_t1", 3);
	isp_ini_fill_value("tnr:reg_tnr_ynr_static_2d_t2", 5);
	isp_ini_fill_value("tnr:reg_tnr_cnr_static_2d_t2", 5);
	isp_ini_fill_value("tnr:reg_tnr_ynr_static_3d_w1", 16);

	/* reg_matf_43 */
	isp_ini_fill_value("tnr:reg_tnr_cnr_static_3d_w1", 16);
	isp_ini_fill_value("tnr:reg_tnr_ynr_static_3d_w2", 24);
	isp_ini_fill_value("tnr:reg_tnr_cnr_static_3d_w2", 24);
	isp_ini_fill_value("tnr:reg_tnr_ynr_static_3d_w3", 30);
	isp_ini_fill_value("tnr:reg_tnr_cnr_static_3d_w3", 30);
	isp_ini_fill_value("tnr:reg_tnr_ynr_static_2d_enable", 1);
	isp_ini_fill_value("tnr:reg_tnr_cnr_static_2d_enable", 1);

	/* reg_matf_44 */
	isp_ini_fill_value("tnr:reg_tnr_ynr_Hedge_2d_th1", runtime->tnr_nr_attr.HiEdge2DTh1);
	isp_ini_fill_value("tnr:reg_tnr_ynr_Hedge_2d_th2", runtime->tnr_nr_attr.HiEdge2DTh2);
	isp_ini_fill_value("tnr:reg_tnr_ynr_Hedge_2d_penalty1", runtime->tnr_nr_attr.HiEdge2DPenalty1);
	isp_ini_fill_value("tnr:reg_tnr_ynr_Hedge_2d_penalty2", runtime->tnr_nr_attr.HiEdge2DPenalty2);

	return ret;
}
