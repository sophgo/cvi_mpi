/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_wb_ctrl.c
 * Description:
 *
 */

#include "cvi_comm_isp.h"
#include "isp_main_local.h"
#include "isp_debug.h"
#include "isp_defines.h"
#include "isp_interpolate.h"
#include "isp_defines.h"
#include "isp_wb_ctrl.h"
// #include "isp_algo_wb.h"

#include "isp_tun_buf_ctrl.h"
#include "isp_mgr_buf.h"

#define WB_UNIT_GAIN 1024
#define WB_GAIN_MIN (0x1)
#define WB_GAIN_MAX (0x3FFF)
#define WB_INV_Q   (12)
#define WB_INV_R   (12)
#define WB_INV_T   (WB_INV_Q + WB_INV_R)
#define WBGINV_MAX ((1 << WB_INV_T) - 1)
#define GAIN_EXTEND  ((1 << WB_INV_R) * WB_UNIT_GAIN)

static CVI_S32 isp_wb_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_wb_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_wb_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_wb_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_wb_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl wb_mod = {
	.init = isp_wb_ctrl_init,
	.uninit = isp_wb_ctrl_uninit,
	.suspend = isp_wb_ctrl_suspend,
	.resume = isp_wb_ctrl_resume,
	.ctrl = isp_wb_ctrl_ctrl
};

enum WBG_ID {
	WBG_ID_RAW_TOP_LE = 0,
	WBG_ID_RAW_TOP_SE,
	WBG_ID_MAX,
};

static CVI_S32 isp_wb_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_wb_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
// static CVI_S32 isp_wb_ctrl_process(VI_PIPE ViPipe);
static CVI_S32 isp_wb_ctrl_postprocess(VI_PIPE ViPipe);
static CVI_VOID isp_wb_ctrl_set_colortone_attr_default(VI_PIPE ViPipe);

static CVI_S32 isp_wb_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_wb_ctrl_runtime *runtime = _get_wb_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	isp_wb_ctrl_set_colortone_attr_default(ViPipe);

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_wb_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_wb_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_wb_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_wb_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_wb_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_wb_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_wb_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	#if 0
	ret = isp_wb_ctrl_process(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;
	#endif

	ret = isp_wb_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_wb_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_wb_ctrl_runtime *runtime = _get_wb_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_BOOL is_preprocess_update = CVI_TRUE;

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	CVI_U16 wb_rgain, wb_ggain, wb_bgain;

	wb_rgain = algoResult->au32WhiteBalanceGain[ISP_BAYER_CHN_R];
	wb_ggain = algoResult->au32WhiteBalanceGain[ISP_BAYER_CHN_GR];
	wb_bgain = algoResult->au32WhiteBalanceGain[ISP_BAYER_CHN_B];

	if (wb_rgain == 0) {
		ISP_LOG_ERR("pipe: %d, wb_rgain is 0\n", ViPipe);
	}
	if (wb_ggain == 0) {
		ISP_LOG_ERR("pipe: %d, wb_ggain is 0\n", ViPipe);
	}
	if (wb_bgain == 0) {
		ISP_LOG_ERR("pipe: %d, wb_bgain is 0\n", ViPipe);
	}

	runtime->wb_attr.u16Rgain = wb_rgain;
	runtime->wb_attr.u16Grgain = wb_ggain;
	runtime->wb_attr.u16Gbgain = runtime->wb_attr.u16Grgain;
	runtime->wb_attr.u16Bgain = wb_bgain;

	runtime->process_updated = CVI_TRUE;

	return ret;
}

#if 0
static CVI_S32 isp_wb_ctrl_process(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_wb_ctrl_runtime *runtime = _get_wb_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (runtime->process_updated == CVI_FALSE)
		return ret;

	ret = isp_algo_wb_main(
		(struct wb_param_in *)&runtime->wb_param_in,
		(struct wb_param_out *)&runtime->wb_param_out
	);

	runtime->process_updated = CVI_FALSE;

	return ret;
}
#endif

