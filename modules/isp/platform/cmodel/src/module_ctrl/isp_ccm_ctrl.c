
#include "isp_module_ctrl_ini.h"

CVI_S32 isp_ccm_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;

	struct isp_ccm_ctrl_runtime *runtime = _get_ccm_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_CCM_ATTR_S *ccm_attr = NULL;

	isp_ccm_ctrl_get_ccm_attr(ViPipe, &ccm_attr);

	isp_ini_fill_section("ccm");
	isp_ini_fill_value("ccm:reg_ccm_enable", (CVI_U8)runtime->ccm_attr.Enable);
	isp_ini_fill_value("ccm:reg_ccm_overexp_str", runtime->ccm_attr.CCMOverStr);
	isp_ini_fill_value("ccm:reg_ccm_overexp_thr", runtime->ccm_attr.CCMOverThr);

	isp_ini_fill_value("ccm:reg_ccm_00", runtime->ccm_attr.stManual.CCM[0]);
	isp_ini_fill_value("ccm:reg_ccm_01", runtime->ccm_attr.stManual.CCM[1]);
	isp_ini_fill_value("ccm:reg_ccm_02", runtime->ccm_attr.stManual.CCM[2]);
	isp_ini_fill_value("ccm:reg_ccm_10", runtime->ccm_attr.stManual.CCM[3]);
	isp_ini_fill_value("ccm:reg_ccm_11", runtime->ccm_attr.stManual.CCM[4]);
	isp_ini_fill_value("ccm:reg_ccm_12", runtime->ccm_attr.stManual.CCM[5]);
	isp_ini_fill_value("ccm:reg_ccm_20", runtime->ccm_attr.stManual.CCM[6]);
	isp_ini_fill_value("ccm:reg_ccm_21", runtime->ccm_attr.stManual.CCM[7]);
	isp_ini_fill_value("ccm:reg_ccm_22", runtime->ccm_attr.stManual.CCM[8]);

	/* sync from cmodel, may not use */
	isp_ini_fill_value("ccm:reg_ccm_sw_enable", 0);
	isp_ini_fill_value("ccm:reg_ccm_sw_saturation", 128);

	return ret;
}

