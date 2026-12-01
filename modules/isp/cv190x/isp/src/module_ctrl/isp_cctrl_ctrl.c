/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_cctrl_ctrl.c
 * Description:
 *
 */

#include "cvi_comm_isp.h"
#include "isp_main_local.h"
#include "isp_debug.h"
#include "isp_defines.h"
#include "isp_ioctl.h"

#include "isp_tun_buf_ctrl.h"
#include "isp_interpolate.h"

#include "isp_cctrl_ctrl.h"
#include "isp_mgr_buf.h"

static CVI_S32 isp_cctrl_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_cctrl_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_cctrl_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_cctrl_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_cctrl_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl cctrl_mod = {
	.init = isp_cctrl_ctrl_init,
	.uninit = isp_cctrl_ctrl_uninit,
	.suspend = isp_cctrl_ctrl_suspend,
	.resume = isp_cctrl_ctrl_resume,
	.ctrl = isp_cctrl_ctrl_ctrl
};

static CVI_S32 isp_cctrl_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_cctrl_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_cctrl_ctrl_postprocess(VI_PIPE ViPipe);

static CVI_S32 isp_cctrl_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_cctrl_ctrl_runtime *runtime = _get_cctrl_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_cctrl_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_cctrl_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_cctrl_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_cctrl_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_cctrl_ctrl_runtime *runtime = _get_cctrl_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_cctrl_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassCctrl;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassCctrl = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_cctrl_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_cctrl_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_cctrl_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_cctrl_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_cctrl_ctrl_runtime *runtime = _get_cctrl_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_CCTRL_ATTR_S *cctrl_attr = NULL;

	isp_cctrl_ctrl_get_cctrl_attr(ViPipe, &cctrl_attr);

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(cctrl_attr->UpdateInterval, 1);

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0));

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	// No need to update parameters if disable. Because its meaningless
	if (!cctrl_attr->Enable || runtime->is_module_bypass)
		return ret;

	runtime->process_updated = CVI_TRUE;


	return ret;
}

