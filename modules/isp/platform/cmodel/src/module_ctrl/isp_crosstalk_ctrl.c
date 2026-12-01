
#include "isp_module_ctrl_ini.h"

CVI_S32 isp_crosstalk_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_crosstalk_ctrl_runtime *runtime = _get_crosstalk_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_CROSSTALK_ATTR_S *crosstalk_attr = NULL;

	isp_crosstalk_ctrl_get_crosstalk_attr(ViPipe, &crosstalk_attr);

	isp_ini_fill_section("dpc");
	isp_ini_fill_value("dpc:reg_ge_enable", (CVI_U8)crosstalk_attr->Enable);
	isp_ini_fill_value("dpc:reg_ge_strength", runtime->crosstalk_attr.Strength);
	isp_ini_fill_value("dpc:reg_ge_combineweight", 4);
	isp_ini_fill_value("dpc:reg_ge_thre1", crosstalk_attr->GrGbDiffThreSec[0]);
	isp_ini_fill_value("dpc:reg_ge_thre2", crosstalk_attr->GrGbDiffThreSec[1]);
	isp_ini_fill_value("dpc:reg_ge_thre3", crosstalk_attr->GrGbDiffThreSec[2]);
	isp_ini_fill_value("dpc:reg_ge_thre4", crosstalk_attr->GrGbDiffThreSec[3]);
	isp_ini_fill_value("dpc:reg_ge_thre12", 128);
	isp_ini_fill_value("dpc:reg_ge_thre22", 192);
	isp_ini_fill_value("dpc:reg_ge_thre32", 224);
	isp_ini_fill_value("dpc:reg_ge_thre42", 256);
	isp_ini_fill_value("dpc:reg_ge_thre11", crosstalk_attr->FlatThre[0]);
	isp_ini_fill_value("dpc:reg_ge_thre21", crosstalk_attr->FlatThre[1]);
	isp_ini_fill_value("dpc:reg_ge_thre31", crosstalk_attr->FlatThre[2]);
	isp_ini_fill_value("dpc:reg_ge_thre41", crosstalk_attr->FlatThre[3]);

	/* sync from cmodel, may costdown in phobos3
	 * missing: reg_dpc_outlier_ir_w, reg_spc_bit_num,
	 *          reg_spc_defect_lut, reg_spc_enable
	 */

	return ret;
}

