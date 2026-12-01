
#include "isp_module_ctrl_ini.h"

CVI_S32 isp_rlsc_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_rlsc_ctrl_runtime *runtime = _get_rlsc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_RADIAL_SHADING_ATTR_S *rlsc_attr = NULL;
	const ISP_RADIAL_SHADING_GAIN_LUT_ATTR_S *rlsc_gain_attr = NULL;

	isp_rlsc_ctrl_get_radial_shading_attr(ViPipe, &rlsc_attr);
	isp_rlsc_ctrl_get_radial_shading_gain_lut_attr(ViPipe, &rlsc_gain_attr);

	isp_ini_fill_section("lscr");

	isp_ini_fill_value("lscr:reg_lscr_enable", (CVI_U8)rlsc_attr->Enable);

	isp_ini_fill_value("lscr:reg_lscr_centerx", rlsc_attr->CenterX);
	isp_ini_fill_value("lscr:reg_lscr_centery", rlsc_attr->CenterY);
	isp_ini_fill_value("lscr:reg_lscr_norm", rlsc_attr->RadiusScaleRGB);
	isp_ini_fill_value("lscr:reg_lscr_strnth", runtime->rlsc_attr.RadiusStr);
	isp_ini_fill_value("lscr:reg_lscr_debug", 0);
	isp_ini_fill_value("lscr:reg_lscr_dmi_widthm1", 36);
	isp_ini_fill_value("lscr:reg_lscr_dmi_heightm1", 110);
	isp_ini_fill_value("lscr:reg_lscr_dy_gain", 128);
	isp_ini_fill_value("lscr:reg_lscr_nd_thr", runtime->rlsc_attr.NDThr);
	isp_ini_fill_value("lscr:reg_lscr_nd_str", runtime->rlsc_attr.NDStr);

	isp_ini_fill_lut("lscr:reg_lscr_gain_lut",
			rlsc_gain_attr->GGain, ISP_RLSC_WINDOW_SIZE);

	/* sync from cmodel, may not use */
	isp_ini_fill_lut("lscr:reg_lscr_gain_lut_b",
			rlsc_gain_attr->GGain, ISP_RLSC_WINDOW_SIZE);
	isp_ini_fill_lut("lscr:reg_lscr_gain_lut_g",
			rlsc_gain_attr->GGain, ISP_RLSC_WINDOW_SIZE);

	return ret;
}

