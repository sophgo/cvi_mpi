
#include "isp_module_ctrl_ini.h"

#define AE_STS_DIV_MGC		4194304
#define AE_STS_DIV_WIDTH	(13)
#define AE_STS_DIV_MAX		((1 << AE_STS_DIV_WIDTH) - 1)

CVI_S32 isp_sts_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	/* ========================================================================== */
	/* ae0 */
	/* ========================================================================== */
	ISP_AE_STATISTICS_CFG_S *ae_attr = &(pstIspCtx->stsCfgInfo.stAECfg);
	CVI_U16 u16W, u16H;
	CVI_U32 ae_sts_div;
	CVI_U32 sts_div_temp;

	ae_sts_div = 0;

	CVI_U16 ae_offsetx, ae_offsety, ae_width, ae_height;

	if (ae_attr->stCrop[0].bEnable) {
		u16W = pstIspCtx->stSysRect.u32Width - ae_attr->stCrop[0].u16X;
		u16H = pstIspCtx->stSysRect.u32Height - ae_attr->stCrop[0].u16Y;
		u16W = MIN(ae_attr->stCrop[0].u16W, u16W);
		u16H = MIN(ae_attr->stCrop[0].u16H, u16H);
		ae_offsetx = ((ae_attr->stCrop[0].u16X >> 1) << 1);
		ae_offsety = ((ae_attr->stCrop[0].u16Y >> 1) << 1);
		ae_width = (((u16W / AE_ZONE_COLUMN) >> 1) << 1);
		ae_height = (((u16H / AE_ZONE_ROW) >> 1) << 1);
	} else {
		ae_offsetx = 0;
		ae_offsety = 0;
		ae_width = (((pstIspCtx->stSysRect.u32Width / AE_ZONE_COLUMN) >> 1) << 1);
		ae_height = (((pstIspCtx->stSysRect.u32Height / AE_ZONE_ROW) >> 1) << 1);
	}

	sts_div_temp = AE_STS_DIV_MGC / (ae_width * ae_height);
	if (sts_div_temp > AE_STS_DIV_MAX) {
		CVI_U32 temp = sts_div_temp >> AE_STS_DIV_WIDTH;

		while (temp) {
			temp >>= 1;
		}
		/* simplified: just clamp */
		ae_sts_div = AE_STS_DIV_MAX;
	} else {
		ae_sts_div = sts_div_temp;
	}

	isp_ini_fill_section("ae0");
	isp_ini_fill_value("ae0:reg_sts_ae0_offsetx", ae_offsetx);
	isp_ini_fill_value("ae0:reg_sts_ae0_offsety", ae_offsety);
	/* vi_tun_cfg: numx, ini: reg_sts_ae0_numxm1 (value = N-1) */
	isp_ini_fill_value("ae0:reg_sts_ae0_numxm1", (CVI_U8)(AE_ZONE_COLUMN - 1));
	/* vi_tun_cfg: numy, ini: reg_sts_ae0_numym1 (value = N-1) */
	isp_ini_fill_value("ae0:reg_sts_ae0_numym1", (CVI_U8)(AE_ZONE_ROW - 1));
	isp_ini_fill_value("ae0:reg_sts_ae0_width", ae_width);
	isp_ini_fill_value("ae0:reg_sts_ae0_height", ae_height);
	isp_ini_fill_value("ae0:reg_sts_ae0_sts_div", ae_sts_div);
	isp_ini_fill_value("ae0:reg_ae_algo_enable", (CVI_U8)ae_attr->fast2A_ena);
	isp_ini_fill_value("ae0:reg_ae_overexp_thr", ae_attr->over_exp_thr);

	/* sync from cmodel, may costdown in phobos3 */
	isp_ini_fill_value("ae0:reg_sts_ae0_hist_enable", 1);
	isp_ini_fill_value("ae0:reg_sts_awb_enable", 1);
	isp_ini_fill_value("ae0:reg_ae_sw_enable", 0);
	isp_ini_fill_value("ae0:reg_ae_hist_low", 0);
	isp_ini_fill_value("ae0:reg_ae_hist_high", 0);
	isp_ini_fill_value("ae0:reg_ae_awb_top", 0);
	isp_ini_fill_value("ae0:reg_ae_awb_bot", 0);
	isp_ini_fill_value("ae0:reg_ae_num_gapline", 0);

	/* face 0~3 */
	for (CVI_U32 i = 0; i < 4; i++) {
		char entry[64];

		snprintf(entry, sizeof(entry), "ae0:reg_ae_face%u_enable", i);
		isp_ini_fill_value(entry, 0);
		snprintf(entry, sizeof(entry), "ae0:reg_ae_face%u_offset_x", i);
		isp_ini_fill_value(entry, 0);
		snprintf(entry, sizeof(entry), "ae0:reg_ae_face%u_offset_y", i);
		isp_ini_fill_value(entry, 0);
		snprintf(entry, sizeof(entry), "ae0:reg_ae_face%u_size_minus1_x", i);
		isp_ini_fill_value(entry, 0);
		snprintf(entry, sizeof(entry), "ae0:reg_ae_face%u_size_minus1_y", i);
		isp_ini_fill_value(entry, 0);
		snprintf(entry, sizeof(entry), "ae0:reg_ae_face%u_sts_div", i);
		isp_ini_fill_value(entry, 1024);
	}

	/* AE zone weights 00~31 */
	for (CVI_U32 i = 0; i < 32; i++) {
		char entry[64];

		snprintf(entry, sizeof(entry), "ae0:reg_ae_wgt_%02u", i);
		isp_ini_fill_value(entry, 286331153);
	}

	/* BLC IR channel */
	isp_ini_fill_value("ae0:reg_blc_offset_ir", 128);
	isp_ini_fill_value("ae0:reg_blc_gain_ir", 1024);

	/* ========================================================================== */
	/* af */
	/* ========================================================================== */
	ISP_AF_CFG_S *focus_cfg = &(pstIspCtx->stsCfgInfo.stFocusCfg.stConfig);
	ISP_FOCUS_STATISTICS_CFG_S *focus_sts = &(pstIspCtx->stsCfgInfo.stFocusCfg);

	CVI_S16 af_offsetx, af_offsety, af_block_width, af_block_height;

	if (focus_cfg->stCrop.bEnable) {
		af_offsetx = focus_cfg->stCrop.u16X;
		af_offsety = focus_cfg->stCrop.u16Y;
		af_block_width = ((focus_cfg->stCrop.u16W / AF_ZONE_COLUMN) >> 1) << 1;
		af_block_height = ((focus_cfg->stCrop.u16H / AF_ZONE_ROW) >> 1) << 1;
	} else {
		af_offsetx = AF_XOFFSET_MIN;
		af_offsety = AF_YOFFSET_MIN;
		af_block_width = ((pstIspCtx->stSysRect.u32Width - (AF_XOFFSET_MIN << 1)) / AF_ZONE_COLUMN) >> 1 << 1;
		af_block_height = ((pstIspCtx->stSysRect.u32Height - (AF_YOFFSET_MIN << 1)) / AF_ZONE_ROW) >> 1 << 1;
	}

	CVI_S8 lowpassSignFactor = 1, horizon0SignFactor = 1, horizon1SignFactor = 1, verticalSignFactor = 1;

