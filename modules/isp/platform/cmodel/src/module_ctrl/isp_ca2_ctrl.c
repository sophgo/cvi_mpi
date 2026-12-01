
#include "isp_module_ctrl_ini.h"

CVI_S32 isp_ca2_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;

	struct isp_ca2_ctrl_runtime *runtime = _get_ca2_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_CA2_ATTR_S *ca2_attr = NULL;

	isp_ca2_ctrl_get_ca2_attr(ViPipe, &ca2_attr);

	isp_ini_fill_section("ca_lite");
	isp_ini_fill_value("ca_lite:reg_ca_lite_enable", (CVI_U8)ca2_attr->Enable);
	isp_ini_fill_value("ca_lite:reg_ca_lite_lut_in_0", runtime->ca2_attr.Ca2In[0]);
	isp_ini_fill_value("ca_lite:reg_ca_lite_lut_in_1", runtime->ca2_attr.Ca2In[1]);
	isp_ini_fill_value("ca_lite:reg_ca_lite_lut_in_2", runtime->ca2_attr.Ca2In[2]);
	isp_ini_fill_value("ca_lite:reg_ca_lite_lut_in_3", runtime->ca2_attr.Ca2In[3]);
	isp_ini_fill_value("ca_lite:reg_ca_lite_lut_in_4", runtime->ca2_attr.Ca2In[4]);
	isp_ini_fill_value("ca_lite:reg_ca_lite_lut_in_5", runtime->ca2_attr.Ca2In[5]);
	isp_ini_fill_value("ca_lite:reg_ca_lite_lut_out_0", runtime->ca2_attr.Ca2Out[0]);
	isp_ini_fill_value("ca_lite:reg_ca_lite_lut_out_1", runtime->ca2_attr.Ca2Out[1]);
	isp_ini_fill_value("ca_lite:reg_ca_lite_lut_out_2", runtime->ca2_attr.Ca2Out[2]);
	isp_ini_fill_value("ca_lite:reg_ca_lite_lut_out_3", runtime->ca2_attr.Ca2Out[3]);
	isp_ini_fill_value("ca_lite:reg_ca_lite_lut_out_4", runtime->ca2_attr.Ca2Out[4]);
	isp_ini_fill_value("ca_lite:reg_ca_lite_lut_out_5", runtime->ca2_attr.Ca2Out[5]);
	isp_ini_fill_value("ca_lite:reg_ca_lite_lut_slp_0", runtime->ca2_param_out.Ca2Slope[0]);
	isp_ini_fill_value("ca_lite:reg_ca_lite_lut_slp_1", runtime->ca2_param_out.Ca2Slope[1]);
	isp_ini_fill_value("ca_lite:reg_ca_lite_lut_slp_2", runtime->ca2_param_out.Ca2Slope[2]);
	isp_ini_fill_value("ca_lite:reg_ca_lite_lut_slp_3", runtime->ca2_param_out.Ca2Slope[3]);
	isp_ini_fill_value("ca_lite:reg_ca_lite_lut_slp_4", runtime->ca2_param_out.Ca2Slope[4]);

	return ret;
}
