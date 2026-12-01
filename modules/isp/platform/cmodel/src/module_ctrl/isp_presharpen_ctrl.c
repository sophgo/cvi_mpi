
#include "isp_module_ctrl_ini.h"

extern CVI_U8 PresharpenGammaLut[65];

CVI_S32 isp_presharpen_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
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

	isp_ini_fill_section("ee_pre");
	isp_ini_fill_value("ee_pre:reg_ee_enable", (CVI_U8)presharpen_attr->Enable);
	isp_ini_fill_value("ee_pre:reg_ee_debug_mode", presharpen_attr->TuningMode);
	isp_ini_fill_value("ee_pre:reg_ee_gamma_selection", (CVI_U8)presharpen_attr->GammaSelection);
	isp_ini_fill_value("ee_pre:reg_ee_ch_selection", (CVI_U8)presharpen_attr->ChnSelection);
	isp_ini_fill_value("ee_pre:reg_ee_E5a_enh", runtime->edge_ext_attr.E5aEnhance);
	isp_ini_fill_value("ee_pre:reg_ee_E5b_enh", runtime->edge_ext_attr.E5bEnhance);
	isp_ini_fill_value("ee_pre:reg_ee_E5c_enh", runtime->edge_ext_attr.E5cEnhance);
	isp_ini_fill_value("ee_pre:reg_ee_E5b2_enh", runtime->edge_ext_attr.E7Enhance);
	isp_ini_fill_value("ee_pre:reg_ee_E5a_norm", 8);
	isp_ini_fill_value("ee_pre:reg_ee_E5b_norm", 8);
	isp_ini_fill_value("ee_pre:reg_ee_E5c_norm", 8);
	isp_ini_fill_value("ee_pre:reg_ee_E5b2_norm", 8);
	isp_ini_fill_value("ee_pre:reg_ee_eng_norm", 0);
	isp_ini_fill_value("ee_pre:reg_ee_con_norm", 0);
	isp_ini_fill_value("ee_pre:reg_ee_con_eng_wt", runtime->presharpen_attr.ConEngBlendWt);
	isp_ini_fill_value("ee_pre:reg_ee_blend_th", runtime->edge_ext_attr.BlendThrLow);
	isp_ini_fill_value("ee_pre:reg_ee_blend_slope", runtime->presharpen_param_out.ExtBlendSlope);
	isp_ini_fill_value("ee_pre:reg_ee_blend_w1", runtime->edge_ext_attr.BlendWgtLow);
	isp_ini_fill_value("ee_pre:reg_ee_blend_w2", runtime->edge_ext_attr.BlendWgtHigh);
	isp_ini_fill_value("ee_pre:reg_ee_param_auto_enable", (CVI_U8)presharpen_attr->ParamAutoEn);
	isp_ini_fill_value("ee_pre:reg_ee_th_flat", runtime->presharpen_attr.FlatThr);
	isp_ini_fill_value("ee_pre:reg_ee_th_edge", runtime->presharpen_attr.EdgeThr);
	isp_ini_fill_value("ee_pre:reg_ee_th_flat_HLD", runtime->presharpen_attr.FlatThrHLD);
	isp_ini_fill_value("ee_pre:reg_ee_th_edge_HLD", runtime->presharpen_attr.EdgeThrHLD);
	isp_ini_fill_value("ee_pre:reg_ee_th_lum_HLD", runtime->presharpen_attr.LumaThrHLD);
	isp_ini_fill_value("ee_pre:reg_ee_over_under_shoot_enable", (CVI_U8)refine_attr->OverUnderShootEn);
	isp_ini_fill_value("ee_pre:reg_ee_th_overshoot", runtime->refine_attr.OvershootThr);
	isp_ini_fill_value("ee_pre:reg_ee_wt_overshoot", runtime->refine_attr.OshootWgtHigh);
	isp_ini_fill_value("ee_pre:reg_ee_slope_overshoot", runtime->refine_attr.OshootSlope);
	isp_ini_fill_value("ee_pre:reg_ee_th_undershoot", runtime->refine_attr.UndershootThr);
	isp_ini_fill_value("ee_pre:reg_ee_wt_undershoot", runtime->refine_attr.UshootWgtHigh);
	isp_ini_fill_value("ee_pre:reg_ee_slope_undershoot", runtime->refine_attr.UshootSlope);
	isp_ini_fill_value("ee_pre:reg_ee_th_undershoot_lum", runtime->refine_attr.UshootLumThrLow);
	isp_ini_fill_value("ee_pre:reg_ee_slope_undershoot_lum", runtime->presharpen_param_out.UshootLumSlope);
	isp_ini_fill_value("ee_pre:reg_ee_ushoot_clampwt_lum", runtime->refine_attr.UshootLumClampWgt);
	isp_ini_fill_value("ee_pre:reg_ee_th_undershoot_eng", runtime->refine_attr.UshootEngThrLow);
	isp_ini_fill_value("ee_pre:reg_ee_ushoot_clampwt_eng", runtime->refine_attr.UshootEngClampWgt);
	isp_ini_fill_value("ee_pre:reg_ee_slope_undershoot_eng", runtime->presharpen_param_out.UshootEngSlope);
	isp_ini_fill_value("ee_pre:reg_ee_ushoot_str_lum_eng", runtime->refine_attr.UshootLumEngStr);
	isp_ini_fill_value("ee_pre:reg_ee_ushoot_norm_lum_eng", runtime->refine_attr.UshootLumEngNorm);
	isp_ini_fill_value("ee_pre:reg_ee_thin_wt_for_flat", runtime->edge_ext_attr.ThinWgtFlat);
	isp_ini_fill_value("ee_pre:reg_ee_thin_wt_for_edge", runtime->edge_ext_attr.ThinWgtEdge);
	isp_ini_fill_value("ee_pre:reg_ee_slope_con_eng", runtime->presharpen_param_out.ConEngSlope);
	isp_ini_fill_value("ee_pre:reg_ee_thin_wt_UHF_HF", runtime->edge_ext_attr.ThinWgtUHF_HF);
	isp_ini_fill_value("ee_pre:reg_ee_robust_wt_HF_SHF", runtime->edge_ext_attr.RobustWgtHF_SHF);
	isp_ini_fill_value("ee_pre:reg_ee_thin_wt_against_SHF", runtime->edge_ext_attr.ThinWgtAgainstSHF);
	isp_ini_fill_value("ee_pre:reg_ee_robust_wt_against_MF", runtime->edge_ext_attr.RobustWgtAgainstMF);
	isp_ini_fill_value("ee_pre:reg_ee_thin_wt_HLD_flat", runtime->edge_ext_attr.ThinWgtFlatHLD);
	isp_ini_fill_value("ee_pre:reg_ee_thin_wt_HLD_edge", runtime->edge_ext_attr.ThinWgtEdgeHLD);
	isp_ini_fill_value("ee_pre:reg_ee_slope_con_eng_HLD", runtime->presharpen_param_out.ConEngSlopeHLD);
	isp_ini_fill_value("ee_pre:reg_ee_thin_HLD_wt_UHF_HF", runtime->edge_ext_attr.ThinWgtUHF_HF_HLD);
	isp_ini_fill_value("ee_pre:reg_ee_robust_HLD_wt_HF_SHF", runtime->edge_ext_attr.RobustWgtHF_SHF_HLD);
	isp_ini_fill_value("ee_pre:reg_ee_thin_HLD_wt_against_SHF", runtime->edge_ext_attr.ThinWgtAgainstSHF_HLD);
	isp_ini_fill_value("ee_pre:reg_ee_robust_HLD_wt_against_MF", runtime->edge_ext_attr.RobustWgtAgainstMF_HLD);
	isp_ini_fill_value("ee_pre:reg_ee_region_str_enable", (CVI_U8)edge_ext_attr->RegionStrEn);
	isp_ini_fill_value("ee_pre:reg_ee_thin_enh", runtime->presharpen_attr.ThinStr);
	isp_ini_fill_value("ee_pre:reg_ee_robust_enh", runtime->presharpen_attr.RobustStr);
	isp_ini_fill_value("ee_pre:reg_ee_str_flat_region", runtime->presharpen_attr.FlatStr);
	isp_ini_fill_value("ee_pre:reg_ee_str_edge_region", runtime->presharpen_attr.EdgeStr);
	isp_ini_fill_value("ee_pre:reg_ee_slope_flat_region", runtime->presharpen_attr.StrFlatSlope);
	isp_ini_fill_value("ee_pre:reg_ee_slope_edge_region", runtime->presharpen_attr.StrEdgeSlope);
	isp_ini_fill_value("ee_pre:reg_ee_refine_edge_type_sel", refine_attr->RefineEdgeType);
	isp_ini_fill_value("ee_pre:reg_ee_refine_by_lum_th_low", runtime->refine_attr.LumaLowThr);
	isp_ini_fill_value("ee_pre:reg_ee_refine_by_lum_th_high", runtime->refine_attr.LumaHighThr);
	isp_ini_fill_value("ee_pre:reg_ee_refine_by_lum_step_low", runtime->refine_attr.LumaLowStep);
	isp_ini_fill_value("ee_pre:reg_ee_refine_by_lum_step_high", runtime->refine_attr.LumaHighStep);

	int *lut = calloc(1, PRE_EE_REFINE_LUT_NUM * sizeof(int));

	for (int i = 0; i < PRE_EE_REFINE_LUT_NUM; i++) {
		lut[i] = runtime->refine_attr.LumaLowLut[i];
	}
	isp_ini_fill_lut("ee_pre:reg_ee_refine_by_lum_lut_low_u8", lut, PRE_EE_REFINE_LUT_NUM);
	for (int i = 0; i < PRE_EE_REFINE_LUT_NUM; i++) {
		lut[i] = runtime->refine_attr.LumaHighLut[i];
	}
	isp_ini_fill_lut("ee_pre:reg_ee_refine_by_lum_lut_high_u8", lut, PRE_EE_REFINE_LUT_NUM);

	isp_ini_fill_value("ee_pre:reg_ee_refine_by_edge_th_low", runtime->refine_attr.EdgeLowThr);
	isp_ini_fill_value("ee_pre:reg_ee_refine_by_edge_th_high", runtime->refine_attr.EdgeHighThr);
	isp_ini_fill_value("ee_pre:reg_ee_refine_by_edge_step_low", runtime->refine_attr.EdgeLowStep);
	isp_ini_fill_value("ee_pre:reg_ee_refine_by_edge_step_high", runtime->refine_attr.EdgeHighStep);
	for (int i = 0; i < PRE_EE_REFINE_LUT_NUM; i++) {
		lut[i] = runtime->refine_attr.EdgeLowLut[i];
	}
	isp_ini_fill_lut("ee_pre:reg_ee_refine_by_edge_lut_low_u8", lut, PRE_EE_REFINE_LUT_NUM);
	for (int i = 0; i < PRE_EE_REFINE_LUT_NUM; i++) {
		lut[i] = runtime->refine_attr.EdgeHighLut[i];
	}
	isp_ini_fill_lut("ee_pre:reg_ee_refine_by_edge_lut_high_u8", lut, PRE_EE_REFINE_LUT_NUM);
	free(lut);
	lut = NULL;
	isp_ini_fill_value("ee_pre:reg_ee_edge_th_low", runtime->presharpen_attr.EdgeLowEndThr);
	isp_ini_fill_value("ee_pre:reg_ee_edge_th_mid", runtime->presharpen_attr.EdgeMidEndThr);
	isp_ini_fill_value("ee_pre:reg_ee_edge_th_high", runtime->presharpen_attr.EdgeHighEndThr);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_en", (CVI_U8)presharpen_attr->SatShtCtrlEn);
	isp_ini_fill_value("ee_pre:reg_ee_edge_th_out_format", (CVI_U8)presharpen_attr->EdgeOutFormat);
	// chroma adptctrl lut
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_00", runtime->presharpen_attr.HueShtCtrl[0]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_01", runtime->presharpen_attr.HueShtCtrl[1]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_02", runtime->presharpen_attr.HueShtCtrl[2]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_03", runtime->presharpen_attr.HueShtCtrl[3]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_04", runtime->presharpen_attr.HueShtCtrl[4]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_05", runtime->presharpen_attr.HueShtCtrl[5]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_06", runtime->presharpen_attr.HueShtCtrl[6]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_07", runtime->presharpen_attr.HueShtCtrl[7]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_08", runtime->presharpen_attr.HueShtCtrl[8]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_09", runtime->presharpen_attr.HueShtCtrl[9]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_10", runtime->presharpen_attr.HueShtCtrl[10]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_11", runtime->presharpen_attr.HueShtCtrl[11]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_12", runtime->presharpen_attr.HueShtCtrl[12]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_13", runtime->presharpen_attr.HueShtCtrl[13]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_14", runtime->presharpen_attr.HueShtCtrl[14]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_15", runtime->presharpen_attr.HueShtCtrl[15]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_16", runtime->presharpen_attr.HueShtCtrl[16]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_17", runtime->presharpen_attr.HueShtCtrl[17]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_18", runtime->presharpen_attr.HueShtCtrl[18]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_19", runtime->presharpen_attr.HueShtCtrl[19]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_20", runtime->presharpen_attr.HueShtCtrl[20]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_21", runtime->presharpen_attr.HueShtCtrl[21]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_22", runtime->presharpen_attr.HueShtCtrl[22]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_23", runtime->presharpen_attr.HueShtCtrl[23]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_24", runtime->presharpen_attr.HueShtCtrl[24]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_25", runtime->presharpen_attr.HueShtCtrl[25]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_26", runtime->presharpen_attr.HueShtCtrl[26]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_27", runtime->presharpen_attr.HueShtCtrl[27]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_28", runtime->presharpen_attr.HueShtCtrl[28]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_29", runtime->presharpen_attr.HueShtCtrl[29]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_30", runtime->presharpen_attr.HueShtCtrl[30]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_31", runtime->presharpen_attr.HueShtCtrl[31]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_adptctrl_lut_32", runtime->presharpen_attr.HueShtCtrl[32]);
	// chroma amp lut
	isp_ini_fill_value("ee_pre:reg_ee_chroma_amp_lut_in_0", runtime->presharpen_attr.SatShtGainIn[0]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_amp_lut_in_1", runtime->presharpen_attr.SatShtGainIn[1]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_amp_lut_in_2", runtime->presharpen_attr.SatShtGainIn[2]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_amp_lut_in_3", runtime->presharpen_attr.SatShtGainIn[3]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_amp_lut_out_0", runtime->presharpen_attr.SatShtGainOut[0]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_amp_lut_out_1", runtime->presharpen_attr.SatShtGainOut[1]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_amp_lut_out_2", runtime->presharpen_attr.SatShtGainOut[2]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_amp_lut_out_3", runtime->presharpen_attr.SatShtGainOut[3]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_amp_lut_slope_0", runtime->presharpen_param_out.SatShtGainSlope[0]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_amp_lut_slope_1", runtime->presharpen_param_out.SatShtGainSlope[1]);
	isp_ini_fill_value("ee_pre:reg_ee_chroma_amp_lut_slope_2", runtime->presharpen_param_out.SatShtGainSlope[2]);

	isp_ini_fill_lut("ee_pre:reg_ee_gamma_lut_u10", PresharpenGammaLut, PRE_EE_GAMMA_LUT_NUM);

	signed short E5c_Coef[6] = {256, -32, -32, 0, 0, 0};
	signed short E5a_Coef[6] = {164, 22, -13, -22, -15, 2};
	signed short E5b_Coef[6] = {104, 35, 4, -18, -20, -7};
	signed short E5b2_Coef[6] = {104, 35, 4, -18, -20, -7};

	isp_ini_fill_lut("ee_pre:reg_ee_E5a_coef_s11", E5a_Coef, PRE_E5_COEF_LUT_NUM);
	isp_ini_fill_lut("ee_pre:reg_ee_E5b_coef_s11", E5b_Coef, PRE_E5_COEF_LUT_NUM);
	isp_ini_fill_lut("ee_pre:reg_ee_E5b2_coef_s11", E5b2_Coef, PRE_E5_COEF_LUT_NUM);
	isp_ini_fill_lut("ee_pre:reg_ee_E5c_coef_s11", E5c_Coef, PRE_E7_COEF_LUT_NUM);

	return ret;
}

