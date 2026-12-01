/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_bnr_ctrl.c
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
#include "isp_bnr_ctrl.h"
#include "isp_mgr_buf.h"

static CVI_S32 isp_bnr_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_bnr_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_bnr_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_bnr_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_bnr_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl bnr_mod = {
	.init = isp_bnr_ctrl_init,
	.uninit = isp_bnr_ctrl_uninit,
	.suspend = isp_bnr_ctrl_suspend,
	.resume = isp_bnr_ctrl_resume,
	.ctrl = isp_bnr_ctrl_ctrl
};

static CVI_S32 isp_bnr_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_bnr_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_bnr_ctrl_process(VI_PIPE ViPipe);
static CVI_S32 isp_bnr_ctrl_postprocess(VI_PIPE ViPipe);

static CVI_S32 isp_bnr_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	struct isp_bnr_ctrl_runtime *runtime = _get_bnr_ctrl_runtime(ViPipe);

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_bnr_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_bnr_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_bnr_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_bnr_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_bnr_ctrl_runtime *runtime = _get_bnr_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_bnr_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassBnr;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassBnr = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_bnr_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_bnr_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_bnr_ctrl_process(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_bnr_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_bnr_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_bnr_ctrl_runtime *runtime = _get_bnr_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_BNR_ATTR_S *bnr_attr = NULL;
	const ISP_BNR_FILTER_ATTR_S *bnr_filter_attr = NULL;

	isp_bnr_ctrl_get_bnr_attr(ViPipe, &bnr_attr);
	isp_bnr_ctrl_get_bnr_filter_attr(ViPipe, &bnr_filter_attr);

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(bnr_attr->UpdateInterval, 1);

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0));

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	// No need to update parameters if disable. Because its meaningless
	if (!bnr_attr->Enable || runtime->is_module_bypass)
		return ret;

	if (bnr_attr->enOpType == OP_TYPE_MANUAL) {
		#define MANUAL(_attr, _param) \
		runtime->_attr._param = _attr->stManual._param

		MANUAL(bnr_attr, FilterKsize);
		MANUAL(bnr_attr, PreFilterStdThr1);
		MANUAL(bnr_attr, PreFilterStdThr2);
		for (CVI_U32 i = 0; i < BNR_WEIGHT_LUT_NUM; i++) {
			MANUAL(bnr_attr, GussianKernelWt[i]);
		}
		MANUAL(bnr_attr, NrBlendWt);
		for (CVI_U32 i = 0; i < BNR_BASE_LUT_NUM; i++) {
			MANUAL(bnr_filter_attr, Filter1GaussianCurve[i]);
			MANUAL(bnr_filter_attr, Filter2GaussianCurve[i]);
		}
		for (CVI_U32 i = 0; i < BNR_LUMA_LUT_NUM; i++) {
			MANUAL(bnr_filter_attr, Filter1LumaOffset[i]);
			MANUAL(bnr_filter_attr, Filter2LumaOffset[i]);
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

		AUTO(bnr_attr, FilterKsize, INTPLT_POST_ISO);
		AUTO(bnr_attr, PreFilterStdThr1, INTPLT_POST_ISO);
		AUTO(bnr_attr, PreFilterStdThr2, INTPLT_POST_ISO);
		AUTO_LUT_U8(bnr_attr, GussianKernelWt, BNR_WEIGHT_LUT_NUM);
		AUTO(bnr_attr, NrBlendWt, INTPLT_POST_ISO);
		AUTO_LUT_U16(bnr_filter_attr, Filter1GaussianCurve, BNR_BASE_LUT_NUM);
		AUTO_LUT_U16(bnr_filter_attr, Filter2GaussianCurve, BNR_BASE_LUT_NUM);
		AUTO_LUT_U16(bnr_filter_attr, Filter1LumaOffset, BNR_LUMA_LUT_NUM);
		AUTO_LUT_U16(bnr_filter_attr, Filter2LumaOffset, BNR_LUMA_LUT_NUM);

		#undef AUTO_LUT_U16
		#undef AUTO_LUT_U8
		#undef AUTO
	}

	// ParamIn

	runtime->bnr_param_in.attr = ISP_PTR_CAST_PTR(&runtime->bnr_filter_attr);
	// ParamOut

	runtime->process_updated = CVI_TRUE;

	return ret;
}

