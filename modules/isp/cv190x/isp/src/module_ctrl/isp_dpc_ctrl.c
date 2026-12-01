/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_dpc_ctrl.c
 * Description:
 *
 */

#include <sys/time.h>
#include "cvi_comm_isp.h"
#include "isp_main_local.h"
#include "isp_debug.h"
#include "isp_defines.h"
#include "isp_ioctl.h"

#include "isp_tun_buf_ctrl.h"
#include "isp_interpolate.h"

#include "isp_dpc_ctrl.h"
#include "isp_algo_dpc.h"
#include "isp_mgr_buf.h"
#include "vi_tun_cfg.h"

static CVI_S32 isp_dpc_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_dpc_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_dpc_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_dpc_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_dpc_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl dpc_mod = {
	.init = isp_dpc_ctrl_init,
	.uninit = isp_dpc_ctrl_uninit,
	.suspend = isp_dpc_ctrl_suspend,
	.resume = isp_dpc_ctrl_resume,
	.ctrl = isp_dpc_ctrl_ctrl
};

static CVI_S32 isp_dpc_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_dpc_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
// static CVI_S32 isp_dpc_ctrl_process(VI_PIPE ViPipe);
static CVI_S32 isp_dpc_ctrl_postprocess(VI_PIPE ViPipe);

static CVI_S32 isp_dpc_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	struct isp_dpc_ctrl_runtime *runtime = _get_dpc_ctrl_runtime(ViPipe);

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_dpc_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_dpc_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_dpc_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_dpc_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_dpc_ctrl_runtime *runtime = _get_dpc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_dpc_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassDpc;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassDpc = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_dpc_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_dpc_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	#if 0
	ret = isp_dpc_ctrl_process(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;
	#endif

	ret = isp_dpc_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_dpc_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_dpc_ctrl_runtime *runtime = _get_dpc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_DP_DYNAMIC_ATTR_S *dpc_dynamic_attr = NULL;

	isp_dpc_ctrl_get_dp_dynamic_attr(ViPipe, &dpc_dynamic_attr);

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(dpc_dynamic_attr->UpdateInterval, 1);

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0));

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	// No need to update parameters if disable. Because its meaningless
	if (!dpc_dynamic_attr->Enable || runtime->is_module_bypass)
		return ret;

	if (dpc_dynamic_attr->enOpType == OP_TYPE_MANUAL) {
		#define MANUAL(_attr, _param) \
		runtime->_attr._param = _attr->stManual._param

		for (CVI_U8 i = 0; i < DP_THR_LUT_NUM; i++) {
			MANUAL(dpc_dynamic_attr, DarkDefectThresh[i]);
			MANUAL(dpc_dynamic_attr, BrightDefectThresh[i]);
		}

		MANUAL(dpc_dynamic_attr, DefectCnt1);
		MANUAL(dpc_dynamic_attr, DefectCnt2);
		MANUAL(dpc_dynamic_attr, AdvMode);
		MANUAL(dpc_dynamic_attr, AvgMode);

		#undef MANUAL
	} else {
		#define AUTO(_attr, _param, type) \
		runtime->_attr._param = INTERPOLATE_LINEAR(ViPipe, type, _attr->stAuto._param)
		#define AUTO_LUT_U16(_attr, _param, _len) \
		intrplt_line_u16(ViPipe, INTPLT_POST_ISO, &(_attr->stAuto._param[0][0]), \
				_len, runtime->_attr._param)

		AUTO_LUT_U16(dpc_dynamic_attr, DarkDefectThresh, DP_THR_LUT_NUM);
		AUTO_LUT_U16(dpc_dynamic_attr, BrightDefectThresh, DP_THR_LUT_NUM);

		AUTO(dpc_dynamic_attr, DefectCnt1, INTPLT_POST_ISO);
		AUTO(dpc_dynamic_attr, DefectCnt2, INTPLT_POST_ISO);
		AUTO(dpc_dynamic_attr, AdvMode, INTPLT_POST_ISO);
		AUTO(dpc_dynamic_attr, AvgMode, INTPLT_POST_ISO);

		#undef AUTO_LUT_U16
		#undef AUTO
	}


	runtime->process_updated = CVI_TRUE;

	UNUSED(algoResult);

	return ret;
}

