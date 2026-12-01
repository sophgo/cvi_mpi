/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_ldci_ctrl.c
 * Description:
 *
 */

#include <math.h>
#include "isp_ldci_ctrl.h"
#include "isp_drc_ctrl.h"
#include "cvi_comm_isp.h"
#include "isp_debug.h"
#include "isp_defines.h"
#include "isp_interpolate.h"
#include "isp_ioctl.h"
#include "isp_main_local.h"
#include "isp_mgr_buf.h"
#include "isp_sts_ctrl.h"
#include "isp_tun_buf_ctrl.h"

static CVI_S32 isp_ldci_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_ldci_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_ldci_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_ldci_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_ldci_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl ldci_mod = {
	.init = isp_ldci_ctrl_init,
	.uninit = isp_ldci_ctrl_uninit,
	.suspend = isp_ldci_ctrl_suspend,
	.resume = isp_ldci_ctrl_resume,
	.ctrl = isp_ldci_ctrl_ctrl
};

static CVI_S32 isp_ldci_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_ldci_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_ldci_ctrl_process(VI_PIPE ViPipe);
static CVI_S32 isp_ldci_ctrl_postprocess(VI_PIPE ViPipe);

static CVI_S32 isp_ldci_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	struct isp_ldci_ctrl_runtime *runtime = _get_ldci_ctrl_runtime(ViPipe);

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	isp_algo_ldci_init();

	return ret;
}

static CVI_S32 isp_ldci_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	isp_algo_ldci_uninit();

	return ret;
}

static CVI_S32 isp_ldci_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_ldci_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_ldci_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ldci_ctrl_runtime *runtime = _get_ldci_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_ldci_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassLdci;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassLdci = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_ldci_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_ldci_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_ldci_ctrl_process(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_ldci_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_ldci_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	struct isp_ldci_ctrl_runtime *runtime = _get_ldci_ctrl_runtime(ViPipe);
	const ISP_LDCI_ATTR_S *ldci_attr = NULL;
	const ISP_CTX_S *pstIspCtx = NULL;
	CVI_S32 ret = CVI_SUCCESS;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	isp_ldci_ctrl_get_ldci_attr(ViPipe, &ldci_attr);
	ISP_GET_CTX(ViPipe, pstIspCtx);

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(ldci_attr->UpdateInterval, 1);

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0));

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_TRUE;

	// No need to update parameters if disable. Because its meaningless
	if (!ldci_attr->Enable || runtime->is_module_bypass)
		return ret;

	if (ldci_attr->enOpType == OP_TYPE_MANUAL) {
#define MANUAL(_attr, _param) runtime->_attr._param = _attr->stManual._param
		MANUAL(ldci_attr, AdaptiveGainMax);
		MANUAL(ldci_attr, AdaptiveGainMin);
		MANUAL(ldci_attr, FBCStrength);
		MANUAL(ldci_attr, LdciThres1);
		for (int i = 0; i < 9; ++i) {
			MANUAL(ldci_attr, LdciStrength[i]);
		}

#undef MANUAL
	} else {
#define AUTO(_attr, _param, type) runtime->_attr._param = INTERPOLATE_LINEAR(ViPipe, type, _attr->stAuto._param)
#define AUTO_LUT_U8(_attr, _param, _len) \
	intrplt_line_u8(ViPipe, INTPLT_POST_ISO, &(_attr->stAuto._param[0][0]), _len, runtime->_attr._param)
		AUTO(ldci_attr, AdaptiveGainMax, INTPLT_POST_ISO);
		AUTO(ldci_attr, AdaptiveGainMin, INTPLT_POST_ISO);
		AUTO(ldci_attr, FBCStrength, INTPLT_POST_ISO);
		AUTO(ldci_attr, LdciThres1, INTPLT_POST_ISO);
		AUTO_LUT_U8(ldci_attr, LdciStrength, 9);
#undef AUTO_LUT_U8
#undef AUTO
	}

	/* Inversely link LDCI strength to DRC strength: only takes effect */
	/* when DRC AutoMode==1, enabled and not bypassed */
	if (ldci_attr->DRCLinkEnable) {
		struct isp_drc_ctrl_runtime *drc_rt = _get_drc_ctrl_runtime(ViPipe);

		const ISP_DRC_ATTR_S *drc_attr = NULL;

		isp_drc_ctrl_get_drc_attr(ViPipe, &drc_attr);

		if (drc_rt != CVI_NULL && drc_attr != CVI_NULL && drc_attr->Enable
			&& !drc_rt->is_module_bypass && drc_rt->drc_param_in.AutoMode) {

			CVI_U8 drc_str = drc_rt->drc_param_out.reg_drc_strength;   /* 0~255 */

			/* Linearly interpolate the attenuation from the 17-node LUT (atten range 0~255) */
			int seg  = drc_str >> 4;                       /* segment index 0..15 */
			int frac = drc_str & 0xF;                       /* offset within segment 0..15 */
			int a0   = ldci_attr->DRCLinkAtten[seg];
			int a1   = ldci_attr->DRCLinkAtten[MIN(seg + 1, 16)];
			int atten = a0 + (a1 - a0) * frac / 16;

			atten = MINMAX(atten, 0, 255);

			/* Proportionally attenuate LdciStrength[0..8]: atten=0 keeps original, 255 fully attenuates */
			for (int i = 0; i < 9; ++i) {
				int v = runtime->ldci_attr.LdciStrength[i] * (255 - atten) / 255;

				runtime->ldci_attr.LdciStrength[i] = MINMAX(v, 0, 0xFF);
			}
		}
	}

	// ParamIn
	struct ldci_param_in *in = &(runtime->ldci_param_in);
	CVI_U32 blk_num_v = ldci_attr->BlockNum * pstIspCtx->stSysRect.u32Height / pstIspCtx->stSysRect.u32Width;

	blk_num_v = MINMAX(blk_num_v, 4, 62);

	in->LDCIEN = ldci_attr->Enable;

	in->ImgHSize = pstIspCtx->stSysRect.u32Width;
	in->ImgVSize = pstIspCtx->stSysRect.u32Height;
	in->BlockNumH = ldci_attr->BlockNum;
	in->BlockNumV = blk_num_v;
	in->AdaptiveGainMax = runtime->ldci_attr.AdaptiveGainMax;
	in->AdaptiveGainMin = runtime->ldci_attr.AdaptiveGainMin;
	in->FBCStr = runtime->ldci_attr.FBCStrength;

	return ret;
}

