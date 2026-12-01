/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_blc_ctrl.c
 * Description:
 *
 */

#include <math.h>
#include "cvi_comm_isp.h"

#include "isp_main_local.h"
#include "isp_debug.h"
#include "isp_defines.h"
#include "isp_interpolate.h"
#include "isp_blc_ctrl.h"
#include "isp_mgr_buf.h"

#include "isp_tun_buf_ctrl.h"
#include "vi_tun_cfg.h"

// SOC dependent
#define BLC_DATA_RANGE					(4095)		// 12bit
#define BLC_DATA_RANGE_WITH_GAIN_BASE	(4193280)	// 0xFFF * 1024 (1x)
#define BLC_GAIN_MIN					(1024)
#define BLC_GAIN_MAX					(65535)

static CVI_S32 isp_blc_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_blc_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_blc_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_blc_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_blc_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl blc_mod = {
	.init = isp_blc_ctrl_init,
	.uninit = isp_blc_ctrl_uninit,
	.suspend = isp_blc_ctrl_suspend,
	.resume = isp_blc_ctrl_resume,
	.ctrl = isp_blc_ctrl_ctrl
};

enum BLC_ID {
	BLC_ID_PRE0_FE_LE,
	BLC_ID_PRE0_FE_SE,
	BLC_ID_PRE1_FE_LE,
	BLC_ID_PRE1_FE_SE,
	BLC_ID_PRE2_FE_LE,
	BLC_ID_MAX
};

static CVI_S32 isp_blc_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_blc_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
// static CVI_S32 isp_blc_ctrl_process(VI_PIPE ViPipe);
static CVI_S32 isp_blc_ctrl_postprocess(VI_PIPE ViPipe);
static CVI_VOID isp_blc_ctrl_set_blc_attr_default(VI_PIPE ViPipe);