#if 0
static CVI_S32 isp_dpc_ctrl_process(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_dpc_ctrl_runtime *runtime = _get_dpc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (runtime->process_updated == CVI_FALSE)
		return ret;

	ret = isp_algo_dpc_main(
		(struct dpc_param_in *)&runtime->dpc_param_in,
		(struct dpc_param_out *)&runtime->dpc_param_out
	);

	runtime->process_updated = CVI_FALSE;

	return ret;
}
#endif

static CVI_S32 isp_dpc_ctrl_postprocess(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_dpc_ctrl_runtime *runtime = _get_dpc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_dpc_config *dpc_cfg =
		(struct sop_vip_isp_dpc_config *)&(post_addr->tun_cfg[tun_idx].dpc_cfg);
	struct sop_vip_isp_dpc_tun_cfg *burst_cfg = &dpc_cfg->burst_cfg;

	const ISP_DP_DYNAMIC_ATTR_S *dpc_dynamic_attr = NULL;

	isp_dpc_ctrl_get_dp_dynamic_attr(ViPipe, &dpc_dynamic_attr);

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	if (is_postprocess_update == CVI_FALSE) {
		dpc_cfg->update = 0;
	} else {
		// TODO: check the dpc_enable, spc_enable
		dpc_cfg->update = 1;
		dpc_cfg->dpc_enable = dpc_dynamic_attr->Enable && !runtime->is_module_bypass;
		dpc_cfg->spc_enable = 0;

		burst_cfg->dark_threshold0.bits.dpc_outlier_dark_th0 = runtime->dpc_dynamic_attr.DarkDefectThresh[0];
		burst_cfg->dark_threshold0.bits.dpc_outlier_dark_th1 = runtime->dpc_dynamic_attr.DarkDefectThresh[1];
		burst_cfg->dark_threshold1.bits.dpc_outlier_dark_th2 = runtime->dpc_dynamic_attr.DarkDefectThresh[2];
		burst_cfg->dark_threshold1.bits.dpc_outlier_dark_th3 = runtime->dpc_dynamic_attr.DarkDefectThresh[3];
		burst_cfg->dark_threshold2.bits.dpc_outlier_dark_th4 = runtime->dpc_dynamic_attr.DarkDefectThresh[4];
		burst_cfg->bright_threshold0.bits.dpc_outlier_brit_th0 = runtime->dpc_dynamic_attr.BrightDefectThresh[0];
		burst_cfg->bright_threshold0.bits.dpc_outlier_brit_th1 = runtime->dpc_dynamic_attr.BrightDefectThresh[1];
		burst_cfg->bright_threshold1.bits.dpc_outlier_brit_th2 = runtime->dpc_dynamic_attr.BrightDefectThresh[2];
		burst_cfg->bright_threshold1.bits.dpc_outlier_brit_th3 = runtime->dpc_dynamic_attr.BrightDefectThresh[3];
		burst_cfg->bright_threshold2.bits.dpc_outlier_brit_th4 = runtime->dpc_dynamic_attr.BrightDefectThresh[4];
		burst_cfg->threshold_offset.bits.dpc_outlier_dark_th_ofs = dpc_dynamic_attr->DarkDefectThreshOffset;
		burst_cfg->threshold_offset.bits.dpc_outlier_brit_th_ofs = dpc_dynamic_attr->BrightDefectThreshOffset;

		burst_cfg->outlier_cnt.bits.dpc_outlier_cnt1 = runtime->dpc_dynamic_attr.DefectCnt1;
		burst_cfg->outlier_cnt.bits.dpc_outlier_cnt2 = runtime->dpc_dynamic_attr.DefectCnt2;

		burst_cfg->outlier_config.bits.dpc_outlier_adv_mode = runtime->dpc_dynamic_attr.AdvMode;
		burst_cfg->outlier_config.bits.dpc_outlier_avg_mode = runtime->dpc_dynamic_attr.AvgMode;
		burst_cfg->outlier_config.bits.dpc_outlier_weight = dpc_dynamic_attr->TransitionWeight;
	}

	runtime->postprocess_updated = CVI_FALSE;

	return ret;
}

