
#include "isp_module_ctrl_ini.h"

CVI_S32 isp_bnr_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_bnr_ctrl_runtime *runtime = _get_bnr_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_BNR_ATTR_S *bnr_attr = NULL;
	const ISP_BNR_FILTER_ATTR_S *bnr_filter_attr = NULL;

	isp_bnr_ctrl_get_bnr_attr(ViPipe, &bnr_attr);
	isp_bnr_ctrl_get_bnr_filter_attr(ViPipe, &bnr_filter_attr);

	isp_ini_fill_section("bnr");
	isp_ini_fill_value("bnr:reg_u1_bnr_enable", (CVI_U8)bnr_attr->Enable);
	isp_ini_fill_value("bnr:reg_u1_bnr_bilat_th_en", (CVI_U8)bnr_attr->PreFilterEnable);
	isp_ini_fill_value("bnr:reg_u1_bnr_bilat_center_sel", (CVI_U8)bnr_attr->PreFilterModeSel);
	isp_ini_fill_value("bnr:reg_u2_bnr_debugmode", bnr_filter_attr->DebugMode);
	isp_ini_fill_value("bnr:reg_u1_bnr_filtmode", runtime->bnr_attr.FilterKsize);
	isp_ini_fill_value("bnr:reg_u10_bnr_bilat_th1", runtime->bnr_attr.PreFilterStdThr1);
	isp_ini_fill_value("bnr:reg_u10_bnr_bilat_th2", runtime->bnr_attr.PreFilterStdThr2);
	isp_ini_fill_value("bnr:reg_u5_bnr_bilat_blend_w",
			   (runtime->bnr_attr.NrBlendWt > 16) ? 16 : runtime->bnr_attr.NrBlendWt);

	isp_ini_fill_lut("bnr:reg_u5_bnr_sweight", runtime->bnr_attr.GussianKernelWt, BNR_WEIGHT_LUT_NUM);
	isp_ini_fill_lut("bnr:reg_u10_bnr_rthnlm_r_lut_base", runtime->bnr_param_out.attr.Filter1GaussianCurve, BNR_BASE_LUT_NUM);
	isp_ini_fill_lut("bnr:reg_u10_bnr_rthnlm_gr_lut_base", runtime->bnr_param_out.attr.Filter1GaussianCurve, BNR_BASE_LUT_NUM);
	isp_ini_fill_lut("bnr:reg_u10_bnr_rthnlm_gb_lut_base", runtime->bnr_param_out.attr.Filter1GaussianCurve, BNR_BASE_LUT_NUM);
	isp_ini_fill_lut("bnr:reg_u10_bnr_rthnlm_b_lut_base", runtime->bnr_param_out.attr.Filter1GaussianCurve, BNR_BASE_LUT_NUM);

	isp_ini_fill_lut("bnr:reg_u10_bnr_rthbf_r_lut_base", runtime->bnr_param_out.attr.Filter2GaussianCurve, BNR_BASE_LUT_NUM);
	isp_ini_fill_lut("bnr:reg_u10_bnr_rthbf_gr_lut_base", runtime->bnr_param_out.attr.Filter2GaussianCurve, BNR_BASE_LUT_NUM);
	isp_ini_fill_lut("bnr:reg_u10_bnr_rthbf_gb_lut_base", runtime->bnr_param_out.attr.Filter2GaussianCurve, BNR_BASE_LUT_NUM);
	isp_ini_fill_lut("bnr:reg_u10_bnr_rthbf_b_lut_base", runtime->bnr_param_out.attr.Filter2GaussianCurve, BNR_BASE_LUT_NUM);

	isp_ini_fill_lut("bnr:reg_u10_bnr_rthnlm_r_lut_luma", runtime->bnr_param_out.attr.Filter1LumaOffset, BNR_LUMA_LUT_NUM);
	isp_ini_fill_lut("bnr:reg_u10_bnr_rthnlm_gr_lut_luma", runtime->bnr_param_out.attr.Filter1LumaOffset, BNR_LUMA_LUT_NUM);
	isp_ini_fill_lut("bnr:reg_u10_bnr_rthnlm_gb_lut_luma", runtime->bnr_param_out.attr.Filter1LumaOffset, BNR_LUMA_LUT_NUM);
	isp_ini_fill_lut("bnr:reg_u10_bnr_rthnlm_b_lut_luma", runtime->bnr_param_out.attr.Filter1LumaOffset, BNR_LUMA_LUT_NUM);

	isp_ini_fill_lut("bnr:reg_u10_bnr_rthbf_r_lut_luma", runtime->bnr_param_out.attr.Filter2LumaOffset, BNR_LUMA_LUT_NUM);
	isp_ini_fill_lut("bnr:reg_u10_bnr_rthbf_gr_lut_luma", runtime->bnr_param_out.attr.Filter2LumaOffset, BNR_LUMA_LUT_NUM);
	isp_ini_fill_lut("bnr:reg_u10_bnr_rthbf_gb_lut_luma", runtime->bnr_param_out.attr.Filter2LumaOffset, BNR_LUMA_LUT_NUM);
	isp_ini_fill_lut("bnr:reg_u10_bnr_rthbf_b_lut_luma", runtime->bnr_param_out.attr.Filter2LumaOffset, BNR_LUMA_LUT_NUM);

	/* sync from cmodel, may costdown in phobos3
	 * missing: reg_u4_bnr_out_sel
	 */

	return ret;
}