#define SIGN_FACTOR_CHECK(firstFilterCoeff, signFactor) \
	(signFactor = (firstFilterCoeff < 0) ? -1 : 1)

	SIGN_FACTOR_CHECK(focus_sts->stConfig.s8HVFltLpCoeff[0], lowpassSignFactor);
	SIGN_FACTOR_CHECK(focus_sts->stHParam_FIR0.s8HFltHpCoeff[0], horizon0SignFactor);
	SIGN_FACTOR_CHECK(focus_sts->stHParam_FIR1.s8HFltHpCoeff[0], horizon1SignFactor);
	SIGN_FACTOR_CHECK(focus_sts->stVParam_FIR.s8VFltHpCoeff[0], verticalSignFactor);

	isp_ini_fill_section("af");
	isp_ini_fill_value("af:reg_af_enable", (CVI_U8)focus_cfg->bEnable);
	isp_ini_fill_value("af:reg_af_dpc_enable", (CVI_U8)focus_cfg->stPreFltCfg.PreFltEn);

	/* vi_tun_cfg: offsetx, ini: reg_af_offset_x */
	isp_ini_fill_value("af:reg_af_offset_x", af_offsetx);
	/* vi_tun_cfg: offsety, ini: reg_af_offset_y */
	isp_ini_fill_value("af:reg_af_offset_y", af_offsety);

	isp_ini_fill_value("af:reg_af_block_width", af_block_width);
	isp_ini_fill_value("af:reg_af_block_height", af_block_height);

	/* vi_tun_cfg: block_numx, ini: reg_af_block_num_x */
	isp_ini_fill_value("af:reg_af_block_num_x", (CVI_U8)AF_ZONE_COLUMN);
	/* vi_tun_cfg: block_numy, ini: reg_af_block_num_y */
	isp_ini_fill_value("af:reg_af_block_num_y", (CVI_U8)AF_ZONE_ROW);

	/* vi_tun_cfg: u8HFltShift, ini: reg_af_hor_low_pass_value_shift */
	isp_ini_fill_value("af:reg_af_hor_low_pass_value_shift", focus_cfg->u8HFltShift);

	/* vi_tun_cfg: H0FltCoring, ini: reg_af_corning_offset_horizontal_0 */
	isp_ini_fill_value("af:reg_af_corning_offset_horizontal_0", focus_cfg->H0FltCoring);
	/* vi_tun_cfg: H1FltCoring, ini: reg_af_corning_offset_horizontal_1 */
	isp_ini_fill_value("af:reg_af_corning_offset_horizontal_1", focus_cfg->H1FltCoring);
	/* vi_tun_cfg: V0FltCoring, ini: reg_af_corning_offset_vertical */
	isp_ini_fill_value("af:reg_af_corning_offset_vertical", focus_cfg->V0FltCoring);

	/* vi_tun_cfg: u16HighLumaTh, ini: reg_af_high_y_thre */
	isp_ini_fill_value("af:reg_af_high_y_thre", focus_cfg->u16HighLumaTh);

	/* vi_tun_cfg: s8HVFltLpCoeff[N], ini: reg_af_low_pass_horizon_N */
	for (CVI_U32 i = 0; i < FIR_H_GAIN_NUM; i++) {
		char entry[64];

		snprintf(entry, sizeof(entry), "af:reg_af_low_pass_horizon_%d", i);
		isp_ini_fill_value(entry, (CVI_S8)(focus_cfg->s8HVFltLpCoeff[i] * lowpassSignFactor));
	}
	/* vi_tun_cfg: stHParam_FIR0.s8HFltHpCoeff[N], ini: reg_af_high_pass_horizon_0_N */
	for (CVI_U32 i = 0; i < FIR_H_GAIN_NUM; i++) {
		char entry[64];

		snprintf(entry, sizeof(entry), "af:reg_af_high_pass_horizon_0_%d", i);
		isp_ini_fill_value(entry, (CVI_S8)(focus_sts->stHParam_FIR0.s8HFltHpCoeff[i] * horizon0SignFactor));
		snprintf(entry, sizeof(entry), "af:reg_af_high_pass_horizon_1_%d", i);
		isp_ini_fill_value(entry, (CVI_S8)(focus_sts->stHParam_FIR1.s8HFltHpCoeff[i] * horizon1SignFactor));
	}
	/* vi_tun_cfg: stVParam_FIR.s8VFltHpCoeff[N], ini: reg_af_high_pass_vertical_0_N */
	for (CVI_U32 i = 0; i < FIR_V_GAIN_NUM; i++) {
		char entry[64];

		snprintf(entry, sizeof(entry), "af:reg_af_high_pass_vertical_0_%d", i);
		isp_ini_fill_value(entry, (CVI_S8)(focus_sts->stVParam_FIR.s8VFltHpCoeff[i] * verticalSignFactor));
	}

	isp_ini_fill_value("af:reg_af_th_low", focus_cfg->u8ThLow);
	isp_ini_fill_value("af:reg_af_th_high", focus_cfg->u8ThHigh);
	isp_ini_fill_value("af:reg_af_gain_low", focus_cfg->u8GainLow);
	isp_ini_fill_value("af:reg_af_gain_high", focus_cfg->u8GainHigh);
	isp_ini_fill_value("af:reg_af_slop_low", focus_cfg->u8SlopLow);
	isp_ini_fill_value("af:reg_af_slop_high", focus_cfg->u8SlopHigh);

	isp_ini_fill_value("af:reg_af_square_enable", (CVI_U8)1);
	isp_ini_fill_value("af:reg_af_outshift", (CVI_U8)0);

	isp_ini_fill_value("af:reg_af_num_gapline", (CVI_U8)0);

	return ret;
}
