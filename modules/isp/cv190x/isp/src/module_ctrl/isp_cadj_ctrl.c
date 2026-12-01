/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_cadj_ctrl.c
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

#include "isp_cadj_ctrl.h"
#include "isp_mgr_buf.h"

static CVI_S32 isp_cadj_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_cadj_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_cadj_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_cadj_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_cadj_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl cadj_mod = {
	.init = isp_cadj_ctrl_init,
	.uninit = isp_cadj_ctrl_uninit,
	.suspend = isp_cadj_ctrl_suspend,
	.resume = isp_cadj_ctrl_resume,
	.ctrl = isp_cadj_ctrl_ctrl
};

static CVI_S32 isp_cadj_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_cadj_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_cadj_ctrl_postprocess(VI_PIPE ViPipe);

static CVI_S32 isp_cadj_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_cadj_ctrl_runtime *runtime = _get_cadj_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_cadj_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_cadj_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_cadj_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_cadj_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_cadj_ctrl_runtime *runtime = _get_cadj_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_cadj_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassCadj;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassCadj = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_cadj_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_cadj_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_cadj_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_cadj_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_cadj_ctrl_runtime *runtime = _get_cadj_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_CADJ_ATTR_S *cadj_attr = NULL;

	isp_cadj_ctrl_get_cadj_attr(ViPipe, &cadj_attr);

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(cadj_attr->UpdateInterval, 1);

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0));

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	// No need to update parameters if disable. Because its meaningless
	if (!cadj_attr->Enable || runtime->is_module_bypass)
		return ret;

	runtime->process_updated = CVI_TRUE;


	return ret;
}

