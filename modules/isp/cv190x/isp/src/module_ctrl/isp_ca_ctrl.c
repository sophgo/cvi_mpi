/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_ca_ctrl.c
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
#include "isp_sts_ctrl.h"

#include "isp_ca_ctrl.h"
#include "isp_mgr_buf.h"

static CVI_S32 isp_ca_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_ca_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_ca_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_ca_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_ca_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl ca_mod = {
	.init = isp_ca_ctrl_init,
	.uninit = isp_ca_ctrl_uninit,
	.suspend = isp_ca_ctrl_suspend,
	.resume = isp_ca_ctrl_resume,
	.ctrl = isp_ca_ctrl_ctrl
};

static CVI_S32 isp_ca_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_ca_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_ca_ctrl_process(VI_PIPE ViPipe);
static CVI_S32 isp_ca_ctrl_postprocess(VI_PIPE ViPipe);

static CVI_S32 isp_ca_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ca_ctrl_runtime *runtime = _get_ca_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_ca_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_ca_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_ca_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_ca_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ca_ctrl_runtime *runtime = _get_ca_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_ca_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassCa;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassCa = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_ca_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_ca_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_ca_ctrl_process(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_ca_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_ca_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ca_ctrl_runtime *runtime = _get_ca_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_CA_ATTR_S *ca_attr = NULL;

	isp_ca_ctrl_get_ca_attr(ViPipe, &ca_attr);

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(ca_attr->UpdateInterval, 1);

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0));

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	// No need to update parameters if disable. Because its meaningless
	if (!ca_attr->Enable || runtime->is_module_bypass)
		return ret;

	if (ca_attr->enOpType == OP_TYPE_MANUAL) {
		#define MANUAL(_attr, _param) \
		runtime->_attr._param = _attr->stManual._param

		MANUAL(ca_attr, ISORatio);
		for (CVI_U32 idx = 0 ; idx < CA_LUT_NUM ; idx++) {
			MANUAL(ca_attr, YRatioLut[idx]);
		}

		#undef MANUAL
	} else {
		#define AUTO(_attr, _param, type) \
		runtime->_attr._param = INTERPOLATE_LINEAR(ViPipe, type, _attr->stAuto._param)
		#define AUTO_LUT_U16(_attr, _param, _len) \
		intrplt_line_u16(ViPipe, INTPLT_POST_ISO, &(_attr->stAuto._param[0][0]), \
				_len, runtime->_attr._param)

		AUTO(ca_attr, ISORatio, INTPLT_POST_ISO);
		AUTO_LUT_U16(ca_attr, YRatioLut, CA_LUT_NUM);

		#undef AUTO_LUT_U16
		#undef AUTO
	}

	// ParamIn
	// ParamOut

	runtime->process_updated = CVI_TRUE;

	return ret;
}

static CVI_S32 isp_ca_ctrl_process(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ca_ctrl_runtime *runtime = _get_ca_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (runtime->process_updated == CVI_FALSE)
		return ret;

	isp_algo_ca_main(
		(struct ca_param_in *)&runtime->ca_param_in,
		(struct ca_param_out *)&runtime->ca_param_out
	);

	runtime->process_updated = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_ca_ctrl_postprocess(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ca_ctrl_runtime *runtime = _get_ca_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_cacp_config *cacp_cfg =
		(struct sop_vip_isp_cacp_config *)&(post_addr->tun_cfg[tun_idx].cacp_cfg);

	const ISP_CA_ATTR_S *ca_attr = NULL;

	isp_ca_ctrl_get_ca_attr(ViPipe, &ca_attr);

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	if (is_postprocess_update == CVI_FALSE) {
		cacp_cfg->update = 0;
	} else {
		cacp_cfg->update = 1;
		cacp_cfg->enable = ca_attr->Enable && !runtime->is_module_bypass;
		cacp_cfg->mode = ca_attr->CaCpMode;
		cacp_cfg->iso_ratio = runtime->ca_attr.ISORatio;

		if (ca_attr->CaCpMode == 0) {
			memcpy(cacp_cfg->ca_y_ratio_lut, runtime->ca_attr.YRatioLut, sizeof(CVI_U16) * CA_LUT_NUM);
		} else {
			memcpy(cacp_cfg->cp_y_lut, ca_attr->CPLutY, sizeof(CVI_U8) * CA_LUT_NUM);
			memcpy(cacp_cfg->cp_u_lut, ca_attr->CPLutU, sizeof(CVI_U8) * CA_LUT_NUM);
			memcpy(cacp_cfg->cp_v_lut, ca_attr->CPLutV, sizeof(CVI_U8) * CA_LUT_NUM);
		}
	}

	runtime->postprocess_updated = CVI_FALSE;

	return ret;
}

