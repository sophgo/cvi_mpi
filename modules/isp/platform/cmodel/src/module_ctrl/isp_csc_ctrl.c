
#include "isp_module_ctrl_ini.h"

CVI_S32 isp_csc_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_csc_ctrl_runtime *runtime = _get_csc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_CSC_ATTR_S *csc_attr = NULL;

	isp_csc_ctrl_get_csc_attr(ViPipe, &csc_attr);

	isp_ini_fill_section("csc");
	isp_ini_fill_value("csc:reg_csc_enable", (CVI_U8)csc_attr->Enable);
	isp_ini_fill_value("csc:reg_coeff_00", runtime->csc_param_out.s16cscCoef[0]);
	isp_ini_fill_value("csc:reg_coeff_01", runtime->csc_param_out.s16cscCoef[1]);
	isp_ini_fill_value("csc:reg_coeff_02", runtime->csc_param_out.s16cscCoef[2]);
	isp_ini_fill_value("csc:reg_coeff_10", runtime->csc_param_out.s16cscCoef[3]);
	isp_ini_fill_value("csc:reg_coeff_11", runtime->csc_param_out.s16cscCoef[4]);
	isp_ini_fill_value("csc:reg_coeff_12", runtime->csc_param_out.s16cscCoef[5]);
	isp_ini_fill_value("csc:reg_coeff_20", runtime->csc_param_out.s16cscCoef[6]);
	isp_ini_fill_value("csc:reg_coeff_21", runtime->csc_param_out.s16cscCoef[7]);
	isp_ini_fill_value("csc:reg_coeff_22", runtime->csc_param_out.s16cscCoef[8]);

	isp_ini_fill_value("csc:reg_offset_0", runtime->csc_param_out.s16cscOffset[0]);
	isp_ini_fill_value("csc:reg_offset_1", runtime->csc_param_out.s16cscOffset[1]);
	isp_ini_fill_value("csc:reg_offset_2", runtime->csc_param_out.s16cscOffset[2]);

	return ret;
}

