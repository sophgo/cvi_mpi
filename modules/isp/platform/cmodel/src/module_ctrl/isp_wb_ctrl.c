
#include "isp_module_ctrl_ini.h"

CVI_S32 isp_wb_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_wb_ctrl_runtime *runtime = _get_wb_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_COLOR_TONE_ATTR_S *wb_colortone_attr = NULL;

	isp_wb_ctrl_get_wb_colortone_attr(ViPipe, &wb_colortone_attr);

	isp_ini_fill_section("wbg0");
	isp_ini_fill_value("wbg0:reg_wbg_enable", 1);
	isp_ini_fill_value("wbg0:reg_wbg_raw_depth", 12);
	isp_ini_fill_value("wbg0:reg_wbg_rgain", runtime->wb_attr.u16Rgain);
	isp_ini_fill_value("wbg0:reg_wbg_ggain", runtime->wb_attr.u16Grgain);
	isp_ini_fill_value("wbg0:reg_wbg_bgain", runtime->wb_attr.u16Bgain);

	return ret;
}