static CVI_S32 isp_ldci_ctrl_process(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ldci_ctrl_runtime *runtime = _get_ldci_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (runtime->process_updated == CVI_FALSE)
		return ret;

	ret = isp_algo_ldci_main((struct ldci_param_in *)&runtime->ldci_param_in,
							 (struct ldci_param_out *)&runtime->ldci_param_out);

	runtime->process_updated = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_ldci_ctrl_postprocess(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ldci_ctrl_runtime *runtime = _get_ldci_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_LDCI_ATTR_S *ldci_attr = NULL;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	isp_ldci_ctrl_get_ldci_attr(ViPipe, &ldci_attr);

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_ldci_config *ldci_cfg =
		(struct sop_vip_isp_ldci_config *)&(post_addr->tun_cfg[tun_idx].ldci_cfg);
	struct sop_vip_isp_ldci_tun_0_cfg *burst_0_cfg = &(ldci_cfg->burst_0_cfg);
	struct sop_vip_isp_ldci_tun_1_cfg *burst_1_cfg = &(ldci_cfg->burst_1_cfg);

	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	CVI_U32 blk_num_v = ldci_attr->BlockNum * pstIspCtx->stSysRect.u32Height / pstIspCtx->stSysRect.u32Width;

	blk_num_v = MINMAX(blk_num_v, 4, 62);

	CVI_U32 blk_width = pstIspCtx->stSysRect.u32Width / ldci_attr->BlockNum;
	CVI_U32 blk_height = pstIspCtx->stSysRect.u32Height / blk_num_v;
	CVI_U32 Reciprocal = (1UL << 27) / (blk_width * blk_height);
	CVI_U32 ReciprocalH = (1UL << 16) / blk_width;
	CVI_U32 ReciprocalV = (1UL << 16) / blk_height;

	blk_width = blk_width / 2 * 2;
	blk_height = blk_height / 2 * 2;

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	if (is_postprocess_update == CVI_FALSE) {
		ldci_cfg->update = 0;
	} else {
		ldci_cfg->update = 1;
		ldci_cfg->ldci_enable = ldci_attr->Enable && !runtime->is_module_bypass;
		ldci_cfg->ldci_luma_prot_en = runtime->ldci_param_out.ldci_luma_prot_en;

		burst_0_cfg->ldci_reciprocal_0.bits.ldci_reciprocal_v = ReciprocalV;
		burst_0_cfg->ldci_reciprocal_0.bits.ldci_reciprocal_h = ReciprocalH;

		burst_0_cfg->ldci_luma_prot_lut0.bits.ldci_luma_prot_lut_0 =
			runtime->ldci_param_out.ldci_luma_prot_lut[0];
		burst_0_cfg->ldci_luma_prot_lut0.bits.ldci_luma_prot_lut_1 =
			runtime->ldci_param_out.ldci_luma_prot_lut[1];
		burst_0_cfg->ldci_luma_prot_lut0.bits.ldci_luma_prot_lut_2 =
			runtime->ldci_param_out.ldci_luma_prot_lut[2];
		burst_0_cfg->ldci_luma_prot_lut0.bits.ldci_luma_prot_lut_3 =
			runtime->ldci_param_out.ldci_luma_prot_lut[3];
		burst_0_cfg->ldci_luma_prot_lut1.bits.ldci_luma_prot_lut_4 =
			runtime->ldci_param_out.ldci_luma_prot_lut[4];
		burst_0_cfg->ldci_luma_prot_lut1.bits.ldci_luma_prot_lut_5 =
			runtime->ldci_param_out.ldci_luma_prot_lut[5];
		burst_0_cfg->ldci_luma_prot_lut1.bits.ldci_luma_prot_lut_6 =
			runtime->ldci_param_out.ldci_luma_prot_lut[6];
		burst_0_cfg->ldci_luma_prot_lut1.bits.ldci_luma_prot_lut_7 =
			runtime->ldci_param_out.ldci_luma_prot_lut[7];
		burst_0_cfg->ldci_luma_prot_lut2.bits.ldci_luma_prot_lut_8 =
			runtime->ldci_param_out.ldci_luma_prot_lut[8];
		burst_0_cfg->ldci_luma_prot_lut2.bits.ldci_luma_prot_lut_9 =
			runtime->ldci_param_out.ldci_luma_prot_lut[9];
		burst_0_cfg->ldci_luma_prot_lut2.bits.ldci_luma_prot_lut_10 =
			runtime->ldci_param_out.ldci_luma_prot_lut[10];
		burst_0_cfg->ldci_luma_prot_lut2.bits.ldci_luma_prot_lut_11 =
			runtime->ldci_param_out.ldci_luma_prot_lut[11];
		burst_0_cfg->ldci_luma_prot_lut3.bits.ldci_luma_prot_lut_12 =
			runtime->ldci_param_out.ldci_luma_prot_lut[12];
		burst_0_cfg->ldci_luma_prot_lut3.bits.ldci_luma_prot_lut_13 =
			runtime->ldci_param_out.ldci_luma_prot_lut[13];
		burst_0_cfg->ldci_luma_prot_lut3.bits.ldci_luma_prot_lut_14 =
			runtime->ldci_param_out.ldci_luma_prot_lut[14];
		burst_0_cfg->ldci_luma_prot_lut3.bits.ldci_luma_prot_lut_15 =
			runtime->ldci_param_out.ldci_luma_prot_lut[15];
		burst_0_cfg->ldci_luma_prot_lut4.bits.ldci_luma_prot_lut_16 =
			runtime->ldci_param_out.ldci_luma_prot_lut[16];

		burst_0_cfg->ldci_luma_prot_lut4.bits.ldci_luma_prot_cw = 1;
		burst_0_cfg->ldci_luma_prot_lut4.bits.ldci_luma_prot_bw = 4;
		burst_0_cfg->ldci_luma_prot_lut4.bits.ldci_blk_num_v_blkmean = blk_num_v;
		burst_0_cfg->ldci_luma_prot_lut4.bits.ldci_blk_num_v_fullimage = blk_num_v;

		burst_0_cfg->ldci_blk_size.bits.ldci_blk_width = blk_width;
		burst_0_cfg->ldci_blk_size.bits.ldci_blk_height = blk_height;

		burst_0_cfg->ldci_blk_num.bits.ldci_blk_num_h = ldci_attr->BlockNum;
		burst_0_cfg->ldci_blk_num.bits.ldci_blk_num_v = blk_num_v;
		burst_0_cfg->ldci_blk_num.bits.ldci_blk_num_h_blkmean = ldci_attr->BlockNum;
		burst_0_cfg->ldci_blk_num.bits.ldci_blk_num_h_fullimage = ldci_attr->BlockNum;

		burst_0_cfg->ldci_reciprocal_1.bits.ldci_reciprocal = Reciprocal;

		burst_1_cfg->ldci_luma_gain_lut0.bits.ldci_luma_gain_lut_0 = runtime->ldci_attr.LdciStrength[0];
		burst_1_cfg->ldci_luma_gain_lut0.bits.ldci_luma_gain_lut_1 = runtime->ldci_attr.LdciStrength[1];
		burst_1_cfg->ldci_luma_gain_lut0.bits.ldci_luma_gain_lut_2 = runtime->ldci_attr.LdciStrength[2];
		burst_1_cfg->ldci_luma_gain_lut0.bits.ldci_luma_gain_lut_3 = runtime->ldci_attr.LdciStrength[3];
		burst_1_cfg->ldci_luma_gain_lut1.bits.ldci_luma_gain_lut_4 = runtime->ldci_attr.LdciStrength[4];
		burst_1_cfg->ldci_luma_gain_lut1.bits.ldci_luma_gain_lut_5 = runtime->ldci_attr.LdciStrength[5];
		burst_1_cfg->ldci_luma_gain_lut1.bits.ldci_luma_gain_lut_6 = runtime->ldci_attr.LdciStrength[6];
		burst_1_cfg->ldci_luma_gain_lut1.bits.ldci_luma_gain_lut_7 = runtime->ldci_attr.LdciStrength[7];
		burst_1_cfg->ldci_luma_gain_lut2.bits.ldci_luma_gain_lut_8 = runtime->ldci_attr.LdciStrength[8];

		burst_1_cfg->ldci_thr.bits.ldci_threshold1 = runtime->ldci_attr.LdciThres1;

		burst_1_cfg->ldci_diff_gain_lut_l0.bits.ldci_diff_gain_lut_l_0 =
			runtime->ldci_param_out.ldci_diff_gain_lut_l[0];
		burst_1_cfg->ldci_diff_gain_lut_l0.bits.ldci_diff_gain_lut_l_1 =
			runtime->ldci_param_out.ldci_diff_gain_lut_l[1];
		burst_1_cfg->ldci_diff_gain_lut_l0.bits.ldci_diff_gain_lut_l_2 =
			runtime->ldci_param_out.ldci_diff_gain_lut_l[2];
		burst_1_cfg->ldci_diff_gain_lut_l0.bits.ldci_diff_gain_lut_l_3 =
			runtime->ldci_param_out.ldci_diff_gain_lut_l[3];
		burst_1_cfg->ldci_diff_gain_lut_l1.bits.ldci_diff_gain_lut_l_4 =
			runtime->ldci_param_out.ldci_diff_gain_lut_l[4];

		burst_1_cfg->ldci_diff_gain_lut_r0.bits.ldci_diff_gain_lut_r_0 =
			runtime->ldci_param_out.ldci_diff_gain_lut_r[0];
		burst_1_cfg->ldci_diff_gain_lut_r0.bits.ldci_diff_gain_lut_r_1 =
			runtime->ldci_param_out.ldci_diff_gain_lut_r[1];
		burst_1_cfg->ldci_diff_gain_lut_r0.bits.ldci_diff_gain_lut_r_2 =
			runtime->ldci_param_out.ldci_diff_gain_lut_r[2];
		burst_1_cfg->ldci_diff_gain_lut_r0.bits.ldci_diff_gain_lut_r_3 =
			runtime->ldci_param_out.ldci_diff_gain_lut_r[3];
		burst_1_cfg->ldci_diff_gain_lut_r1.bits.ldci_diff_gain_lut_r_4 =
			runtime->ldci_param_out.ldci_diff_gain_lut_r[4];
	}

	runtime->postprocess_updated = CVI_FALSE;
	return ret;
}