static CVI_S32 isp_bnr_ctrl_process(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_bnr_ctrl_runtime *runtime = _get_bnr_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (runtime->process_updated == CVI_FALSE)
		return ret;

#if 0
	isp_algo_bnr_main(
		(struct bnr_param_in *)&runtime->bnr_param_in,
		(struct bnr_param_out *)&runtime->bnr_param_out
	);
#endif

	runtime->process_updated = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_bnr_ctrl_postprocess(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_bnr_ctrl_runtime *runtime = _get_bnr_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_bnr_config *bnr_cfg =
		(struct sop_vip_isp_bnr_config *)&(post_addr->tun_cfg[tun_idx].bnr_cfg);

	struct sop_vip_isp_bnr_nlm_tun_cfg *nlm_burst_cfg = &(bnr_cfg->nlm_burst_cfg);
	struct sop_vip_isp_bnr_bf_tun_cfg *bf_burst_cfg = &(bnr_cfg->bf_burst_cfg);

	const ISP_BNR_ATTR_S *bnr_attr = NULL;
	const ISP_BNR_FILTER_ATTR_S *bnr_filter_attr = NULL;

	isp_bnr_ctrl_get_bnr_attr(ViPipe, &bnr_attr);
	isp_bnr_ctrl_get_bnr_filter_attr(ViPipe, &bnr_filter_attr);

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	if (is_postprocess_update == CVI_FALSE) {
		bnr_cfg->update = 0;
	} else {
		bnr_cfg->update = 1;
		bnr_cfg->u1_bnr_enable = bnr_attr->Enable && !runtime->is_module_bypass;
		bnr_cfg->u1_bnr_out_enable = 3;
		bnr_cfg->u1_bnr_bilat_th_en = bnr_attr->PreFilterEnable;
		bnr_cfg->u1_bnr_bilat_center_sel = bnr_attr->PreFilterModeSel;
		bnr_cfg->u2_bnr_debugmode = bnr_filter_attr->DebugMode;
		bnr_cfg->u1_bnr_filtmode = runtime->bnr_attr.FilterKsize;
		bnr_cfg->u10_bnr_bilat_th1 = runtime->bnr_attr.PreFilterStdThr1;
		bnr_cfg->u10_bnr_bilat_th2 = runtime->bnr_attr.PreFilterStdThr2;
		/* u5 field, valid range 0..16 (16 = bilat only); 17..31 underflows */
		bnr_cfg->u5_bnr_bilat_blend_w = MIN(runtime->bnr_attr.NrBlendWt, 16);

		memcpy(bnr_cfg->u5_bnr_sweight, runtime->bnr_attr.GussianKernelWt,
					sizeof(runtime->bnr_attr.GussianKernelWt));

		nlm_burst_cfg->bnr_20.bits.u10_bnr_rthnlm_r_lut_base_0 =
			runtime->bnr_filter_attr.Filter1GaussianCurve[0];
		nlm_burst_cfg->bnr_20.bits.u10_bnr_rthnlm_r_lut_base_1 =
			runtime->bnr_filter_attr.Filter1GaussianCurve[1];
		nlm_burst_cfg->bnr_24.bits.u10_bnr_rthnlm_r_lut_base_2 =
			runtime->bnr_filter_attr.Filter1GaussianCurve[2];
		nlm_burst_cfg->bnr_24.bits.u10_bnr_rthnlm_r_lut_base_3 =
			runtime->bnr_filter_attr.Filter1GaussianCurve[3];
		nlm_burst_cfg->bnr_28.bits.u10_bnr_rthnlm_r_lut_base_4 =
			runtime->bnr_filter_attr.Filter1GaussianCurve[4];
		nlm_burst_cfg->bnr_28.bits.u10_bnr_rthnlm_r_lut_base_5 =
			runtime->bnr_filter_attr.Filter1GaussianCurve[5];




		nlm_burst_cfg->bnr_50.bits.u10_bnr_rthnlm_r_lut_luma_0 =
			runtime->bnr_filter_attr.Filter1LumaOffset[0];
		nlm_burst_cfg->bnr_50.bits.u10_bnr_rthnlm_r_lut_luma_1 =
			runtime->bnr_filter_attr.Filter1LumaOffset[1];
		nlm_burst_cfg->bnr_54.bits.u10_bnr_rthnlm_r_lut_luma_2 =
			runtime->bnr_filter_attr.Filter1LumaOffset[2];
		nlm_burst_cfg->bnr_54.bits.u10_bnr_rthnlm_r_lut_luma_3 =
			runtime->bnr_filter_attr.Filter1LumaOffset[3];
		nlm_burst_cfg->bnr_58.bits.u10_bnr_rthnlm_r_lut_luma_4 =
			runtime->bnr_filter_attr.Filter1LumaOffset[4];
		nlm_burst_cfg->bnr_58.bits.u10_bnr_rthnlm_r_lut_luma_5 =
			runtime->bnr_filter_attr.Filter1LumaOffset[5];
		nlm_burst_cfg->bnr_5c.bits.u10_bnr_rthnlm_r_lut_luma_6 =
			runtime->bnr_filter_attr.Filter1LumaOffset[6];
		nlm_burst_cfg->bnr_5c.bits.u10_bnr_rthnlm_r_lut_luma_7 =
			runtime->bnr_filter_attr.Filter1LumaOffset[7];
		nlm_burst_cfg->bnr_60.bits.u10_bnr_rthnlm_r_lut_luma_8 =
			runtime->bnr_filter_attr.Filter1LumaOffset[8];
		nlm_burst_cfg->bnr_60.bits.u10_bnr_rthnlm_r_lut_luma_9 =
			runtime->bnr_filter_attr.Filter1LumaOffset[9];
		nlm_burst_cfg->bnr_64.bits.u10_bnr_rthnlm_r_lut_luma_10 =
			runtime->bnr_filter_attr.Filter1LumaOffset[10];
		nlm_burst_cfg->bnr_64.bits.u10_bnr_rthnlm_r_lut_luma_11 =
			runtime->bnr_filter_attr.Filter1LumaOffset[11];
		nlm_burst_cfg->bnr_68.bits.u10_bnr_rthnlm_r_lut_luma_12 =
			runtime->bnr_filter_attr.Filter1LumaOffset[12];
		nlm_burst_cfg->bnr_68.bits.u10_bnr_rthnlm_r_lut_luma_13 =
			runtime->bnr_filter_attr.Filter1LumaOffset[13];
		nlm_burst_cfg->bnr_6c.bits.u10_bnr_rthnlm_r_lut_luma_14 =
			runtime->bnr_filter_attr.Filter1LumaOffset[14];
		nlm_burst_cfg->bnr_6c.bits.u10_bnr_rthnlm_r_lut_luma_15 =
			runtime->bnr_filter_attr.Filter1LumaOffset[15];
		nlm_burst_cfg->bnr_70.bits.u10_bnr_rthnlm_r_lut_luma_16 =
			runtime->bnr_filter_attr.Filter1LumaOffset[16];




		bf_burst_cfg->bnr_e0.bits.u10_bnr_rthbf_r_lut_base_0 =
			runtime->bnr_filter_attr.Filter2GaussianCurve[0];
		bf_burst_cfg->bnr_e0.bits.u10_bnr_rthbf_r_lut_base_1 =
			runtime->bnr_filter_attr.Filter2GaussianCurve[1];
		bf_burst_cfg->bnr_e4.bits.u10_bnr_rthbf_r_lut_base_2 =
			runtime->bnr_filter_attr.Filter2GaussianCurve[2];
		bf_burst_cfg->bnr_e4.bits.u10_bnr_rthbf_r_lut_base_3 =
			runtime->bnr_filter_attr.Filter2GaussianCurve[3];
		bf_burst_cfg->bnr_e8.bits.u10_bnr_rthbf_r_lut_base_4 =
			runtime->bnr_filter_attr.Filter2GaussianCurve[4];
		bf_burst_cfg->bnr_e8.bits.u10_bnr_rthbf_r_lut_base_5 =
			runtime->bnr_filter_attr.Filter2GaussianCurve[5];




		bf_burst_cfg->bnr_110.bits.u10_bnr_rthbf_r_lut_luma_0 =
			runtime->bnr_filter_attr.Filter2LumaOffset[0];
		bf_burst_cfg->bnr_110.bits.u10_bnr_rthbf_r_lut_luma_1 =
			runtime->bnr_filter_attr.Filter2LumaOffset[1];
		bf_burst_cfg->bnr_114.bits.u10_bnr_rthbf_r_lut_luma_2 =
			runtime->bnr_filter_attr.Filter2LumaOffset[2];
		bf_burst_cfg->bnr_114.bits.u10_bnr_rthbf_r_lut_luma_3 =
			runtime->bnr_filter_attr.Filter2LumaOffset[3];
		bf_burst_cfg->bnr_118.bits.u10_bnr_rthbf_r_lut_luma_4 =
			runtime->bnr_filter_attr.Filter2LumaOffset[4];
		bf_burst_cfg->bnr_118.bits.u10_bnr_rthbf_r_lut_luma_5 =
			runtime->bnr_filter_attr.Filter2LumaOffset[5];
		bf_burst_cfg->bnr_11c.bits.u10_bnr_rthbf_r_lut_luma_6 =
			runtime->bnr_filter_attr.Filter2LumaOffset[6];
		bf_burst_cfg->bnr_11c.bits.u10_bnr_rthbf_r_lut_luma_7 =
			runtime->bnr_filter_attr.Filter2LumaOffset[7];
		bf_burst_cfg->bnr_120.bits.u10_bnr_rthbf_r_lut_luma_8 =
			runtime->bnr_filter_attr.Filter2LumaOffset[8];
		bf_burst_cfg->bnr_120.bits.u10_bnr_rthbf_r_lut_luma_9 =
			runtime->bnr_filter_attr.Filter2LumaOffset[9];
		bf_burst_cfg->bnr_124.bits.u10_bnr_rthbf_r_lut_luma_10 =
			runtime->bnr_filter_attr.Filter2LumaOffset[10];
		bf_burst_cfg->bnr_124.bits.u10_bnr_rthbf_r_lut_luma_11 =
			runtime->bnr_filter_attr.Filter2LumaOffset[11];
		bf_burst_cfg->bnr_128.bits.u10_bnr_rthbf_r_lut_luma_12 =
			runtime->bnr_filter_attr.Filter2LumaOffset[12];
		bf_burst_cfg->bnr_128.bits.u10_bnr_rthbf_r_lut_luma_13 =
			runtime->bnr_filter_attr.Filter2LumaOffset[13];
		bf_burst_cfg->bnr_12c.bits.u10_bnr_rthbf_r_lut_luma_14 =
			runtime->bnr_filter_attr.Filter2LumaOffset[14];
		bf_burst_cfg->bnr_12c.bits.u10_bnr_rthbf_r_lut_luma_15 =
			runtime->bnr_filter_attr.Filter2LumaOffset[15];
		bf_burst_cfg->bnr_130.bits.u10_bnr_rthbf_r_lut_luma_16 =
			runtime->bnr_filter_attr.Filter2LumaOffset[16];



	}

	runtime->postprocess_updated = CVI_FALSE;

	return ret;
}

