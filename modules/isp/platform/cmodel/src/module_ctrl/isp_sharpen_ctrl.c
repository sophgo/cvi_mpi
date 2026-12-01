
#include "isp_module_ctrl_ini.h"

CVI_S32 isp_sharpen_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;

	struct isp_sharpen_ctrl_runtime *runtime = _get_sharpen_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_SHARPEN_ATTR_S *sharpen_attr = NULL;

	isp_sharpen_ctrl_get_sharpen_attr(ViPipe, &sharpen_attr);

	isp_ini_fill_section("ee_post");
	isp_ini_fill_value("ee_post:reg_ee_enable", (CVI_U8)sharpen_attr->Enable);
	isp_ini_fill_value("ee_post:reg_ee_debug_mode", sharpen_attr->TuningMode);
	isp_ini_fill_value("ee_post:reg_ee_delta_wt_src_opt", sharpen_attr->EE1SrcType);
	isp_ini_fill_value("ee_post:reg_ee_noise_level", runtime->sharpen_attr.NoiseBase);
	isp_ini_fill_value("ee_post:reg_ee_delta_wt_coring_th", runtime->sharpen_attr.EE1CoringThr);
	isp_ini_fill_value("ee_post:reg_ee_delta_wt_gain", 175);
	isp_ini_fill_value("ee_post:reg_ee_con_eng_wt", runtime->sharpen_attr.EE1BlendWgt);
	isp_ini_fill_value("ee_post:reg_ee_flat_th", runtime->sharpen_attr.EE1FlatThr);
	isp_ini_fill_value("ee_post:reg_ee_edge_th", runtime->sharpen_attr.EE1EdgeThr);
	isp_ini_fill_value("ee_post:reg_ee_con_eng_slope", runtime->sharpen_param_out.TransitionRegionSlope);
	isp_ini_fill_value("ee_post:reg_ee_flat_region_str", runtime->sharpen_attr.EE1FlatRegionStr);
	isp_ini_fill_value("ee_post:reg_ee_edge_region_str", runtime->sharpen_attr.EE1EdgeRegionStr);
	isp_ini_fill_value("ee_post:reg_ee_motion_enable", (CVI_U8)sharpen_attr->MotionEn);
	isp_ini_fill_value("ee_post:reg_ee_motion_delta_wt_str", runtime->sharpen_attr.EE1MotionStr);
	isp_ini_fill_value("ee_post:reg_ee_static_delta_wt_str", runtime->sharpen_attr.EE1StaticStr);
	isp_ini_fill_value("ee_post:reg_ee_trans_delta_wt_str", runtime->sharpen_attr.EE1TransStr);
	isp_ini_fill_value("ee_post:reg_ee_filter_size_opt", sharpen_attr->enFilterType);
	isp_ini_fill_value("ee_post:reg_ee_coring_th", runtime->sharpen_attr.EE2CoringThr);
	isp_ini_fill_value("ee_post:reg_ee_blend_degamma", runtime->sharpen_attr.EE2BalanceRatio);
	isp_ini_fill_value("ee_post:reg_ee_overshoot_clip_ratio", runtime->sharpen_attr.OverShootRatio);
	isp_ini_fill_value("ee_post:reg_ee_undershoot_clip_ratio", runtime->sharpen_attr.UnderShootRatio);
	isp_ini_fill_value("ee_post:reg_ee_sharp_str", runtime->sharpen_attr.EE2SharpStr);
	isp_ini_fill_value("ee_post:reg_ee_chroma_adptctrl_en", (CVI_U8)sharpen_attr->SatShtCtrlEn);

	int *lut = calloc(1, EE_NOISE_LUT_NUM * sizeof(int));

	for (int i = 0; i < EE_NOISE_LUT_NUM; i++) {
		lut[i] = runtime->sharpen_attr.NoiseLut[i];
	}
	isp_ini_fill_lut("ee_post:reg_ee_noise_lut_u8", lut, EE_NOISE_LUT_NUM);

	int WTGainLut[9] = {0, 4, 8, 40, 128, 312, 648, 1200, 2016};

	isp_ini_fill_lut("ee_post:reg_ee_delta_wt_gain_lut_u11", WTGainLut, GAIN_LUT_NUM);

	free(lut);
	lut = NULL;

	char str[48] = {0};

	for (int i = 0; i < SHARPEN_LUT_NUM; i++) {
		snprintf(str, sizeof(str), "ee_post:reg_ee_chroma_adptctrl_lut_%02d", i);
		isp_ini_fill_value(str, runtime->sharpen_attr.HueShtCtrl[i]);
		memset(str, 0, sizeof(str));
	}

	for (int i = 0; i < EE_LUT_NODE; i++) {
		snprintf(str, sizeof(str), "ee_post:reg_ee_chroma_amp_lut_in_%d", i);
		isp_ini_fill_value(str, runtime->sharpen_attr.SatShtGainIn[i]);
		memset(str, 0, sizeof(str));
	}
	for (int i = 0; i < EE_LUT_NODE; i++) {
		snprintf(str, sizeof(str), "ee_post:reg_ee_chroma_amp_lut_out_%d", i);
		isp_ini_fill_value(str, runtime->sharpen_attr.SatShtGainOut[i]);
		memset(str, 0, sizeof(str));
	}
	for (int i = 0; i < EE_LUT_NODE - 1; i++) {
		snprintf(str, sizeof(str), "ee_post:reg_ee_chroma_amp_lut_slope_%d", i);
		isp_ini_fill_value(str, runtime->sharpen_param_out.SatShtGainSlope[i]);
		memset(str, 0, sizeof(str));
	}

	return ret;
}

