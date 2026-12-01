
#include "isp_module_ctrl_ini.h"

CVI_S32 isp_ldci_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ldci_ctrl_runtime *runtime = _get_ldci_ctrl_runtime(ViPipe);

	const ISP_LDCI_ATTR_S *ldci_attr = NULL;
	ISP_CTX_S *pstIspCtx = NULL;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	ISP_GET_CTX(ViPipe, pstIspCtx);
	isp_ldci_ctrl_get_ldci_attr(ViPipe, &ldci_attr);
	CVI_U32 blk_num_v = ldci_attr->BlockNum * pstIspCtx->stSysRect.u32Height / pstIspCtx->stSysRect.u32Width;

	blk_num_v = MINMAX(blk_num_v, 4, 62);

	CVI_U32 blk_width = pstIspCtx->stSysRect.u32Width / ldci_attr->BlockNum;
	CVI_U32 blk_height = pstIspCtx->stSysRect.u32Height / blk_num_v;
	CVI_U32 Reciprocal = (1UL << 27) / (blk_width * blk_height);
	CVI_U32 ReciprocalH = (1UL << 16) / blk_width;
	CVI_U32 ReciprocalV = (1UL << 16) / blk_height;

	blk_width = blk_width / 2 * 2;
	blk_height = blk_height / 2 * 2;


	isp_ini_fill_section("ldci");

	isp_ini_fill_value("ldci:reg_ldci_enable", (CVI_U8)ldci_attr->Enable);
	isp_ini_fill_value("ldci:reg_ldci_blk_num_h", ldci_attr->BlockNum);
	isp_ini_fill_value("ldci:reg_ldci_blk_num_v", blk_num_v);
	isp_ini_fill_value("ldci:reg_ldci_blk_width", blk_width);
	isp_ini_fill_value("ldci:reg_ldci_blk_height", blk_height);
	isp_ini_fill_value("ldci:reg_ldci_Reciprocal", Reciprocal);
	isp_ini_fill_value("ldci:reg_ldci_ReciprocalH", ReciprocalH);
	isp_ini_fill_value("ldci:reg_ldci_ReciprocalV", ReciprocalV);
	isp_ini_fill_lut("ldci:reg_ldci_luma_gain_lut", runtime->ldci_attr.LdciStrength, 9);
	isp_ini_fill_lut("ldci:reg_ldci_diff_gain_lut_l", runtime->ldci_param_out.ldci_diff_gain_lut_l,
					 LDCI_DIFF_GAIN_LUT_L_NUM);
	isp_ini_fill_lut("ldci:reg_ldci_diff_gain_lut_r", runtime->ldci_param_out.ldci_diff_gain_lut_r,
					 LDCI_DIFF_GAIN_LUT_R_NUM);
	isp_ini_fill_value("ldci:reg_ldci_luma_prot_en", (CVI_U8)runtime->ldci_param_out.ldci_luma_prot_en);
	isp_ini_fill_value("ldci:reg_ldci_luma_prot_cw", 1);
	isp_ini_fill_value("ldci:reg_ldci_luma_prot_bw", 4);
	isp_ini_fill_value("ldci:reg_ldci_threshold1", runtime->ldci_attr.LdciThres1);
	isp_ini_fill_lut("ldci:reg_ldci_luma_prot_lut", runtime->ldci_param_out.ldci_luma_prot_lut, LDCI_LUMA_PROT_LUT_NUM);

	/* sync from cmodel, may costdown in phobos3
	 * missing (36): reg_dci_histsample_step_auto, reg_ldci_luma_prot_auto,
	 *   sw_dci_ac_max/min, sw_dci_black, sw_dci_clip_limit, sw_dci_contrast,
	 *   sw_dci_gamma, sw_dci_pmode_enable, sw_dci_pmode_p0_x/y ~ p12_x/y,
	 *   sw_dci_ygamma_mode
	 */

	isp_ini_fill_section("ldci_sw");
	isp_ini_fill_value("ldci_sw:sw_ldci_enable", 0);

	const ISP_DCI_ATTR_S *dci_attr = NULL;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	isp_dci_ctrl_get_dci_attr(ViPipe, &dci_attr);

	isp_ini_fill_section("cmodel_top");
	isp_ini_fill_value("cmodel_top:reg_yuv_ldci_enable", (CVI_U8)(dci_attr->Enable || ldci_attr->Enable));

	return ret;
}