static CVI_S32 isp_blc_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	struct isp_blc_ctrl_runtime *runtime = _get_blc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	isp_blc_ctrl_set_blc_attr_default(ViPipe);

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_blc_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_blc_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_blc_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_blc_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_blc_ctrl_runtime *runtime = _get_blc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_blc_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassBlc;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassBlc = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_blc_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_blc_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	#if 0
	ret = isp_blc_ctrl_process(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;
	#endif

	ret = isp_blc_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_blc_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_blc_ctrl_runtime *runtime = _get_blc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_BLACK_LEVEL_ATTR_S *blc_attr = NULL;

	isp_blc_ctrl_get_black_level_attr(ViPipe, &blc_attr);

	const ISP_LOCAL_BLACK_LEVEL_ATTR_S *lblc_attr = NULL;

	isp_blc_ctrl_get_local_black_level_attr(ViPipe, &lblc_attr);

	if (lblc_attr->LblcEnable) {
		if (blc_attr->enOpType == OP_TYPE_MANUAL)
			runtime->lblc_comp_level = lblc_attr->stManual.CompLevel;
		else
			runtime->lblc_comp_level = INTERPOLATE_LINEAR(ViPipe, INTPLT_PRE_BLCISO,
				lblc_attr->stAuto.CompLevel);
	}

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(blc_attr->UpdateInterval, 1);

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0));

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	// No need to update parameters if disable. Because its meaningless
	if (runtime->is_module_bypass)
		return ret;

	if (blc_attr->enOpType == OP_TYPE_MANUAL) {
	#define MANUAL(_prefix, _attr, _param) \
	runtime->_prefix##_##_attr[ISP_BLC_EXP_LE]._param \
	= runtime->_prefix##_##_attr[ISP_BLC_EXP_SE]._param \
	= _attr->stManual._param

		MANUAL(post, blc_attr, OffsetR);
		MANUAL(post, blc_attr, OffsetGr);
		MANUAL(post, blc_attr, OffsetGb);
		MANUAL(post, blc_attr, OffsetB);
		MANUAL(post, blc_attr, OffsetR2);
		MANUAL(post, blc_attr, OffsetGr2);
		MANUAL(post, blc_attr, OffsetGb2);
		MANUAL(post, blc_attr, OffsetB2);

	#undef MANUAL
	} else {
	#define AUTO(_prefix, _attr, _param, type) \
	runtime->_prefix##_##_attr[ISP_BLC_EXP_LE]._param \
	= runtime->_prefix##_##_attr[ISP_BLC_EXP_SE]._param \
	= INTERPOLATE_LINEAR(ViPipe, type, _attr->stAuto._param)

		AUTO(post, blc_attr, OffsetR, INTPLT_POST_BLCISO);
		AUTO(post, blc_attr, OffsetGr, INTPLT_POST_BLCISO);
		AUTO(post, blc_attr, OffsetGb, INTPLT_POST_BLCISO);
		AUTO(post, blc_attr, OffsetB, INTPLT_POST_BLCISO);
		AUTO(post, blc_attr, OffsetR2, INTPLT_POST_BLCISO);
		AUTO(post, blc_attr, OffsetGr2, INTPLT_POST_BLCISO);
		AUTO(post, blc_attr, OffsetGb2, INTPLT_POST_BLCISO);
		AUTO(post, blc_attr, OffsetB2, INTPLT_POST_BLCISO);

	#undef AUTO
	}

	// single sensor be post sbm on, dual sensor be post online,
	// so be post param effect together
	CVI_U32 au32IspPostDgain[ISP_BLC_EXP_MAX];

	au32IspPostDgain[ISP_BLC_EXP_LE] = algoResult->u32IspPostDgain;
	au32IspPostDgain[ISP_BLC_EXP_SE] = algoResult->u32IspPostDgainSE;


	for (CVI_U32 u32ExpIdx = 0; u32ExpIdx < ISP_BLC_EXP_MAX; ++u32ExpIdx) {
		CVI_U32 u32IspDGain = au32IspPostDgain[u32ExpIdx];
		CVI_U32 u32NormGain;

		if (runtime->post_blc_attr[u32ExpIdx].OffsetR < BLC_DATA_RANGE) {
			u32NormGain = round((float)BLC_DATA_RANGE_WITH_GAIN_BASE
				/ (float)(BLC_DATA_RANGE - runtime->post_blc_attr[u32ExpIdx].OffsetR));
			u32NormGain = MINMAX(u32NormGain, BLC_GAIN_MIN, BLC_GAIN_MAX);
		} else {
			u32NormGain = BLC_GAIN_MAX;
		}
		runtime->post_blc_attr[u32ExpIdx].NgainR = u32NormGain;
		runtime->post_blc_attr[u32ExpIdx].DgainR = u32IspDGain;

		if (runtime->post_blc_attr[u32ExpIdx].OffsetGr < BLC_DATA_RANGE) {
			u32NormGain = round((float)BLC_DATA_RANGE_WITH_GAIN_BASE
				/ (float)(BLC_DATA_RANGE - runtime->post_blc_attr[u32ExpIdx].OffsetGr));
			u32NormGain = MINMAX(u32NormGain, BLC_GAIN_MIN, BLC_GAIN_MAX);
		} else {
			u32NormGain = BLC_GAIN_MAX;
		}
		runtime->post_blc_attr[u32ExpIdx].NgainGr = u32NormGain;
		runtime->post_blc_attr[u32ExpIdx].DgainGr = u32IspDGain;

		if (runtime->post_blc_attr[u32ExpIdx].OffsetGb < BLC_DATA_RANGE) {
			u32NormGain = round((float)BLC_DATA_RANGE_WITH_GAIN_BASE
				/ (float)(BLC_DATA_RANGE - runtime->post_blc_attr[u32ExpIdx].OffsetGb));
			u32NormGain = MINMAX(u32NormGain, BLC_GAIN_MIN, BLC_GAIN_MAX);
		} else {
			u32NormGain = BLC_GAIN_MAX;
		}
		runtime->post_blc_attr[u32ExpIdx].NgainGb = u32NormGain;
		runtime->post_blc_attr[u32ExpIdx].DgainGb = u32IspDGain;

		if (runtime->post_blc_attr[u32ExpIdx].OffsetB < BLC_DATA_RANGE) {
			u32NormGain = round((float)BLC_DATA_RANGE_WITH_GAIN_BASE
				/ (float)(BLC_DATA_RANGE - runtime->post_blc_attr[u32ExpIdx].OffsetB));
			u32NormGain = MINMAX(u32NormGain, BLC_GAIN_MIN, BLC_GAIN_MAX);
		} else {
			u32NormGain = BLC_GAIN_MAX;
		}
		runtime->post_blc_attr[u32ExpIdx].NgainB = u32NormGain;
		runtime->post_blc_attr[u32ExpIdx].DgainB = u32IspDGain;
	}
	runtime->process_updated = CVI_TRUE;

	return ret;
}

