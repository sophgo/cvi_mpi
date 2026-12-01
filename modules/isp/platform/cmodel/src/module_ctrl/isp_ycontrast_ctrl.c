
#include "isp_module_ctrl_ini.h"

CVI_S32 isp_ycontrast_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ycontrast_ctrl_runtime *runtime = _get_ycontrast_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_YCONTRAST_ATTR_S *ycontrast_attr = NULL;

	isp_ycontrast_ctrl_get_ycontrast_attr(ViPipe, &ycontrast_attr);

	isp_ini_fill_section("ycur");
	isp_ini_fill_value("ycur:reg_ycur_enable", (CVI_U8)ycontrast_attr->Enable);
	isp_ini_fill_value("ycur:reg_ycur_max", 256);
	isp_ini_fill_value("ycur:reg_ycur_mode", 0);
	isp_ini_fill_value("ycur:reg_ycur_contrast_ctrl_l", 128);
	isp_ini_fill_value("ycur:reg_ycur_contrast_ctrl_r", 128);
	isp_ini_fill_value("ycur:reg_ycur_brightness_ctrl", 128);

	isp_ini_fill_lut("ycur:reg_ycur_lut", runtime->ycontrast_param_out.au8YCurve_Lut, 64);

	return ret;
}

