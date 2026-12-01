/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_dci_ctrl.c
 * Description:
 *
 */

#include <math.h>
#include "cvi_comm_isp.h"
#include "isp_dci_ctrl.h"
#include "isp_debug.h"
#include "isp_defines.h"
#include "isp_interpolate.h"
#include "isp_ioctl.h"
#include "isp_main_local.h"
#include "isp_mgr_buf.h"
#include "isp_sts_ctrl.h"
#include "isp_tun_buf_ctrl.h"

static CVI_S32 isp_dci_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_dci_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_dci_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_dci_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_dci_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl dci_mod = {
	.init = isp_dci_ctrl_init,
	.uninit = isp_dci_ctrl_uninit,
	.suspend = isp_dci_ctrl_suspend,
	.resume = isp_dci_ctrl_resume,
	.ctrl = isp_dci_ctrl_ctrl
};

static CVI_S32 isp_dci_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_dci_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_dci_ctrl_process(VI_PIPE ViPipe);
static CVI_S32 isp_dci_ctrl_postprocess(VI_PIPE ViPipe);

static CVI_S32 isp_dci_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	struct isp_dci_ctrl_runtime *runtime = _get_dci_ctrl_runtime(ViPipe);

	memset(runtime->cur_lut, 0, sizeof(CVI_U8) * DCI_GAMMA_NODE_NUM);
	memset(runtime->pre_lut, 0, sizeof(CVI_U16) * DCI_GAMMA_NODE_NUM);
	memset(runtime->out_lut, 0, sizeof(CVI_U8) * DCI_GAMMA_NODE_NUM);
	memset(&runtime->dciStatsInfoBuf, 0, sizeof(ISP_DCI_STATISTICS_S));
	runtime->reset_iir = CVI_TRUE;

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	isp_algo_dci_init();

	return ret;
}

static CVI_S32 isp_dci_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	UNUSED(ViPipe);

	isp_algo_dci_uninit();

	return ret;
}

