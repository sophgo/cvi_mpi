
#include "isp_module_ctrl_ini.h"

CVI_S32 isp_dpc_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_dpc_ctrl_runtime *runtime = _get_dpc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_DP_DYNAMIC_ATTR_S *dpc_dynamic_attr = NULL;

	isp_dpc_ctrl_get_dp_dynamic_attr(ViPipe, &dpc_dynamic_attr);

	isp_ini_fill_section("dpc");
	isp_ini_fill_value("dpc:reg_dpc_enable", (CVI_U8)dpc_dynamic_attr->Enable);
	isp_ini_fill_lut("dpc:reg_dpc_outlier_dark_th", runtime->dpc_dynamic_attr.DarkDefectThresh, DP_THR_LUT_NUM);
	isp_ini_fill_lut("dpc:reg_dpc_outlier_brit_th", runtime->dpc_dynamic_attr.BrightDefectThresh, DP_THR_LUT_NUM);
	isp_ini_fill_value("dpc:reg_dpc_outlier_dark_th_ofs", dpc_dynamic_attr->DarkDefectThreshOffset);
	isp_ini_fill_value("dpc:reg_dpc_outlier_brit_th_ofs", dpc_dynamic_attr->BrightDefectThreshOffset);
	isp_ini_fill_value("dpc:reg_dpc_outlier_weight", dpc_dynamic_attr->TransitionWeight);
	//isp_ini_fill_value("dpc:reg_dpc_outlier_ir_w", dpc_dynamic_attr->RgbIrStr);
	isp_ini_fill_value("dpc:reg_dpc_bit_depth", (CVI_U8)12);
	isp_ini_fill_value("dpc:reg_dpc_outlier_cnt1", runtime->dpc_dynamic_attr.DefectCnt1);
	isp_ini_fill_value("dpc:reg_dpc_outlier_cnt2", runtime->dpc_dynamic_attr.DefectCnt2);
	isp_ini_fill_value("dpc:reg_dpc_outlier_adv_mode",  runtime->dpc_dynamic_attr.AdvMode);
	isp_ini_fill_value("dpc:reg_dpc_outlier_avg_mode",  runtime->dpc_dynamic_attr.AvgMode);

	return ret;
}

