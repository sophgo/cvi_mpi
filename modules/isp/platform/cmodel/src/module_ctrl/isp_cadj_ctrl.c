#include "isp_module_ctrl_ini.h"

CVI_S32 isp_cadj_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_cadj_ctrl_runtime *runtime = _get_cadj_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_CADJ_ATTR_S* cadj_attr = NULL;

	isp_cadj_ctrl_get_cadj_attr(ViPipe, &cadj_attr);

	isp_ini_fill_section("cadj");

	/* reg_cadj_0 */
	isp_ini_fill_value("cadj:cadj_enable", cadj_attr->Enable);
	isp_ini_fill_value("cadj:cadj_yee_enable", cadj_attr->YeeEnable);
	isp_ini_fill_value("cadj:cadj_yee_pos_gain", cadj_attr->YeePosGain);
	isp_ini_fill_value("cadj:cadj_yee_neg_gain", cadj_attr->YeeNegGain);
	isp_ini_fill_value("cadj:cadj_yee_pos_invert", cadj_attr->YeePosInvert);
	isp_ini_fill_value("cadj:cadj_yee_neg_invert", cadj_attr->YeeNegInvert);

	/* reg_cadj_1 */
	isp_ini_fill_value("cadj:cadj_ybrt_enable", cadj_attr->YbrtEnable);
	isp_ini_fill_value("cadj:cadj_ybrt_gain", cadj_attr->YbrtGain);
	isp_ini_fill_value("cadj:cadj_hue_rotate_enable", cadj_attr->HueRotateEnable);
	isp_ini_fill_value("cadj:cadj_hue_quadrant", cadj_attr->HueQuadrant);
	isp_ini_fill_value("cadj:cadj_sat2sat_enable", cadj_attr->Sat2SatEnable);
	isp_ini_fill_value("cadj:cadj_sat2sat_gain", cadj_attr->Sat2SatGain);
	isp_ini_fill_value("cadj:cadj_color_protect_enable", cadj_attr->ColorProtectEnable);
	isp_ini_fill_value("cadj:cadj_color_protect_blend", cadj_attr->ColorProtectBlend);
	isp_ini_fill_value("cadj:cadj_luma2sat_enable", cadj_attr->Luma2SatEnable);

	/* reg_cadj_2 ~ cadj_6: sat2sat_lut (17 entries) */
	isp_ini_fill_lut("cadj:cadj_sat2sat_lut", cadj_attr->Sat2SatLut, CADJ_SAT_LUT_NUM);

	/* reg_cadj_6 ~ cadj_10: luma2sat_lut (17 entries) */
	isp_ini_fill_lut("cadj:cadj_luma2sat_lut", cadj_attr->Luma2SatLut, CADJ_SAT_LUT_NUM);

	/* reg_cadj_11 (skip shdw_read_sel, hw_auto_cg_en) */
	isp_ini_fill_value("cadj:cadj_bypass", 0);
	isp_ini_fill_value("cadj:cadj_guard_cnt", 0);

	return ret;
}