#if 0
static CVI_S32 isp_blc_ctrl_process(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_blc_ctrl_runtime *runtime = _get_blc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (runtime->process_updated == CVI_FALSE)
		return ret;

	ret = isp_algo_blc_main(
		(struct blc_param_in *)&runtime->blc_param_in,
		(struct blc_param_out *)&runtime->blc_param_out
	);

	runtime->process_updated = CVI_FALSE;

	return ret;
}
#endif

static CVI_S32 isp_blc_ctrl_postprocess(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_U32 ret = CVI_SUCCESS;
	struct isp_blc_ctrl_runtime *runtime = _get_blc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_BLACK_LEVEL_ATTR_S *blc_attr = NULL;

	isp_blc_ctrl_get_black_level_attr(ViPipe, &blc_attr);

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	// lblc
	struct sop_vip_isp_lblc_config *lblc_cfg =
		(struct sop_vip_isp_lblc_config *)&(post_addr->tun_cfg[tun_idx].lblc_cfg);
	const ISP_LOCAL_BLACK_LEVEL_ATTR_S *lblc_attr = NULL;

	isp_blc_ctrl_get_local_black_level_attr(ViPipe, &lblc_attr);

	if (runtime->postprocess_updated == CVI_FALSE) {
		lblc_cfg->update = 0;
	} else {
		lblc_cfg->update = 1;
		/* Both ob_enable and lbc_enable are controlled by LblcEnable.
		 * WARNING: ob_enable=1 && lbc_enable=0 will cause black screen.
		 */
		lblc_cfg->ob_enable =
		lblc_cfg->lbc_enable = lblc_attr->LblcEnable;
		lblc_cfg->comp_level = runtime->lblc_comp_level;
		lblc_cfg->ob_r = runtime->post_blc_attr[0].OffsetR;
		lblc_cfg->ob_gr = runtime->post_blc_attr[0].OffsetGr;
		lblc_cfg->ob_gb = runtime->post_blc_attr[0].OffsetGb;
		lblc_cfg->ob_b = runtime->post_blc_attr[0].OffsetB;
	}

	/* If local BLC is enabled, force later BLC offsets to 0 to avoid conflict */
	if (lblc_attr->LblcEnable) {
		runtime->post_blc_attr[0].OffsetR = 0;
		runtime->post_blc_attr[0].OffsetGr = 0;
		runtime->post_blc_attr[0].OffsetGb = 0;
		runtime->post_blc_attr[0].OffsetB = 0;
	}

	// ae
	struct sop_vip_isp_ae_config *ae_cfg =
		(struct sop_vip_isp_ae_config *)&(post_addr->tun_cfg[tun_idx].ae_cfg);

	ae_cfg->ae_blc_enable = 1;

	ae_cfg->ae_blc_offset_r =
		runtime->post_blc_attr[0].OffsetR;
	ae_cfg->ae_blc_offset_gr =
		runtime->post_blc_attr[0].OffsetGr;
	ae_cfg->ae_blc_offset_gb =
		runtime->post_blc_attr[0].OffsetGb;
	ae_cfg->ae_blc_offset_b =
		runtime->post_blc_attr[0].OffsetB;

	ae_cfg->ae_blc_gain_r =
		APPLY_ISP_DGAIN(runtime->post_blc_attr[0].NgainR,
				runtime->post_blc_attr[0].DgainR);
	ae_cfg->ae_blc_gain_gr =
		APPLY_ISP_DGAIN(runtime->post_blc_attr[0].NgainGr,
				runtime->post_blc_attr[0].DgainGr);
	ae_cfg->ae_blc_gain_gb =
		APPLY_ISP_DGAIN(runtime->post_blc_attr[0].NgainGb,
				runtime->post_blc_attr[0].DgainGb);
	ae_cfg->ae_blc_gain_b =
		APPLY_ISP_DGAIN(runtime->post_blc_attr[0].NgainB,
				runtime->post_blc_attr[0].DgainB);

	// wbg
	struct sop_vip_isp_wbg_config *wbg_cfg =
		(struct sop_vip_isp_wbg_config *)&(post_addr->tun_cfg[tun_idx].wbg_cfg);
	struct sop_vip_blc_dg_wb_tun_cfg *burst_cfg = &wbg_cfg->burst_cfg;

	wbg_cfg->blc_le_enable = blc_attr->Enable && !runtime->is_module_bypass;

	burst_cfg->blc_le_offset0.bits.blc_le_offset_r = runtime->post_blc_attr[0].OffsetR;
	burst_cfg->blc_le_offset0.bits.blc_le_offset_gr = runtime->post_blc_attr[0].OffsetGr;
	burst_cfg->blc_le_offset1.bits.blc_le_offset_gb = runtime->post_blc_attr[0].OffsetGb;
	burst_cfg->blc_le_offset1.bits.blc_le_offset_b = runtime->post_blc_attr[0].OffsetB;

	burst_cfg->blc_le_offset_2nd0.bits.blc_le_2ndoffset_r = runtime->post_blc_attr[0].OffsetR2;
	burst_cfg->blc_le_offset_2nd0.bits.blc_le_2ndoffset_gr = runtime->post_blc_attr[0].OffsetGr2;
	burst_cfg->blc_le_offset_2nd1.bits.blc_le_2ndoffset_gb = runtime->post_blc_attr[0].OffsetGb2;
	burst_cfg->blc_le_offset_2nd1.bits.blc_le_2ndoffset_b = runtime->post_blc_attr[0].OffsetB2;

	burst_cfg->blc_le_gain0.bits.blc_le_gain_r = runtime->post_blc_attr[0].DgainR;
	burst_cfg->blc_le_gain0.bits.blc_le_gain_gr = runtime->post_blc_attr[0].DgainGr;
	burst_cfg->blc_le_gain1.bits.blc_le_gain_gb = runtime->post_blc_attr[0].DgainGb;
	burst_cfg->blc_le_gain1.bits.blc_le_gain_b = runtime->post_blc_attr[0].DgainB;

	burst_cfg->blc_le_normgain0.bits.blc_le_normgain_r = runtime->post_blc_attr[0].NgainR;
	burst_cfg->blc_le_normgain0.bits.blc_le_normgain_gr = runtime->post_blc_attr[0].NgainGr;
	burst_cfg->blc_le_normgain1.bits.blc_le_normgain_gb = runtime->post_blc_attr[0].NgainGb;
	burst_cfg->blc_le_normgain1.bits.blc_le_normgain_b = runtime->post_blc_attr[0].NgainB;

	// af
	struct sop_vip_isp_af_config *af_cfg =
		(struct sop_vip_isp_af_config *)&(post_addr->tun_cfg[tun_idx].af_cfg);

	af_cfg->af_blc_enable = blc_attr->Enable && !runtime->is_module_bypass;
	af_cfg->af_blc_offset_r = runtime->post_blc_attr[0].OffsetR;
	af_cfg->af_blc_offset_gr = runtime->post_blc_attr[0].OffsetGr;
	af_cfg->af_blc_offset_gb = runtime->post_blc_attr[0].OffsetGb;
	af_cfg->af_blc_offset_b = runtime->post_blc_attr[0].OffsetB;

	af_cfg->af_blc_gain_r = runtime->post_blc_attr[0].DgainR;
	af_cfg->af_blc_gain_gr = runtime->post_blc_attr[0].DgainGr;
	af_cfg->af_blc_gain_gb = runtime->post_blc_attr[0].DgainGb;
	af_cfg->af_blc_gain_b = runtime->post_blc_attr[0].DgainB;

	// lscr
	struct sop_vip_isp_lscr_config *lscr_cfg =
		(struct sop_vip_isp_lscr_config *)&(post_addr->tun_cfg[tun_idx].lscr_cfg);

	lscr_cfg->blc_enable = 0;
	//lscr_cfg->blc_offset_r = runtime->post_blc_attr[0].OffsetR;
	//lscr_cfg->blc_offset_gr = runtime->post_blc_attr[0].OffsetGr;
	//lscr_cfg->blc_offset_gb = runtime->post_blc_attr[0].OffsetGb;
	//lscr_cfg->blc_offset_b = runtime->post_blc_attr[0].OffsetB;

	// lsc
	struct sop_vip_isp_lsc_config *lsc_cfg =
		(struct sop_vip_isp_lsc_config *)&(post_addr->tun_cfg[tun_idx].lsc_cfg);

	lsc_cfg->blc_offset_r = runtime->post_blc_attr[0].OffsetR;
	lsc_cfg->blc_offset_gr = runtime->post_blc_attr[0].OffsetGr;
	lsc_cfg->blc_offset_gb = runtime->post_blc_attr[0].OffsetGb;
	lsc_cfg->blc_offset_b = runtime->post_blc_attr[0].OffsetB;

	runtime->postprocess_updated = CVI_FALSE;

	return ret;
}

