
#include "isp_module_ctrl_ini.h"

CVI_S32 isp_cnr_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_cnr_ctrl_runtime *runtime = _get_cnr_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	ISP_CTX_S *pstIspCtx = NULL;
	const ISP_CNR_ATTR_S *cnr_attr = NULL;
	const ISP_CNR_FILTER_ATTR_S *cnr_filter_attr = NULL;

	isp_cnr_ctrl_get_cnr_attr(ViPipe, &cnr_attr);
	isp_cnr_ctrl_get_cnr_filter_attr(ViPipe, &cnr_filter_attr);
	ISP_GET_CTX(ViPipe, pstIspCtx);

	CVI_U16 SrcImgH = pstIspCtx->stSysRect.u32Width / 2;
	CVI_U16 SrcImgV = pstIspCtx->stSysRect.u32Height;
	CVI_U16 SubImgH = SrcImgH / (4 * (1 << cnr_attr->SubImgSclFactor));
	CVI_U16 SubImgV = SrcImgV / (4 * (1 << cnr_attr->SubImgSclFactor));
	CVI_U16 SubImgSclFactorH = 65536 / (4 * (1 << cnr_attr->SubImgSclFactor));
	CVI_U16 SubImgSclFactorV = 65536 / (4 * (1 << cnr_attr->SubImgSclFactor));

	isp_ini_fill_section("cnr");
	isp_ini_fill_value("cnr:reg_cnr_chra_en", (CVI_U8)cnr_attr->CnrEnable);
	isp_ini_fill_value("cnr:reg_cnr_cmf_en", (CVI_U8)cnr_attr->MedianFltEnable);
	isp_ini_fill_value("cnr:reg_cnr_enable", (CVI_U8)cnr_attr->Enable);
	isp_ini_fill_value("cnr:reg_cnr_chra_sat_outbld_en", (CVI_U8)cnr_attr->CnrSatBldEnable);
	isp_ini_fill_value("cnr:reg_cnr_subim_outsel", (CVI_U8)cnr_attr->SubSclSel);
	isp_ini_fill_value("cnr:reg_cnr_chra_dbgmode", (CVI_U8)cnr_attr->CnrDebugMode);
	isp_ini_fill_value("cnr:reg_cnr_m_chra_bypass", (CVI_U8)cnr_attr->CnrBypass1);
	isp_ini_fill_value("cnr:reg_cnr_chra_in_bypass", (CVI_U8)cnr_attr->CnrBypass2);
	isp_ini_fill_value("cnr:reg_cnr_lca_enable", 0);
	isp_ini_fill_value("cnr:reg_cnr_lca_src_img_size_h", SrcImgH);
	isp_ini_fill_value("cnr:reg_cnr_lca_src_img_size_v", SrcImgV);
	isp_ini_fill_value("cnr:reg_cnr_lca_sub_img_size_h", SubImgH);
	isp_ini_fill_value("cnr:reg_cnr_lca_sub_img_size_v", SubImgV);
	isp_ini_fill_value("cnr:reg_cnr_lca_h_sfact", SubImgSclFactorH);
	isp_ini_fill_value("cnr:reg_cnr_lca_v_sfact", SubImgSclFactorV);
	isp_ini_fill_value("cnr:reg_cnr_lca_h_sfact_init_ofs", (CVI_S16)-32768);
	isp_ini_fill_value("cnr:reg_cnr_lca_v_sfact_init_ofs", (CVI_S16)-32768);
	isp_ini_fill_value("cnr:reg_cnr_lca_hv_filtmode", (CVI_U8)0);
	isp_ini_fill_value("cnr:reg_cnr_lca_hv_coef", (CVI_U8)32);
	isp_ini_fill_value("cnr:reg_upscl_h_sfact", (CVI_U16)16384);
	isp_ini_fill_value("cnr:reg_upscl_v_sfact", (CVI_U16)16384);
	isp_ini_fill_value("cnr:reg_upscl_h_sfact_init_ofs", (CVI_S16)-32768);
	isp_ini_fill_value("cnr:reg_upscl_v_sfact_init_ofs", (CVI_S16)-32768);
	isp_ini_fill_value("cnr:reg_upscl_hv_filtmode", (CVI_U8)0);
	isp_ini_fill_value("cnr:reg_upscl_hv_coef", (CVI_U8)32);

	isp_ini_fill_value("cnr:reg_cnr_cmf_ksize", runtime->cnr_attr.MedianFltKsize);
	isp_ini_fill_lut("cnr:reg_cnr_chra_out_wt_lut", runtime->cnr_attr.CnrByMotion, CNR_MOTION_LUT_NUM);
	isp_ini_fill_value("cnr:reg_cnr_chra_refy_wt", runtime->cnr_attr.CnrRefYStr);
	isp_ini_fill_value("cnr:reg_cnr_chra_refc_wt", runtime->cnr_attr.CnrRefUVStr);
	isp_ini_fill_value("cnr:reg_cnr_chra_y_rng", runtime->cnr_attr.CnrYRange);
	isp_ini_fill_value("cnr:reg_cnr_chra_y_th", runtime->cnr_attr.CnrYThr);
	isp_ini_fill_value("cnr:reg_cnr_chra_y_wtprc", runtime->cnr_attr.CnrYPrcStr);
	isp_ini_fill_value("cnr:reg_cnr_chra_y_wts", runtime->cnr_attr.CnrYStrH);
	isp_ini_fill_value("cnr:reg_cnr_chra_y_wte", runtime->cnr_attr.CnrYStrT);
	isp_ini_fill_value("cnr:reg_cnr_chra_uv_rng", runtime->cnr_attr.CnrUVRange);
	isp_ini_fill_value("cnr:reg_cnr_chra_uv_th", runtime->cnr_attr.CnrUVThr);
	isp_ini_fill_value("cnr:reg_cnr_chra_uv_wtprc", runtime->cnr_attr.CnrUVPrcStr);
	isp_ini_fill_value("cnr:reg_cnr_chra_uv_wts", runtime->cnr_attr.CnrUVStrH);
	isp_ini_fill_value("cnr:reg_cnr_chra_uv_wte", runtime->cnr_attr.CnrUVStrT);
	isp_ini_fill_value("cnr:reg_cnr_chra_sat_rng", runtime->cnr_attr.CnrSatRange);
	isp_ini_fill_value("cnr:reg_cnr_chra_sat_th", runtime->cnr_attr.CnrSatPrtThr);
	isp_ini_fill_value("cnr:reg_cnr_chra_sat_wtprc", runtime->cnr_attr.CnrSatPrcStr);
	isp_ini_fill_value("cnr:reg_cnr_chra_sat_wts", runtime->cnr_attr.CnrSatStrH);
	isp_ini_fill_value("cnr:reg_cnr_chra_sat_wte", runtime->cnr_attr.CnrSatStrT);
	isp_ini_fill_value("cnr:reg_cnr_chra_sat_outbld_coring", runtime->cnr_attr.CnrSatBldCoring);

	isp_ini_fill_value("cnr:reg_cnr_ife2_filter_en", (CVI_U8)cnr_filter_attr->SubImgNrEnable);
	isp_ini_fill_value("cnr:reg_cnr_ife2_yftr_en", (CVI_U8)cnr_filter_attr->YNrEnable);
	isp_ini_fill_value("cnr:reg_cnr_ife2_egd_en", (CVI_U8)cnr_filter_attr->EdgeDebugEnable);
	isp_ini_fill_value("cnr:reg_cnr_ife2_rc_en", (CVI_U8)cnr_filter_attr->RefCenterDebugEnable);
	isp_ini_fill_value("cnr:reg_cnr_ife2_fsize_sel", runtime->cnr_filter_attr.SubImgNrFltKsize);
	isp_ini_fill_value("cnr:reg_cnr_ife2_ed_pn_th", runtime->cnr_filter_attr.SubImgNrEdgeDirPN);
	isp_ini_fill_value("cnr:reg_cnr_ife2_ed_hv_th", runtime->cnr_filter_attr.SubImgNrEdgeDirHV);
	isp_ini_fill_value("cnr:reg_cnr_ife2_eksize_sel", runtime->cnr_filter_attr.SubImgNrEdgeKsize);
	isp_ini_fill_value("cnr:reg_cnr_ife2_y_cwt", runtime->cnr_filter_attr.SubImgNrYCRef);
	isp_ini_fill_value("cnr:reg_cnr_ife2_uv_cwt", runtime->cnr_filter_attr.SubImgNrUVCRef);
	isp_ini_fill_value("cnr:reg_cnr_ife2_y_outl_th", runtime->cnr_filter_attr.OutierThY);
	isp_ini_fill_value("cnr:reg_cnr_ife2_uv_outl_th", runtime->cnr_filter_attr.OutierThUV);
	isp_ini_fill_value("cnr:reg_cnr_ife2_y_outl_dth", runtime->cnr_filter_attr.YOutierDifTh);
	isp_ini_fill_value("cnr:reg_cnr_ife2_u_outl_dth", runtime->cnr_filter_attr.UOutierDifTh);
	isp_ini_fill_value("cnr:reg_cnr_ife2_v_outl_dth", runtime->cnr_filter_attr.VOutierDifTh);
	isp_ini_fill_lut("cnr:reg_cnr_ife2_y_rcth", runtime->cnr_filter_attr.SubImgNrRefCThrYDif, CNR_REFCTHR_LUT_NUM);
	isp_ini_fill_lut("cnr:reg_cnr_ife2_y_rcwt", runtime->cnr_filter_attr.SubImgNrRefCStrY, CNR_REFCSTR_LUT_NUM);
	isp_ini_fill_lut("cnr:reg_cnr_ife2_uv_rcth", runtime->cnr_filter_attr.SubImgNrRefCThrUVDif, CNR_REFCTHR_LUT_NUM);
	isp_ini_fill_lut("cnr:reg_cnr_ife2_uv_rcwt", runtime->cnr_filter_attr.SubImgNrRefCStrUV, CNR_REFCSTR_LUT_NUM);
	isp_ini_fill_lut("cnr:reg_cnr_ife2_y_fth", runtime->cnr_filter_attr.SubImgNrDirFltThrY, CNR_FLTTHR_LUT_NUM);
	isp_ini_fill_lut("cnr:reg_cnr_ife2_y_fwt", runtime->cnr_filter_attr.SubImgNrDirFltStrY, CNR_FLTSTR_LUT_NUM);
	isp_ini_fill_lut("cnr:reg_cnr_ife2_u_fth", runtime->cnr_filter_attr.SubImgNrDirFltThrU, CNR_FLTTHR_LUT_NUM);
	isp_ini_fill_lut("cnr:reg_cnr_ife2_u_fwt", runtime->cnr_filter_attr.SubImgNrDirFltStrU, CNR_FLTSTR_LUT_NUM);
	isp_ini_fill_lut("cnr:reg_cnr_ife2_v_fth", runtime->cnr_filter_attr.SubImgNrDirFltThrV, CNR_FLTTHR_LUT_NUM);
	isp_ini_fill_lut("cnr:reg_cnr_ife2_v_fwt", runtime->cnr_filter_attr.SubImgNrDirFltStrV, CNR_FLTSTR_LUT_NUM);

	/* sync from cmodel, may costdown in phobos3
	 * missing: reg_cnr_chra_out_wt
	 */

	return ret;
}