static CVI_S32 isp_wb_ctrl_postprocess(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_wb_ctrl_runtime *runtime = _get_wb_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_wbg_config *wbg_cfg =
		(struct sop_vip_isp_wbg_config *)&(post_addr->tun_cfg[tun_idx].wbg_cfg);

	CVI_U32 ct_rgain, ct_ggain, ct_bgain;
	const ISP_COLOR_TONE_ATTR_S *wb_colortone_attr = NULL;

	isp_wb_ctrl_get_wb_colortone_attr(ViPipe, &wb_colortone_attr);
	ct_rgain = wb_colortone_attr->u16RedCastGain;
	ct_ggain = wb_colortone_attr->u16GreenCastGain;
	ct_bgain = wb_colortone_attr->u16BlueCastGain;
	if (ct_rgain == 0) {
		ISP_LOG_ERR("pipe: %d, cg_rgain is 0\n", ViPipe);
	}
	if (ct_ggain == 0) {
		ISP_LOG_ERR("pipe: %d, cg_ggain is 0\n", ViPipe);
	}
	if (ct_bgain == 0) {
		ISP_LOG_ERR("pipe: %d, cg_bgain is 0\n", ViPipe);
	}

	ct_rgain = (ct_rgain * (CVI_U32) runtime->wb_attr.u16Rgain) / WB_UNIT_GAIN;
	ct_ggain = (ct_ggain * (CVI_U32) runtime->wb_attr.u16Grgain) / WB_UNIT_GAIN;
	ct_bgain = (ct_bgain * (CVI_U32) runtime->wb_attr.u16Bgain) / WB_UNIT_GAIN;

	/* The product may exceed the 14-bit gain domain and wrap around, clamp it */
	ct_rgain = MIN(MAX(ct_rgain, WB_GAIN_MIN), WB_GAIN_MAX);
	ct_ggain = MIN(MAX(ct_ggain, WB_GAIN_MIN), WB_GAIN_MAX);
	ct_bgain = MIN(MAX(ct_bgain, WB_GAIN_MIN), WB_GAIN_MAX);

	runtime->wb_attr.u16Rgain = ct_rgain;
	runtime->wb_attr.u16Grgain = ct_ggain;
	runtime->wb_attr.u16Gbgain = runtime->wb_attr.u16Grgain;
	runtime->wb_attr.u16Bgain = ct_bgain;

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	if (is_postprocess_update == CVI_FALSE) {
		wbg_cfg->update = 0;
	} else {
		wbg_cfg->update = 1;
		wbg_cfg->wbg_le_enable = 1;
		wbg_cfg->burst_cfg.wbg_le_gain0.bits.wbg_le_rgain = runtime->wb_attr.u16Rgain;
		wbg_cfg->burst_cfg.wbg_le_gain0.bits.wbg_le_ggain = runtime->wb_attr.u16Grgain;
		wbg_cfg->burst_cfg.wbg_le_gain1.bits.wbg_le_bgain = runtime->wb_attr.u16Bgain;
	}

	runtime->postprocess_updated = CVI_FALSE;

	return ret;
}

static CVI_VOID isp_wb_ctrl_set_colortone_attr_default(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("(%d)\n", ViPipe);

	ISP_COLOR_TONE_ATTR_S attr = {0};

	INIT_V(attr, u16RedCastGain, 1024);
	INIT_V(attr, u16GreenCastGain, 1024);
	INIT_V(attr, u16BlueCastGain, 1024);

	switch (ViPipe) {
	case 3:
	case 2:
	case 1:
	case 0:
	break;
	default:
		ISP_LOG_WARNING("Wrong ViPipe(%d)\n", ViPipe);
	break;
	}

	isp_wb_ctrl_set_wb_colortone_attr(ViPipe, &attr);
}

