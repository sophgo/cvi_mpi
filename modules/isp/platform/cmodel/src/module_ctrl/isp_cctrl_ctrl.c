#include "isp_module_ctrl_ini.h"

CVI_S32 isp_cctrl_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_cctrl_ctrl_runtime *runtime = _get_cctrl_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_CCTRL_ATTR_S* cctrl_attr = NULL;

	isp_cctrl_ctrl_get_cctrl_attr(ViPipe, &cctrl_attr);

	isp_ini_fill_section("hsv_cctrl");

	/* reg_hsv_cctrl_reg0 (skip hw_auto_cg_en) */
	isp_ini_fill_value("hsv_cctrl:cctrl_enable", cctrl_attr->Enable);
	isp_ini_fill_value("hsv_cctrl:cctrl_false_color_suppression_enable", cctrl_attr->FalseColorSuppressionEnable);

	/* reg_hsv_cctrl_reg1 */
	isp_ini_fill_value("hsv_cctrl:cctrl_edge_gain", cctrl_attr->EdgeGain);
	isp_ini_fill_value("hsv_cctrl:cctrl_edge_thr", cctrl_attr->EdgeThr);

	/* reg_hsv_cctrl_hue2hue_lut_0 ~ _5 (24 entries) */
	isp_ini_fill_lut("hsv_cctrl:cctrl_hue2hue_lut", cctrl_attr->Hue2Hue, CCTRL_HUE_LUT_NUM);

	/* reg_hsv_cctrl_hue2sat_lut_0 ~ _5 (24 entries) */
	isp_ini_fill_lut("hsv_cctrl:cctrl_hue2sat_lut", cctrl_attr->Hue2Sat, CCTRL_HUE_LUT_NUM);

	/* reg_hsv_cctrl_hue2int_lut_0 ~ _5 (24 entries) */
	isp_ini_fill_lut("hsv_cctrl:cctrl_hue2int_lut", cctrl_attr->Hue2Int, CCTRL_HUE_LUT_NUM);

	/* reg_hsv_cctrl_hue2edg_lut_0 ~ _5 (24 entries) */
	isp_ini_fill_lut("hsv_cctrl:cctrl_hue2edg_lut", cctrl_attr->Hue2Edg, CCTRL_HUE_LUT_NUM);

	/* reg_hsv_cctrl_chroma_lut_0 ~ _1 (8 entries) */
	isp_ini_fill_lut("hsv_cctrl:cctrl_chroma_lut", cctrl_attr->Chroma, CCTRL_CHROMA_LUT_NUM);

	/* skip reg_hsv_shadow_rd_sel */

	/* reg_hsv_cctrl_fcs2hue_lut_0 ~ _5 (24 entries) */
	isp_ini_fill_lut("hsv_cctrl:cctrl_fcs2hue_lut", cctrl_attr->FcsHue, CCTRL_FCS_HUE_LUT_NUM);

	return ret;
}
