
#include "isp_module_ctrl_ini.h"

CVI_S32 isp_blc_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_U32 ret = CVI_SUCCESS;
	struct isp_blc_ctrl_runtime *runtime = _get_blc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct isp_blc_attr *blc_fe_attr = runtime->post_blc_attr;
	const ISP_BLACK_LEVEL_ATTR_S *blc_attr = NULL;

	isp_blc_ctrl_get_black_level_attr(ViPipe, &blc_attr);

	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	bool is_wdr_mode = IS_2to1_WDR_MODE(pstIspCtx->u8SnsWDRMode);
	UNUSED(is_wdr_mode);

	// blc (local BLC / LBLC)
	const ISP_LOCAL_BLACK_LEVEL_ATTR_S *lblc_attr = NULL;

	isp_blc_ctrl_get_local_black_level_attr(ViPipe, &lblc_attr);

	isp_ini_fill_section("blc");
	isp_ini_fill_value("blc:reg_lbc_enable", (CVI_U8)lblc_attr->LblcEnable);
	isp_ini_fill_value("blc:reg_ob_enable", (CVI_U8)blc_attr->Enable);
	isp_ini_fill_value("blc:reg_ob_r", blc_fe_attr[0].OffsetR);
	isp_ini_fill_value("blc:reg_ob_gr", blc_fe_attr[0].OffsetGr);
	isp_ini_fill_value("blc:reg_ob_gb", blc_fe_attr[0].OffsetGb);
	isp_ini_fill_value("blc:reg_ob_b", blc_fe_attr[0].OffsetB);
	isp_ini_fill_value("blc:reg_comp_level", runtime->lblc_comp_level);
	isp_ini_fill_value("blc:reg_x_span", 5);

	// lsc
	isp_ini_fill_section("lsc0");

	isp_ini_fill_value("lsc0:reg_blc_offset_r", blc_fe_attr[0].OffsetR);
	isp_ini_fill_value("lsc0:reg_blc_offset_gr", blc_fe_attr[0].OffsetGr);
	isp_ini_fill_value("lsc0:reg_blc_offset_gb", blc_fe_attr[0].OffsetGb);
	isp_ini_fill_value("lsc0:reg_blc_offset_b", blc_fe_attr[0].OffsetB);

	// ae
	isp_ini_fill_section("ae0");
	isp_ini_fill_value("ae0:reg_blc_enable", 1);

	isp_ini_fill_value("ae0:reg_blc_offset_r", blc_fe_attr[0].OffsetR);
	isp_ini_fill_value("ae0:reg_blc_offset_gr", blc_fe_attr[0].OffsetGr);
	isp_ini_fill_value("ae0:reg_blc_offset_gb", blc_fe_attr[0].OffsetGb);
	isp_ini_fill_value("ae0:reg_blc_offset_b", blc_fe_attr[0].OffsetB);

	isp_ini_fill_value("ae0:reg_blc_gain_r", blc_fe_attr[0].DgainR);
	isp_ini_fill_value("ae0:reg_blc_gain_gr", blc_fe_attr[0].DgainGr);
	isp_ini_fill_value("ae0:reg_blc_gain_gb", blc_fe_attr[0].DgainGb);
	isp_ini_fill_value("ae0:reg_blc_gain_b", blc_fe_attr[0].DgainB);

	// wbg
	isp_ini_fill_section("wbg0");
	isp_ini_fill_value("wbg0:reg_blc_enable", (CVI_U8)blc_attr->Enable);

	isp_ini_fill_value("wbg0:reg_blc_offset_r", blc_fe_attr[0].OffsetR);
	isp_ini_fill_value("wbg0:reg_blc_offset_gr", blc_fe_attr[0].OffsetGr);
	isp_ini_fill_value("wbg0:reg_blc_offset_gb", blc_fe_attr[0].OffsetGb);
	isp_ini_fill_value("wbg0:reg_blc_offset_b", blc_fe_attr[0].OffsetB);

	isp_ini_fill_value("wbg0:reg_blc_gain_r", blc_fe_attr[0].DgainR);
	isp_ini_fill_value("wbg0:reg_blc_gain_gr", blc_fe_attr[0].DgainGr);
	isp_ini_fill_value("wbg0:reg_blc_gain_gb", blc_fe_attr[0].DgainGb);
	isp_ini_fill_value("wbg0:reg_blc_gain_b", blc_fe_attr[0].DgainB);

	isp_ini_fill_value("wbg0:reg_blc_normgain_r", blc_fe_attr[0].NgainR);
	isp_ini_fill_value("wbg0:reg_blc_normgain_gr", blc_fe_attr[0].NgainGr);
	isp_ini_fill_value("wbg0:reg_blc_normgain_gb", blc_fe_attr[0].NgainGb);
	isp_ini_fill_value("wbg0:reg_blc_normgain_b", blc_fe_attr[0].NgainB);

	isp_ini_fill_value("wbg0:reg_blc_2ndoffset_r", blc_fe_attr[0].OffsetR2);
	isp_ini_fill_value("wbg0:reg_blc_2ndoffset_gr", blc_fe_attr[0].OffsetGr2);
	isp_ini_fill_value("wbg0:reg_blc_2ndoffset_gb", blc_fe_attr[0].OffsetGb2);
	isp_ini_fill_value("wbg0:reg_blc_2ndoffset_b", blc_fe_attr[0].OffsetB2);

	// af
	isp_ini_fill_section("af");
	isp_ini_fill_value("af:reg_blc_enable", 1);

	isp_ini_fill_value("af:reg_blc_offset_r", blc_fe_attr[0].OffsetR);
	isp_ini_fill_value("af:reg_blc_offset_gr", blc_fe_attr[0].OffsetGr);
	isp_ini_fill_value("af:reg_blc_offset_gb", blc_fe_attr[0].OffsetGb);
	isp_ini_fill_value("af:reg_blc_offset_b", blc_fe_attr[0].OffsetB);

	isp_ini_fill_value("af:reg_blc_gain_r", blc_fe_attr[0].DgainR);
	isp_ini_fill_value("af:reg_blc_gain_gr", blc_fe_attr[0].DgainGr);
	isp_ini_fill_value("af:reg_blc_gain_gb", blc_fe_attr[0].DgainGb);
	isp_ini_fill_value("af:reg_blc_gain_b", blc_fe_attr[0].DgainB);

	// lscr
	isp_ini_fill_section("lscr");
	isp_ini_fill_value("lscr:reg_blc_enable", 0);

	isp_ini_fill_value("lscr:reg_blc_offset_r", blc_fe_attr[0].OffsetR);
	isp_ini_fill_value("lscr:reg_blc_offset_gr", blc_fe_attr[0].OffsetGr);
	isp_ini_fill_value("lscr:reg_blc_offset_gb", blc_fe_attr[0].OffsetGb);
	isp_ini_fill_value("lscr:reg_blc_offset_b", blc_fe_attr[0].OffsetB);


	return ret;
}

