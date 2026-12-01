/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_demosaic_ctrl.c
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

#include "isp_demosaic_ctrl.h"
#include "isp_mgr_buf.h"

static CVI_S32 isp_demosaic_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_demosaic_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_demosaic_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_demosaic_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_demosaic_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl demosaic_mod = {
	.init = isp_demosaic_ctrl_init,
	.uninit = isp_demosaic_ctrl_uninit,
	.suspend = isp_demosaic_ctrl_suspend,
	.resume = isp_demosaic_ctrl_resume,
	.ctrl = isp_demosaic_ctrl_ctrl
};

static CVI_S32 isp_demosaic_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_demosaic_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_demosaic_ctrl_postprocess(VI_PIPE ViPipe);

static CVI_S32 isp_demosaic_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_demosaic_ctrl_runtime *runtime = _get_demosaic_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_demosaic_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_demosaic_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_demosaic_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_demosaic_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_demosaic_ctrl_runtime *runtime = _get_demosaic_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_demosaic_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassDemosaic;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassDemosaic = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_demosaic_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_demosaic_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_demosaic_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_demosaic_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_demosaic_ctrl_runtime *runtime = _get_demosaic_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_DEMOSAIC_ATTR_S *demosaic_attr = NULL;

	isp_demosaic_ctrl_get_demosaic_attr(ViPipe, &demosaic_attr);

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(demosaic_attr->UpdateInterval, 1);

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0));

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	// No need to update parameters if disable. Because its meaningless
	if (!demosaic_attr->Enable || runtime->is_module_bypass)
		return ret;

	runtime->process_updated = CVI_TRUE;


	return ret;
}

static CVI_S32 isp_demosaic_ctrl_postprocess(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;

	struct isp_demosaic_ctrl_runtime *runtime = _get_demosaic_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_DEMOSAIC_ATTR_S *demosaic_attr = NULL;

	isp_demosaic_ctrl_get_demosaic_attr(ViPipe, &demosaic_attr);

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_demosiac_config *demosiac_cfg =
		(struct sop_vip_isp_demosiac_config *)&(post_addr->tun_cfg[tun_idx].demosiac_cfg);

	if (is_postprocess_update == CVI_TRUE) {
		struct sop_vip_isp_demosiac_tun_cfg *demosiac_tun_cfg = &(demosiac_cfg->burst_cfg);

		demosiac_cfg->update = 1;

		demosiac_cfg->cfa_enable = demosaic_attr->Enable && !runtime->is_module_bypass;
		demosiac_cfg->cfa_denoise_enable = demosaic_attr->CfaDenoiseEnable;
		demosiac_tun_cfg->cfa_eth_0.bits.cfa_edge_dth = demosaic_attr->CfaEdgeDth;
		demosiac_tun_cfg->cfa_eth_0.bits.cfa_edge_dth2 = demosaic_attr->CfaEdgeDth2;
		demosiac_tun_cfg->cfa_freq_0.bits.cfa_freq_th = demosaic_attr->CfaFreqTh;
		demosiac_tun_cfg->cfa_freq_0.bits.cfa_freq_blend = demosaic_attr->CfaFreqBlend;
		demosiac_tun_cfg->cfa_kf_0.bits.cfa_kfmax = demosaic_attr->CfaKfmax;
		demosiac_tun_cfg->cfa_kf_0.bits.cfa_kfmin = demosaic_attr->CfaKfmin;
		demosiac_tun_cfg->cfa_eth_1.bits.cfa_eth0 = demosaic_attr->CfaEth0;
		demosiac_tun_cfg->cfa_eth_1.bits.cfa_eth1 = demosaic_attr->CfaEth1;
		demosiac_tun_cfg->cfa_eth_1.bits.cfa_eth2 = demosaic_attr->CfaEth2;
		demosiac_tun_cfg->cfa_eth_1.bits.cfa_dth = demosaic_attr->CfaDth;
	} else {
		demosiac_cfg->update = 0;
	}

	runtime->postprocess_updated = CVI_FALSE;

	return ret;
}
