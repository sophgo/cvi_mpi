/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_ca2_ctrl.c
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

#include "isp_ca2_ctrl.h"
#include "isp_mgr_buf.h"

#include "isp_ccm_ctrl.h"

static CVI_S32 isp_ca2_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_ca2_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_ca2_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_ca2_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_ca2_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl ca2_mod = {
	.init = isp_ca2_ctrl_init,
	.uninit = isp_ca2_ctrl_uninit,
	.suspend = isp_ca2_ctrl_suspend,
	.resume = isp_ca2_ctrl_resume,
	.ctrl = isp_ca2_ctrl_ctrl
};

static CVI_S32 isp_ca2_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_ca2_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_ca2_ctrl_process(VI_PIPE ViPipe);
static CVI_S32 isp_ca2_ctrl_postprocess(VI_PIPE ViPipe);

static CVI_S32 isp_ca2_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ca2_ctrl_runtime *runtime = _get_ca2_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_ca2_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);
	return ret;
}

static CVI_S32 isp_ca2_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_ca2_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_ca2_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ca2_ctrl_runtime *runtime = _get_ca2_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_ca2_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassCa2;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassCa2 = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_ca2_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_ca2_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_ca2_ctrl_process(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_ca2_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_ca2_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ca2_ctrl_runtime *runtime = _get_ca2_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_CA2_ATTR_S *ca2_attr = NULL;

	isp_ca2_ctrl_get_ca2_attr(ViPipe, &ca2_attr);

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(ca2_attr->UpdateInterval, 1);

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0));

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	// No need to update parameters if disable. Because its meaningless
	if (!ca2_attr->Enable || runtime->is_module_bypass)
		return ret;

	if (ca2_attr->enOpType == OP_TYPE_MANUAL) {
		#define MANUAL(_attr, _param) \
		runtime->_attr._param = _attr->stManual._param

		for (CVI_U32 idx = 0 ; idx < CA_LITE_NODE ; idx++) {
			MANUAL(ca2_attr, Ca2In[idx]);
			MANUAL(ca2_attr, Ca2Out[idx]);
		}

		#undef MANUAL
	} else {
		#define AUTO(_attr, _param, type) \
		runtime->_attr._param = INTERPOLATE_LINEAR(ViPipe, type, _attr->stAuto._param)
		#define AUTO_LUT_U8(_attr, _param, _len) \
		intrplt_line_u8(ViPipe, INTPLT_POST_ISO, &(_attr->stAuto._param[0][0]), \
				_len, runtime->_attr._param)
		#define AUTO_LUT_U16(_attr, _param, _len) \
		intrplt_line_u16(ViPipe, INTPLT_POST_ISO, &(_attr->stAuto._param[0][0]), \
				_len, runtime->_attr._param)

		AUTO_LUT_U8(ca2_attr, Ca2In, CA_LITE_NODE);
		AUTO_LUT_U16(ca2_attr, Ca2Out, CA_LITE_NODE);

		#undef AUTO_LUT_U16
		#undef AUTO_LUT_U8
		#undef AUTO
	}

	// ParamIn
	runtime->ca2_param_in.Ca2In = ISP_PTR_CAST_PTR(runtime->ca2_attr.Ca2In);
	runtime->ca2_param_in.Ca2Out = ISP_PTR_CAST_PTR(runtime->ca2_attr.Ca2Out);
	// ParamOut

	runtime->process_updated = CVI_TRUE;

	return ret;
}

static CVI_S32 isp_ca2_ctrl_process(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ca2_ctrl_runtime *runtime = _get_ca2_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (runtime->process_updated == CVI_FALSE)
		return ret;

	isp_algo_ca2_main(
		(struct ca2_param_in *)&runtime->ca2_param_in,
		(struct ca2_param_out *)&runtime->ca2_param_out
	);

	runtime->process_updated = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_ca2_ctrl_postprocess(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ca2_ctrl_runtime *runtime = _get_ca2_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_ca2_config *ca2_cfg =
		(struct sop_vip_isp_ca2_config *)&(post_addr->tun_cfg[tun_idx].ca2_cfg);

	const ISP_CA2_ATTR_S *ca2_attr = NULL;

	isp_ca2_ctrl_get_ca2_attr(ViPipe, &ca2_attr);

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	if (is_postprocess_update == CVI_FALSE) {
		ca2_cfg->update = 0;
	} else {
		ca2_cfg->update = 1;
		ca2_cfg->enable = ca2_attr->Enable && !runtime->is_module_bypass;

		// memcpy(ca2_cfg->lut_in, runtime->ca2_attr.Ca2In, sizeof(CVI_U8) * CA_LITE_NODE);
		for (CVI_U32 i = 0 ; i < CA_LITE_NODE ; i++)
			ca2_cfg->lut_in[i] = runtime->ca2_attr.Ca2In[i];
		memcpy(ca2_cfg->lut_out, runtime->ca2_attr.Ca2Out, sizeof(CVI_U16) * CA_LITE_NODE);
		/* Ca2Slope is s12 two's complement, write into the 12-bit slope field */
		for (CVI_U32 i = 0 ; i < CA_LITE_NODE - 1 ; i++) {
			CVI_S32 slope = runtime->ca2_param_out.Ca2Slope[i];

			ca2_cfg->lut_slp[i] = (CVI_U32)slope & 0xFFF;
		}
	}

	runtime->postprocess_updated = CVI_FALSE;
	return ret;
}

