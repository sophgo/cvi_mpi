
#include "isp_module_ctrl_ini.h"

CVI_S32 isp_drc_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_drc_ctrl_runtime *runtime = _get_drc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_DRC_ATTR_S *drc_attr = NULL;

	isp_drc_ctrl_get_drc_attr(ViPipe, &drc_attr);

	// subimg calculation, just for cmodel. rtl need cal tilemode in vi
	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	CVI_U32 BlockNumH = drc_attr->BlockNumW * pstIspCtx->stSysRect.u32Height / pstIspCtx->stSysRect.u32Width;

	BlockNumH = MINMAX(BlockNumH, 7, 47);

	int sub_img_width = drc_attr->BlockNumW + 1;
	int sub_img_height = BlockNumH + 1;
	int img_width = MAX(pstIspCtx->stSysRect.u32Width, 1);
	int img_height = MAX(pstIspCtx->stSysRect.u32Height, 1);
	int subimg_ratio_hori = img_width * 64 / sub_img_width;
	int subimg_ratio_vert = img_height * 64 / sub_img_height;

	unsigned int subimg_ratio_hori_div = sub_img_width * 65536 / img_width;
	unsigned int subimg_ratio_vert_div = sub_img_height * 65536 / img_height;
	int tone_curve_l_lut[DRC_CURVE_L_LUT_NUM] = {0};
	int tone_curve_r_lut[DRC_CURVE_R_LUT_NUM] = {0};


	isp_ini_fill_section("drc");

	isp_ini_fill_value("drc:reg_enable", (CVI_U8)drc_attr->Enable);
	isp_ini_fill_value("drc:reg_subimg_width", drc_attr->BlockNumW);
	isp_ini_fill_value("drc:reg_subimg_height", BlockNumH);
	isp_ini_fill_value("drc:reg_subimg_ratio_hori", subimg_ratio_hori);
	isp_ini_fill_value("drc:reg_subimg_ratio_vert", subimg_ratio_vert);
	isp_ini_fill_value("drc:reg_subimg_ratio_hori_div", subimg_ratio_hori_div);
	isp_ini_fill_value("drc:reg_subimg_ratio_vert_div", subimg_ratio_vert_div);

	/* blk_cnt_div — sub-block pixel count divisors for cmodel, need check rtl related register */
	int blk_width0  = img_width / sub_img_width;
	int blk_width1  = img_width / sub_img_width + 1;
	int blk_height0 = img_height / sub_img_height;
	int blk_height1 = img_height / sub_img_height + 1;

	isp_ini_fill_value("drc:reg_blk_cnt0_div", (1 << 20) / (blk_width0 * blk_height0));
	isp_ini_fill_value("drc:reg_blk_cnt1_div", (1 << 20) / (blk_width0 * blk_height1));
	isp_ini_fill_value("drc:reg_blk_cnt2_div", (1 << 20) / (blk_width1 * blk_height0));
	isp_ini_fill_value("drc:reg_blk_cnt3_div", (1 << 20) / (blk_width1 * blk_height1));

	isp_ini_fill_value("drc:reg_subimg_lpf_mode", 2);

	isp_ini_fill_value("drc:reg_intensity_mode", 0);
	isp_ini_fill_lut("drc:reg_yv_bld_lut", runtime->drc_param_out.reg_drc_yv_bld_lut, DRC_YV_BLD_LUT_NUM);
	isp_ini_fill_lut("drc:reg_input_bld_lut", runtime->drc_param_out.reg_drc_input_bld_lut, DRC_INPUT_BLD_LUT_NUM);

	isp_ini_fill_value("drc:reg_tone_curve_enable", 0);
	isp_ini_fill_lut("drc:reg_tone_curve_l_lut", tone_curve_l_lut, DRC_CURVE_L_LUT_NUM);
	isp_ini_fill_lut("drc:reg_tone_curve_r_lut", tone_curve_r_lut, DRC_CURVE_R_LUT_NUM);

	isp_ini_fill_value("drc:reg_hori_lpf_th1", 1536);
	isp_ini_fill_value("drc:reg_hori_lpf_th2", 2048);
	isp_ini_fill_value("drc:reg_hori_lpf_th3", 2560);
	isp_ini_fill_value("drc:reg_hori_lpf_th4", 3072);
	isp_ini_fill_value("drc:reg_hori_lpf_th5", 3200);
	isp_ini_fill_value("drc:reg_hori_lpf_th6", 3500);
	isp_ini_fill_value("drc:reg_q_coeff1", -1732);
	isp_ini_fill_value("drc:reg_q_coeff2", -2715);
	isp_ini_fill_value("drc:reg_q_coeff3", -2548);
	isp_ini_fill_value("drc:reg_q_coeff4", -2548);

	isp_ini_fill_value("drc:reg_b2q_th", 256);
	isp_ini_fill_value("drc:reg_fbc_enable", 1);
	isp_ini_fill_value("drc:reg_fbc_raito", drc_attr->FSBPstr);
	isp_ini_fill_value("drc:reg_anti_halo_mode", drc_attr->DeFlareMode);
	isp_ini_fill_value("drc:reg_anti_halo_ratio", drc_attr->DeFlareRatio);
	isp_ini_fill_value("drc:reg_anti_halo_slope", drc_attr->DeFlareSlope);

	isp_ini_fill_value("drc:reg_strength", runtime->drc_param_out.reg_drc_strength);
	isp_ini_fill_value("drc:reg_outbld_curve_enable", 1);
	isp_ini_fill_lut("drc:reg_outbld_curve_l_lut", runtime->drc_param_out.reg_drc_outbld_curve_l_lut, DRC_CURVE_L_LUT_NUM);
	isp_ini_fill_lut("drc:reg_outbld_curve_r_lut", runtime->drc_param_out.reg_drc_outbld_curve_r_lut, DRC_CURVE_R_LUT_NUM);

	isp_ini_fill_value("drc:reg_gain_ctrl_enable", 1);
	isp_ini_fill_value("drc:reg_max_gain", drc_attr->GainUB);
	isp_ini_fill_value("drc:reg_min_gain", drc_attr->GainLB);

	isp_ini_fill_value("drc:reg_sat_th", drc_attr->ColorSuppThr);
	isp_ini_fill_value("drc:reg_sat_delta", runtime->drc_param_out.reg_drc_sat_delta);
	isp_ini_fill_value("drc:reg_sat_wt_low", drc_attr->ColorSuppLow);

	// [drc_sw] section required by the cmodel drc stage binary
	isp_ini_fill_section("drc_sw");
	isp_ini_fill_value("drc_sw:DRC_SwControl", 0);
	isp_ini_fill_value("drc_sw:DRC_Enable", (CVI_U8)drc_attr->Enable);
	isp_ini_fill_value("drc_sw:DRC_AutoMode", 0);
	isp_ini_fill_value("drc_sw:DRC_Strength", runtime->drc_param_out.reg_drc_strength);
	isp_ini_fill_value("drc_sw:DRC_StrengthMin", drc_attr->stManual.StrengthMin);
	isp_ini_fill_value("drc_sw:DRC_StrengthMax", drc_attr->stManual.StrengthMax);
	isp_ini_fill_value("drc_sw:DRC_GainUB", drc_attr->GainUB);
	isp_ini_fill_value("drc_sw:DRC_GainLB", drc_attr->GainLB);
	isp_ini_fill_value("drc_sw:DRC_GloalToneEn", 0);
	isp_ini_fill_value("drc_sw:DRC_TargetYscal", 0);
	isp_ini_fill_value("drc_sw:DRC_SaturationLow", drc_attr->SaturationLow);
	isp_ini_fill_value("drc_sw:DRC_SaturationHigh", drc_attr->SaturationHigh);
	isp_ini_fill_value("drc_sw:DRC_ContrastLow", drc_attr->ContrastLow);
	isp_ini_fill_value("drc_sw:DRC_ContrastHigh", drc_attr->ContrastHigh);
	isp_ini_fill_value("drc_sw:DRC_LinearTH", 0);
	isp_ini_fill_value("drc_sw:DRC_BlockNumWidth", drc_attr->BlockNumW);
	isp_ini_fill_value("drc_sw:DRC_BlockNumHeight", BlockNumH);
	isp_ini_fill_value("drc_sw:DRC_FSBPstr", drc_attr->FSBPstr);
	isp_ini_fill_value("drc_sw:DRC_SSBPstr", 128);
	isp_ini_fill_value("drc_sw:DRC_SSBPgain", 64);
	isp_ini_fill_value("drc_sw:DRC_AdaptiveLowStr", drc_attr->AdaptiveLowStr);
	isp_ini_fill_value("drc_sw:DRC_AdaptiveHighStr", drc_attr->AdaptiveHighStr);
	isp_ini_fill_value("drc_sw:DRC_AdaptiveRatio", drc_attr->AdaptiveRatio);
	isp_ini_fill_value("drc_sw:DRC_ColorSuppressStr", drc_attr->ColorSuppStr);

	return ret;
}