static CVI_S32 isp_cadj_ctrl_postprocess(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;

	struct isp_cadj_ctrl_runtime *runtime = _get_cadj_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_CADJ_ATTR_S *cadj_attr = NULL;

	isp_cadj_ctrl_get_cadj_attr(ViPipe, &cadj_attr);

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_cadj_config *cadj_cfg =
		(struct sop_vip_isp_cadj_config *)&(post_addr->tun_cfg[tun_idx].cadj_cfg);

	if (is_postprocess_update == CVI_TRUE) {
		struct sop_vip_isp_cadj_tun_cfg *cadj_tun_cfg = &(cadj_cfg->burst_cfg);

		cadj_cfg->update = 1;

		/* config scalars: enable & yee */
		cadj_cfg->enable = cadj_attr->Enable && !runtime->is_module_bypass;
		cadj_cfg->yee_enable = cadj_attr->YeeEnable;
		cadj_cfg->yee_pos_gain = cadj_attr->YeePosGain;
		cadj_cfg->yee_neg_gain = cadj_attr->YeeNegGain;
		cadj_cfg->yee_pos_invert = cadj_attr->YeePosInvert;
		cadj_cfg->yee_neg_invert = cadj_attr->YeeNegInvert;

		/* config scalars: ybrt & hue & color */
		cadj_cfg->ybrt_enable = cadj_attr->YbrtEnable;
		cadj_cfg->ybrt_gain = cadj_attr->YbrtGain;
		cadj_cfg->hue_rotate_enable = cadj_attr->HueRotateEnable;
		cadj_cfg->hue_quadrant = cadj_attr->HueQuadrant;
		cadj_cfg->sat2sat_enable = cadj_attr->Sat2SatEnable;
		cadj_cfg->sat2sat_gain = cadj_attr->Sat2SatGain;
		cadj_cfg->color_protect_enable = cadj_attr->ColorProtectEnable;
		cadj_cfg->color_protect_blend = cadj_attr->ColorProtectBlend;
		cadj_cfg->luma2sat_enable = cadj_attr->Luma2SatEnable;

		/* cadj_2~6: sat2sat_lut_0~16 */
		cadj_tun_cfg->cadj_2.bits.u8_sat2sat_lut_0 = cadj_attr->Sat2SatLut[0];
		cadj_tun_cfg->cadj_2.bits.u8_sat2sat_lut_1 = cadj_attr->Sat2SatLut[1];
		cadj_tun_cfg->cadj_2.bits.u8_sat2sat_lut_2 = cadj_attr->Sat2SatLut[2];
		cadj_tun_cfg->cadj_2.bits.u8_sat2sat_lut_3 = cadj_attr->Sat2SatLut[3];
		cadj_tun_cfg->cadj_3.bits.u8_sat2sat_lut_4 = cadj_attr->Sat2SatLut[4];
		cadj_tun_cfg->cadj_3.bits.u8_sat2sat_lut_5 = cadj_attr->Sat2SatLut[5];
		cadj_tun_cfg->cadj_3.bits.u8_sat2sat_lut_6 = cadj_attr->Sat2SatLut[6];
		cadj_tun_cfg->cadj_3.bits.u8_sat2sat_lut_7 = cadj_attr->Sat2SatLut[7];
		cadj_tun_cfg->cadj_4.bits.u8_sat2sat_lut_8 = cadj_attr->Sat2SatLut[8];
		cadj_tun_cfg->cadj_4.bits.u8_sat2sat_lut_9 = cadj_attr->Sat2SatLut[9];
		cadj_tun_cfg->cadj_4.bits.u8_sat2sat_lut_10 = cadj_attr->Sat2SatLut[10];
		cadj_tun_cfg->cadj_4.bits.u8_sat2sat_lut_11 = cadj_attr->Sat2SatLut[11];
		cadj_tun_cfg->cadj_5.bits.u8_sat2sat_lut_12 = cadj_attr->Sat2SatLut[12];
		cadj_tun_cfg->cadj_5.bits.u8_sat2sat_lut_13 = cadj_attr->Sat2SatLut[13];
		cadj_tun_cfg->cadj_5.bits.u8_sat2sat_lut_14 = cadj_attr->Sat2SatLut[14];
		cadj_tun_cfg->cadj_5.bits.u8_sat2sat_lut_15 = cadj_attr->Sat2SatLut[15];
		cadj_tun_cfg->cadj_6.bits.u8_sat2sat_lut_16 = cadj_attr->Sat2SatLut[16];

		/* cadj_7~10: luma2sat_lut_3~16 */
		cadj_tun_cfg->cadj_6.bits.u8_luma2sat_lut_0 = cadj_attr->Luma2SatLut[0];
		cadj_tun_cfg->cadj_6.bits.u8_luma2sat_lut_1 = cadj_attr->Luma2SatLut[1];
		cadj_tun_cfg->cadj_6.bits.u8_luma2sat_lut_2 = cadj_attr->Luma2SatLut[2];
		cadj_tun_cfg->cadj_7.bits.u8_luma2sat_lut_3 = cadj_attr->Luma2SatLut[3];
		cadj_tun_cfg->cadj_7.bits.u8_luma2sat_lut_4 = cadj_attr->Luma2SatLut[4];
		cadj_tun_cfg->cadj_7.bits.u8_luma2sat_lut_5 = cadj_attr->Luma2SatLut[5];
		cadj_tun_cfg->cadj_7.bits.u8_luma2sat_lut_6 = cadj_attr->Luma2SatLut[6];
		cadj_tun_cfg->cadj_8.bits.u8_luma2sat_lut_7 = cadj_attr->Luma2SatLut[7];
		cadj_tun_cfg->cadj_8.bits.u8_luma2sat_lut_8 = cadj_attr->Luma2SatLut[8];
		cadj_tun_cfg->cadj_8.bits.u8_luma2sat_lut_9 = cadj_attr->Luma2SatLut[9];
		cadj_tun_cfg->cadj_8.bits.u8_luma2sat_lut_10 = cadj_attr->Luma2SatLut[10];
		cadj_tun_cfg->cadj_9.bits.u8_luma2sat_lut_11 = cadj_attr->Luma2SatLut[11];
		cadj_tun_cfg->cadj_9.bits.u8_luma2sat_lut_12 = cadj_attr->Luma2SatLut[12];
		cadj_tun_cfg->cadj_9.bits.u8_luma2sat_lut_13 = cadj_attr->Luma2SatLut[13];
		cadj_tun_cfg->cadj_9.bits.u8_luma2sat_lut_14 = cadj_attr->Luma2SatLut[14];
		cadj_tun_cfg->cadj_10.bits.u8_luma2sat_lut_15 = cadj_attr->Luma2SatLut[15];
		cadj_tun_cfg->cadj_10.bits.u8_luma2sat_lut_16 = cadj_attr->Luma2SatLut[16];
	} else {
		cadj_cfg->update = 0;
	}

	runtime->postprocess_updated = CVI_FALSE;

	return ret;
}
