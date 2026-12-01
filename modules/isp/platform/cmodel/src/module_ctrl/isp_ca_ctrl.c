
#include "isp_module_ctrl_ini.h"

CVI_S32 isp_ca_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ca_ctrl_runtime *runtime = _get_ca_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_CA_ATTR_S *ca_attr = NULL;

	isp_ca_ctrl_get_ca_attr(ViPipe, &ca_attr);

	isp_ini_fill_section("ca");
	isp_ini_fill_value("ca:reg_cacp_enable", (CVI_U8)ca_attr->Enable);
	isp_ini_fill_value("ca:reg_cacp_mode", (CVI_U8)ca_attr->CaCpMode);
	isp_ini_fill_value("ca:reg_cacp_iso_ratio", runtime->ca_attr.ISORatio);
	isp_ini_fill_lut("ca:reg_ca_ca_y_ratio_lut", runtime->ca_attr.YRatioLut, CA_LUT_NUM);
	isp_ini_fill_lut("ca:reg_ca_cp_y_lut", ca_attr->CPLutY, CA_LUT_NUM);
	isp_ini_fill_lut("ca:reg_ca_cp_u_lut", ca_attr->CPLutU, CA_LUT_NUM);
	isp_ini_fill_lut("ca:reg_ca_cp_v_lut", ca_attr->CPLutV, CA_LUT_NUM);

	return ret;
}