static CVI_VOID isp_blc_ctrl_set_blc_attr_default(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("(%d)\n", ViPipe);

	ISP_BLACK_LEVEL_ATTR_S attr = {0};
	ISP_BLACK_LEVEL_ATTR_S *snsBlcAddr;

	INIT_V(attr, Enable, 1);
	INIT_V(attr, enOpType, 0);
	INIT_V(attr, UpdateInterval, 1);
	INIT_A(attr, OffsetR, 240,
	240, 240, 240, 240, 240, 240, 239, 238, 238, 233, 255, 336, 524, 917, 1014, 1010
	);
	INIT_A(attr, OffsetGr, 240,
	240, 240, 240, 240, 240, 240, 239, 238, 238, 234, 255, 338, 527, 922, 1023, 1014
	);
	INIT_A(attr, OffsetGb, 240,
	240, 240, 240, 240, 240, 240, 239, 238, 238, 232, 256, 334, 526, 919, 1013, 1015
	);
	INIT_A(attr, OffsetB, 240,
	240, 240, 240, 240, 240, 240, 239, 238, 238, 233, 256, 335, 528, 927, 1016, 1021
	);
	INIT_A(attr, OffsetR2, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	);
	INIT_A(attr, OffsetGr2, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	);
	INIT_A(attr, OffsetGb2, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	);
	INIT_A(attr, OffsetB2, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	);

	CVI_S32 s32Ret = isp_sensor_updateBlc(ViPipe, &snsBlcAddr);

	if (s32Ret != CVI_SUCCESS) {
		ISP_LOG_WARNING("Sensor get blc fail. Use API blc value\n");
	} else {
		memcpy(&attr, snsBlcAddr, sizeof(ISP_BLACK_LEVEL_ATTR_S));
		INIT_V(attr, UpdateInterval, 1);
	}

	isp_blc_ctrl_set_black_level_attr(ViPipe, &attr);
}