static CVI_S32 isp_dci_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_dci_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_dci_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_dci_ctrl_runtime *runtime = _get_dci_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_dci_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassDci;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassDci = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_dci_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_dci_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_dci_ctrl_process(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_dci_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 _LinearInter(CVI_S16 v, CVI_S32 x0, CVI_S32 y0, CVI_S32 x1, CVI_S32 y1)
{
	CVI_S32 res;

	if (v <= x0)
		return y0;
	if (v >= x1)
		return y1;
	if ((x1 - x0) == 0)
		return y0;

	res = (CVI_S64)(y1 - y0) * (CVI_S64)(v - x0) / (x1 - x0) + y0;
	return res;
}

static CVI_S32 isp_dci_gamma_param_update(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_dci_ctrl_runtime *runtime = _get_dci_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_DCI_ATTR_S *dci_attr = NULL;
	const ISP_DCI_AUTO_GAMMA_ATTR_S *auto_gamma_attr = NULL;

	isp_dci_ctrl_get_dci_attr(ViPipe, &dci_attr);

	if (!dci_attr->Enable || runtime->is_module_bypass) {
		return CVI_SUCCESS;
	}

	if (dci_attr->CurveMode == DCI_CURVE_AUTO_GAMMA) {
		CVI_U16 i;
		CVI_S16 currentLV = algoResult->currentLV;

		isp_dci_ctrl_get_dci_auto_gamma_attr(ViPipe, &auto_gamma_attr);

		// When Current lv smaller than dci gamma min lv. Use Min Lv gamma.
		if ((currentLV <= auto_gamma_attr->GammaTab[0].Lv) || (auto_gamma_attr->GammaTabNum <= 1)) {
			for (i = 0; i < DCI_GAMMA_NODE_NUM; i++) {
				runtime->cur_lut[i] = auto_gamma_attr->GammaTab[0].Tbl[i];
			}
		// When Current lv bigger than dci gamma max lv. Use Max Lv gamma.
		} else if (currentLV >= auto_gamma_attr->GammaTab[auto_gamma_attr->GammaTabNum - 1].Lv) {
			for (i = 0; i < DCI_GAMMA_NODE_NUM; i++) {
				runtime->cur_lut[i] =
					auto_gamma_attr->GammaTab[auto_gamma_attr->GammaTabNum - 1].Tbl[i];
			}
		} else {
			// When Current lv between dci gamma min & max lv. interpolation.
			// Check gamma Lv interpolation used index
			CVI_U8 gammaIdx = 0;

			for (i = 1; i < auto_gamma_attr->GammaTabNum; i++) {
				if (currentLV <= auto_gamma_attr->GammaTab[i].Lv) {
					gammaIdx = i;
					break;
				}
			}
			// interpolation gamma.
			for (i = 0; i < DCI_GAMMA_NODE_NUM; i++) {
				runtime->cur_lut[i] = _LinearInter(currentLV,
					auto_gamma_attr->GammaTab[gammaIdx-1].Lv,
					auto_gamma_attr->GammaTab[gammaIdx-1].Tbl[i],
					auto_gamma_attr->GammaTab[gammaIdx].Lv,
					auto_gamma_attr->GammaTab[gammaIdx].Tbl[i]);
			}
		}
	}

	return ret;
}

static CVI_S32 isp_dci_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_dci_ctrl_runtime *runtime = _get_dci_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_DCI_ATTR_S *dci_attr = NULL;

	isp_dci_ctrl_get_dci_attr(ViPipe, &dci_attr);

	CVI_U32 speed = dci_attr->Speed;
	CVI_BOOL checkSkipDCIGenCurveStep = CVI_TRUE;

	if (dci_attr->Enable && !runtime->is_module_bypass) {
		if (runtime->reset_iir) {
			speed = 0;
			checkSkipDCIGenCurveStep = CVI_FALSE;
			runtime->reset_iir = CVI_FALSE;
		}
	} else {
		runtime->reset_iir = CVI_TRUE;
	}

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(dci_attr->UpdateInterval, 1);
	CVI_U8 frame_delay = (intvl < speed) ? 1 : (intvl / MAX(speed, 1));

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % frame_delay) == 0));

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	// No need to update parameters if disable. Because its meaningless
	if (!dci_attr->Enable || runtime->is_module_bypass)
		return ret;

	// ParamIn
	ISP_DCI_STATISTICS_S *dci_sts_attr = NULL;

	isp_sts_ctrl_get_dci_sts(ViPipe, &dci_sts_attr);

	runtime->dci_param_in.pHist = ISP_PTR_CAST_PTR(dci_sts_attr->hist);
	runtime->dci_param_in.curLut = ISP_PTR_CAST_PTR(runtime->cur_lut);
	runtime->dci_param_in.preLut = ISP_PTR_CAST_PTR(runtime->pre_lut);
	runtime->dci_param_in.mode = dci_attr->CurveMode;
	runtime->dci_param_in.speed = speed;
	runtime->dci_param_in.strength = dci_attr->DciStrength;
	/* 100 makes the histogram split in isp_algo_dci.c degenerate
	 * (count > total is never true, so the curve collapses to n/2).
	 * Treat 100 as the strongest usable setting, i.e. 99.
	 */
	runtime->dci_param_in.dehazeLight =
		(dci_attr->DehazeLight > 99) ? 99 : dci_attr->DehazeLight;
	runtime->dci_param_in.dehazeStrength = dci_attr->DehazeStrength;
	memcpy(runtime->dci_param_in.dehazeLut, dci_attr->DehazeLut, sizeof(dci_attr->DehazeLut));
	runtime->dci_param_in.bUpdateCurve = CVI_TRUE;

	// ParamOut
	runtime->dci_param_out.outLut = ISP_PTR_CAST_PTR(runtime->out_lut);

	if (checkSkipDCIGenCurveStep) {
		CVI_U32 threshold = (0xFF - dci_attr->Sensitivity) << 4;
		CVI_U32 diff;

		runtime->dci_param_in.bUpdateCurve = CVI_FALSE;
		for (CVI_U32 i = 0 ; i < DCI_HIST_BINS_NUM; i++) {
			if (runtime->dciStatsInfoBuf.hist[i] >= dci_sts_attr->hist[i])
				diff = runtime->dciStatsInfoBuf.hist[i] - dci_sts_attr->hist[i];
			else
				diff = dci_sts_attr->hist[i] - runtime->dciStatsInfoBuf.hist[i];

			if (diff > threshold) {
				memcpy(&runtime->dciStatsInfoBuf, dci_sts_attr, sizeof(*dci_sts_attr));
				runtime->dci_param_in.bUpdateCurve = CVI_TRUE;
				break;
			}
		}
	} else {
		memcpy(&runtime->dciStatsInfoBuf, dci_sts_attr, sizeof(*dci_sts_attr));
	}

	isp_dci_gamma_param_update(ViPipe, algoResult);

	runtime->process_updated = CVI_TRUE;

	return ret;
}

static CVI_S32 isp_dci_ctrl_process(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_dci_ctrl_runtime *runtime = _get_dci_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (runtime->process_updated == CVI_FALSE)
		return ret;

	ret = isp_algo_dci_main((struct dci_param_in *)&runtime->dci_param_in,
							(struct dci_param_out *)&runtime->dci_param_out);

	runtime->process_updated = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_dci_ctrl_postprocess(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_dci_ctrl_runtime *runtime = _get_dci_ctrl_runtime(ViPipe);

	const ISP_DCI_ATTR_S *dci_attr = NULL;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	isp_dci_ctrl_get_dci_attr(ViPipe, &dci_attr);

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_dci_config *dci_cfg =
		(struct sop_vip_isp_dci_config *)&(post_addr->tun_cfg[tun_idx].dci_cfg);

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	if (is_postprocess_update == CVI_FALSE) {
		dci_cfg->update = 0;
	} else {
		dci_cfg->update = 1;
		dci_cfg->dci_enable = dci_attr->Enable && !runtime->is_module_bypass;

		for (int i = 0; i < DCI_GAMMA_NODE_NUM; ++i) {
			dci_cfg->dci_ygamma_curve[i] = runtime->out_lut[i];
		}

		dci_cfg->dci_histsample_step = 1;
		dci_cfg->dci_roi_enable = 1;
		dci_cfg->dci_roi_start_x = 0;
		dci_cfg->dci_roi_start_y = 0;
		dci_cfg->dci_roi_width = 255;
		dci_cfg->dci_roi_height = 255;
	}

	runtime->postprocess_updated = CVI_FALSE;

	return ret;
}

