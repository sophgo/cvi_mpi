
#include "isp_module_ctrl_ini.h"

CVI_S32 isp_dci_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_dci_ctrl_runtime *runtime = _get_dci_ctrl_runtime(ViPipe);

	const ISP_DCI_ATTR_S *dci_attr = NULL;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	isp_dci_ctrl_get_dci_attr(ViPipe, &dci_attr);

	isp_ini_fill_section("ldci");
	isp_ini_fill_value("ldci:reg_dci_enable", (CVI_U8)dci_attr->Enable);
	isp_ini_fill_lut("ldci:reg_dci_ygamma_curve", runtime->out_lut, DCI_GAMMA_NODE_NUM);
	isp_ini_fill_value("ldci:reg_dci_histsample_step", (CVI_U8)0);
	isp_ini_fill_value("ldci:reg_dci_roi_enable", (CVI_U8)0);
	isp_ini_fill_value("ldci:reg_dci_roi_start_x", (CVI_U16)0);
	isp_ini_fill_value("ldci:reg_dci_roi_start_y", (CVI_U16)0);
	isp_ini_fill_value("ldci:reg_dci_roi_width", (CVI_U16)255);
	isp_ini_fill_value("ldci:reg_dci_roi_height", (CVI_U16)255);
	return ret;
}