static CVI_S32 isp_cctrl_ctrl_postprocess(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;

	struct isp_cctrl_ctrl_runtime *runtime = _get_cctrl_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_CCTRL_ATTR_S *cctrl_attr = NULL;

	isp_cctrl_ctrl_get_cctrl_attr(ViPipe, &cctrl_attr);

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_cctrl_config *cctrl_cfg =
		(struct sop_vip_isp_cctrl_config *)&(post_addr->tun_cfg[tun_idx].cctrl_cfg);

	if (is_postprocess_update == CVI_TRUE) {
		struct sop_vip_isp_cctrl_tun_cfg *cctrl_tun_cfg = &(cctrl_cfg->burst_cfg);

		cctrl_cfg->update = 1;
		cctrl_cfg->enable = cctrl_attr->Enable && !runtime->is_module_bypass;
		cctrl_cfg->false_color_suppression_enable = cctrl_attr->FalseColorSuppressionEnable;

		cctrl_tun_cfg->cctrl_reg1.bits.u8_edge_gain = cctrl_attr->EdgeGain;
		cctrl_tun_cfg->cctrl_reg1.bits.u10_edge_thr = cctrl_attr->EdgeThr;

		cctrl_tun_cfg->cctrl_hue2hue_lut_0.bits.u8_hue2hue_0 = cctrl_attr->Hue2Hue[0];
		cctrl_tun_cfg->cctrl_hue2hue_lut_0.bits.u8_hue2hue_1 = cctrl_attr->Hue2Hue[1];
		cctrl_tun_cfg->cctrl_hue2hue_lut_0.bits.u8_hue2hue_2 = cctrl_attr->Hue2Hue[2];
		cctrl_tun_cfg->cctrl_hue2hue_lut_0.bits.u8_hue2hue_3 = cctrl_attr->Hue2Hue[3];
		cctrl_tun_cfg->cctrl_hue2hue_lut_1.bits.u8_hue2hue_4 = cctrl_attr->Hue2Hue[4];
		cctrl_tun_cfg->cctrl_hue2hue_lut_1.bits.u8_hue2hue_5 = cctrl_attr->Hue2Hue[5];
		cctrl_tun_cfg->cctrl_hue2hue_lut_1.bits.u8_hue2hue_6 = cctrl_attr->Hue2Hue[6];
		cctrl_tun_cfg->cctrl_hue2hue_lut_1.bits.u8_hue2hue_7 = cctrl_attr->Hue2Hue[7];
		cctrl_tun_cfg->cctrl_hue2hue_lut_2.bits.u8_hue2hue_8 = cctrl_attr->Hue2Hue[8];
		cctrl_tun_cfg->cctrl_hue2hue_lut_2.bits.u8_hue2hue_9 = cctrl_attr->Hue2Hue[9];
		cctrl_tun_cfg->cctrl_hue2hue_lut_2.bits.u8_hue2hue_10 = cctrl_attr->Hue2Hue[10];
		cctrl_tun_cfg->cctrl_hue2hue_lut_2.bits.u8_hue2hue_11 = cctrl_attr->Hue2Hue[11];
		cctrl_tun_cfg->cctrl_hue2hue_lut_3.bits.u8_hue2hue_12 = cctrl_attr->Hue2Hue[12];
		cctrl_tun_cfg->cctrl_hue2hue_lut_3.bits.u8_hue2hue_13 = cctrl_attr->Hue2Hue[13];
		cctrl_tun_cfg->cctrl_hue2hue_lut_3.bits.u8_hue2hue_14 = cctrl_attr->Hue2Hue[14];
		cctrl_tun_cfg->cctrl_hue2hue_lut_3.bits.u8_hue2hue_15 = cctrl_attr->Hue2Hue[15];
		cctrl_tun_cfg->cctrl_hue2hue_lut_4.bits.u8_hue2hue_16 = cctrl_attr->Hue2Hue[16];
		cctrl_tun_cfg->cctrl_hue2hue_lut_4.bits.u8_hue2hue_17 = cctrl_attr->Hue2Hue[17];
		cctrl_tun_cfg->cctrl_hue2hue_lut_4.bits.u8_hue2hue_18 = cctrl_attr->Hue2Hue[18];
		cctrl_tun_cfg->cctrl_hue2hue_lut_4.bits.u8_hue2hue_19 = cctrl_attr->Hue2Hue[19];
		cctrl_tun_cfg->cctrl_hue2hue_lut_5.bits.u8_hue2hue_20 = cctrl_attr->Hue2Hue[20];
		cctrl_tun_cfg->cctrl_hue2hue_lut_5.bits.u8_hue2hue_21 = cctrl_attr->Hue2Hue[21];
		cctrl_tun_cfg->cctrl_hue2hue_lut_5.bits.u8_hue2hue_22 = cctrl_attr->Hue2Hue[22];
		cctrl_tun_cfg->cctrl_hue2hue_lut_5.bits.u8_hue2hue_23 = cctrl_attr->Hue2Hue[23];

		/* hue2sat LUT: 24 entries */
		cctrl_tun_cfg->cctrl_hue2sat_lut_0.bits.u8_hue2sat_0 = cctrl_attr->Hue2Sat[0];
		cctrl_tun_cfg->cctrl_hue2sat_lut_0.bits.u8_hue2sat_1 = cctrl_attr->Hue2Sat[1];
		cctrl_tun_cfg->cctrl_hue2sat_lut_0.bits.u8_hue2sat_2 = cctrl_attr->Hue2Sat[2];
		cctrl_tun_cfg->cctrl_hue2sat_lut_0.bits.u8_hue2sat_3 = cctrl_attr->Hue2Sat[3];
		cctrl_tun_cfg->cctrl_hue2sat_lut_1.bits.u8_hue2sat_4 = cctrl_attr->Hue2Sat[4];
		cctrl_tun_cfg->cctrl_hue2sat_lut_1.bits.u8_hue2sat_5 = cctrl_attr->Hue2Sat[5];
		cctrl_tun_cfg->cctrl_hue2sat_lut_1.bits.u8_hue2sat_6 = cctrl_attr->Hue2Sat[6];
		cctrl_tun_cfg->cctrl_hue2sat_lut_1.bits.u8_hue2sat_7 = cctrl_attr->Hue2Sat[7];
		cctrl_tun_cfg->cctrl_hue2sat_lut_2.bits.u8_hue2sat_8 = cctrl_attr->Hue2Sat[8];
		cctrl_tun_cfg->cctrl_hue2sat_lut_2.bits.u8_hue2sat_9 = cctrl_attr->Hue2Sat[9];
		cctrl_tun_cfg->cctrl_hue2sat_lut_2.bits.u8_hue2sat_10 = cctrl_attr->Hue2Sat[10];
		cctrl_tun_cfg->cctrl_hue2sat_lut_2.bits.u8_hue2sat_11 = cctrl_attr->Hue2Sat[11];
		cctrl_tun_cfg->cctrl_hue2sat_lut_3.bits.u8_hue2sat_12 = cctrl_attr->Hue2Sat[12];
		cctrl_tun_cfg->cctrl_hue2sat_lut_3.bits.u8_hue2sat_13 = cctrl_attr->Hue2Sat[13];
		cctrl_tun_cfg->cctrl_hue2sat_lut_3.bits.u8_hue2sat_14 = cctrl_attr->Hue2Sat[14];
		cctrl_tun_cfg->cctrl_hue2sat_lut_3.bits.u8_hue2sat_15 = cctrl_attr->Hue2Sat[15];
		cctrl_tun_cfg->cctrl_hue2sat_lut_4.bits.u8_hue2sat_16 = cctrl_attr->Hue2Sat[16];
		cctrl_tun_cfg->cctrl_hue2sat_lut_4.bits.u8_hue2sat_17 = cctrl_attr->Hue2Sat[17];
		cctrl_tun_cfg->cctrl_hue2sat_lut_4.bits.u8_hue2sat_18 = cctrl_attr->Hue2Sat[18];
		cctrl_tun_cfg->cctrl_hue2sat_lut_4.bits.u8_hue2sat_19 = cctrl_attr->Hue2Sat[19];
		cctrl_tun_cfg->cctrl_hue2sat_lut_5.bits.u8_hue2sat_20 = cctrl_attr->Hue2Sat[20];
		cctrl_tun_cfg->cctrl_hue2sat_lut_5.bits.u8_hue2sat_21 = cctrl_attr->Hue2Sat[21];
		cctrl_tun_cfg->cctrl_hue2sat_lut_5.bits.u8_hue2sat_22 = cctrl_attr->Hue2Sat[22];
		cctrl_tun_cfg->cctrl_hue2sat_lut_5.bits.u8_hue2sat_23 = cctrl_attr->Hue2Sat[23];

		/* hue2int LUT: 24 entries (signed) */
		cctrl_tun_cfg->cctrl_hue2int_lut_0.bits.u8_hue2int_0 = (CVI_U8)cctrl_attr->Hue2Int[0];
		cctrl_tun_cfg->cctrl_hue2int_lut_0.bits.u8_hue2int_1 = (CVI_U8)cctrl_attr->Hue2Int[1];
		cctrl_tun_cfg->cctrl_hue2int_lut_0.bits.u8_hue2int_2 = (CVI_U8)cctrl_attr->Hue2Int[2];
		cctrl_tun_cfg->cctrl_hue2int_lut_0.bits.u8_hue2int_3 = (CVI_U8)cctrl_attr->Hue2Int[3];
		cctrl_tun_cfg->cctrl_hue2int_lut_1.bits.u8_hue2int_4 = (CVI_U8)cctrl_attr->Hue2Int[4];
		cctrl_tun_cfg->cctrl_hue2int_lut_1.bits.u8_hue2int_5 = (CVI_U8)cctrl_attr->Hue2Int[5];
		cctrl_tun_cfg->cctrl_hue2int_lut_1.bits.u8_hue2int_6 = (CVI_U8)cctrl_attr->Hue2Int[6];
		cctrl_tun_cfg->cctrl_hue2int_lut_1.bits.u8_hue2int_7 = (CVI_U8)cctrl_attr->Hue2Int[7];
		cctrl_tun_cfg->cctrl_hue2int_lut_2.bits.u8_hue2int_8 = (CVI_U8)cctrl_attr->Hue2Int[8];
		cctrl_tun_cfg->cctrl_hue2int_lut_2.bits.u8_hue2int_9 = (CVI_U8)cctrl_attr->Hue2Int[9];
		cctrl_tun_cfg->cctrl_hue2int_lut_2.bits.u8_hue2int_10 = (CVI_U8)cctrl_attr->Hue2Int[10];
		cctrl_tun_cfg->cctrl_hue2int_lut_2.bits.u8_hue2int_11 = (CVI_U8)cctrl_attr->Hue2Int[11];
		cctrl_tun_cfg->cctrl_hue2int_lut_3.bits.u8_hue2int_12 = (CVI_U8)cctrl_attr->Hue2Int[12];
		cctrl_tun_cfg->cctrl_hue2int_lut_3.bits.u8_hue2int_13 = (CVI_U8)cctrl_attr->Hue2Int[13];
		cctrl_tun_cfg->cctrl_hue2int_lut_3.bits.u8_hue2int_14 = (CVI_U8)cctrl_attr->Hue2Int[14];
		cctrl_tun_cfg->cctrl_hue2int_lut_3.bits.u8_hue2int_15 = (CVI_U8)cctrl_attr->Hue2Int[15];
		cctrl_tun_cfg->cctrl_hue2int_lut_4.bits.u8_hue2int_16 = (CVI_U8)cctrl_attr->Hue2Int[16];
		cctrl_tun_cfg->cctrl_hue2int_lut_4.bits.u8_hue2int_17 = (CVI_U8)cctrl_attr->Hue2Int[17];
		cctrl_tun_cfg->cctrl_hue2int_lut_4.bits.u8_hue2int_18 = (CVI_U8)cctrl_attr->Hue2Int[18];
		cctrl_tun_cfg->cctrl_hue2int_lut_4.bits.u8_hue2int_19 = (CVI_U8)cctrl_attr->Hue2Int[19];
		cctrl_tun_cfg->cctrl_hue2int_lut_5.bits.u8_hue2int_20 = (CVI_U8)cctrl_attr->Hue2Int[20];
		cctrl_tun_cfg->cctrl_hue2int_lut_5.bits.u8_hue2int_21 = (CVI_U8)cctrl_attr->Hue2Int[21];
		cctrl_tun_cfg->cctrl_hue2int_lut_5.bits.u8_hue2int_22 = (CVI_U8)cctrl_attr->Hue2Int[22];
		cctrl_tun_cfg->cctrl_hue2int_lut_5.bits.u8_hue2int_23 = (CVI_U8)cctrl_attr->Hue2Int[23];

		/* hue2edg LUT: 24 entries */
		cctrl_tun_cfg->cctrl_hue2edg_lut_0.bits.u8_hue2edg_0 = cctrl_attr->Hue2Edg[0];
		cctrl_tun_cfg->cctrl_hue2edg_lut_0.bits.u8_hue2edg_1 = cctrl_attr->Hue2Edg[1];
		cctrl_tun_cfg->cctrl_hue2edg_lut_0.bits.u8_hue2edg_2 = cctrl_attr->Hue2Edg[2];
		cctrl_tun_cfg->cctrl_hue2edg_lut_0.bits.u8_hue2edg_3 = cctrl_attr->Hue2Edg[3];
		cctrl_tun_cfg->cctrl_hue2edg_lut_1.bits.u8_hue2edg_4 = cctrl_attr->Hue2Edg[4];
		cctrl_tun_cfg->cctrl_hue2edg_lut_1.bits.u8_hue2edg_5 = cctrl_attr->Hue2Edg[5];
		cctrl_tun_cfg->cctrl_hue2edg_lut_1.bits.u8_hue2edg_6 = cctrl_attr->Hue2Edg[6];
		cctrl_tun_cfg->cctrl_hue2edg_lut_1.bits.u8_hue2edg_7 = cctrl_attr->Hue2Edg[7];
		cctrl_tun_cfg->cctrl_hue2edg_lut_2.bits.u8_hue2edg_8 = cctrl_attr->Hue2Edg[8];
		cctrl_tun_cfg->cctrl_hue2edg_lut_2.bits.u8_hue2edg_9 = cctrl_attr->Hue2Edg[9];
		cctrl_tun_cfg->cctrl_hue2edg_lut_2.bits.u8_hue2edg_10 = cctrl_attr->Hue2Edg[10];
		cctrl_tun_cfg->cctrl_hue2edg_lut_2.bits.u8_hue2edg_11 = cctrl_attr->Hue2Edg[11];
		cctrl_tun_cfg->cctrl_hue2edg_lut_3.bits.u8_hue2edg_12 = cctrl_attr->Hue2Edg[12];
		cctrl_tun_cfg->cctrl_hue2edg_lut_3.bits.u8_hue2edg_13 = cctrl_attr->Hue2Edg[13];
		cctrl_tun_cfg->cctrl_hue2edg_lut_3.bits.u8_hue2edg_14 = cctrl_attr->Hue2Edg[14];
		cctrl_tun_cfg->cctrl_hue2edg_lut_3.bits.u8_hue2edg_15 = cctrl_attr->Hue2Edg[15];
		cctrl_tun_cfg->cctrl_hue2edg_lut_4.bits.u8_hue2edg_16 = cctrl_attr->Hue2Edg[16];
		cctrl_tun_cfg->cctrl_hue2edg_lut_4.bits.u8_hue2edg_17 = cctrl_attr->Hue2Edg[17];
		cctrl_tun_cfg->cctrl_hue2edg_lut_4.bits.u8_hue2edg_18 = cctrl_attr->Hue2Edg[18];
		cctrl_tun_cfg->cctrl_hue2edg_lut_4.bits.u8_hue2edg_19 = cctrl_attr->Hue2Edg[19];
		cctrl_tun_cfg->cctrl_hue2edg_lut_5.bits.u8_hue2edg_20 = cctrl_attr->Hue2Edg[20];
		cctrl_tun_cfg->cctrl_hue2edg_lut_5.bits.u8_hue2edg_21 = cctrl_attr->Hue2Edg[21];
		cctrl_tun_cfg->cctrl_hue2edg_lut_5.bits.u8_hue2edg_22 = cctrl_attr->Hue2Edg[22];
		cctrl_tun_cfg->cctrl_hue2edg_lut_5.bits.u8_hue2edg_23 = cctrl_attr->Hue2Edg[23];

		/* chroma LUT: 8 entries */
		cctrl_tun_cfg->cctrl_chroma_lut_0.bits.u8_chroma_0 = cctrl_attr->Chroma[0];
		cctrl_tun_cfg->cctrl_chroma_lut_0.bits.u8_chroma_1 = cctrl_attr->Chroma[1];
		cctrl_tun_cfg->cctrl_chroma_lut_0.bits.u8_chroma_2 = cctrl_attr->Chroma[2];
		cctrl_tun_cfg->cctrl_chroma_lut_0.bits.u8_chroma_3 = cctrl_attr->Chroma[3];
		cctrl_tun_cfg->cctrl_chroma_lut_1.bits.u8_chroma_4 = cctrl_attr->Chroma[4];
		cctrl_tun_cfg->cctrl_chroma_lut_1.bits.u8_chroma_5 = cctrl_attr->Chroma[5];
		cctrl_tun_cfg->cctrl_chroma_lut_1.bits.u8_chroma_6 = cctrl_attr->Chroma[6];
		cctrl_tun_cfg->cctrl_chroma_lut_1.bits.u8_chroma_7 = cctrl_attr->Chroma[7];

		/* fcs2hue LUT: 24 entries */
		cctrl_tun_cfg->cctrl_fcs2hue_lut_0.bits.u8_fcs_hue_0 = cctrl_attr->FcsHue[0];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_0.bits.u8_fcs_hue_1 = cctrl_attr->FcsHue[1];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_0.bits.u8_fcs_hue_2 = cctrl_attr->FcsHue[2];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_0.bits.u8_fcs_hue_3 = cctrl_attr->FcsHue[3];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_1.bits.u8_fcs_hue_4 = cctrl_attr->FcsHue[4];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_1.bits.u8_fcs_hue_5 = cctrl_attr->FcsHue[5];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_1.bits.u8_fcs_hue_6 = cctrl_attr->FcsHue[6];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_1.bits.u8_fcs_hue_7 = cctrl_attr->FcsHue[7];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_2.bits.u8_fcs_hue_8 = cctrl_attr->FcsHue[8];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_2.bits.u8_fcs_hue_9 = cctrl_attr->FcsHue[9];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_2.bits.u8_fcs_hue_10 = cctrl_attr->FcsHue[10];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_2.bits.u8_fcs_hue_11 = cctrl_attr->FcsHue[11];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_3.bits.u8_fcs_hue_12 = cctrl_attr->FcsHue[12];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_3.bits.u8_fcs_hue_13 = cctrl_attr->FcsHue[13];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_3.bits.u8_fcs_hue_14 = cctrl_attr->FcsHue[14];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_3.bits.u8_fcs_hue_15 = cctrl_attr->FcsHue[15];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_4.bits.u8_fcs_hue_16 = cctrl_attr->FcsHue[16];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_4.bits.u8_fcs_hue_17 = cctrl_attr->FcsHue[17];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_4.bits.u8_fcs_hue_18 = cctrl_attr->FcsHue[18];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_4.bits.u8_fcs_hue_19 = cctrl_attr->FcsHue[19];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_5.bits.u8_fcs_hue_20 = cctrl_attr->FcsHue[20];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_5.bits.u8_fcs_hue_21 = cctrl_attr->FcsHue[21];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_5.bits.u8_fcs_hue_22 = cctrl_attr->FcsHue[22];
		cctrl_tun_cfg->cctrl_fcs2hue_lut_5.bits.u8_fcs_hue_23 = cctrl_attr->FcsHue[23];
	} else {
		cctrl_cfg->update = 0;
	}

	runtime->postprocess_updated = CVI_FALSE;

	return ret;
}
