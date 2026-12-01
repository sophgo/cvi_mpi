/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_cnr_ctrl.c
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

#include "isp_cnr_ctrl.h"
#include "isp_mgr_buf.h"

static CVI_S32 isp_cnr_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_cnr_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_cnr_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_cnr_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_cnr_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

const struct isp_module_ctrl cnr_mod = {
	.init = isp_cnr_ctrl_init,
	.uninit = isp_cnr_ctrl_uninit,
	.suspend = isp_cnr_ctrl_suspend,
	.resume = isp_cnr_ctrl_resume,
	.ctrl = isp_cnr_ctrl_ctrl
};

static CVI_S32 isp_cnr_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_cnr_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_cnr_ctrl_process(VI_PIPE ViPipe);
static CVI_S32 isp_cnr_ctrl_postprocess(VI_PIPE ViPipe);

static CVI_S32 isp_cnr_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_cnr_ctrl_runtime *runtime = _get_cnr_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_cnr_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_cnr_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_cnr_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_cnr_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_cnr_ctrl_runtime *runtime = _get_cnr_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_POST_EOF:
		isp_cnr_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassCnr;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassCnr = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_cnr_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_cnr_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_cnr_ctrl_process(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_cnr_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_cnr_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_cnr_ctrl_runtime *runtime = _get_cnr_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_CNR_ATTR_S *cnr_attr = NULL;
	const ISP_CNR_FILTER_ATTR_S *cnr_filter_attr = NULL;

	isp_cnr_ctrl_get_cnr_attr(ViPipe, &cnr_attr);
	isp_cnr_ctrl_get_cnr_filter_attr(ViPipe, &cnr_filter_attr);

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(cnr_attr->UpdateInterval, 1);

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0));

	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	// No need to update parameters if disable. Because its meaningless
	if (!cnr_attr->Enable || runtime->is_module_bypass)
		return ret;

	if (cnr_attr->enOpType == OP_TYPE_MANUAL) {
		#define MANUAL(_attr, _param) \
		runtime->_attr._param = _attr->stManual._param

		MANUAL(cnr_attr, MedianFltKsize);
		MANUAL(cnr_attr, CnrByMotion[0]);
		MANUAL(cnr_attr, CnrByMotion[1]);
		MANUAL(cnr_attr, CnrByMotion[2]);
		MANUAL(cnr_attr, CnrRefYStr);
		MANUAL(cnr_attr, CnrRefUVStr);
		MANUAL(cnr_attr, CnrYRange);
		MANUAL(cnr_attr, CnrYThr);
		MANUAL(cnr_attr, CnrYPrcStr);
		MANUAL(cnr_attr, CnrYStrH);
		MANUAL(cnr_attr, CnrYStrT);
		MANUAL(cnr_attr, CnrUVRange);
		MANUAL(cnr_attr, CnrUVThr);
		MANUAL(cnr_attr, CnrUVPrcStr);
		MANUAL(cnr_attr, CnrUVStrH);
		MANUAL(cnr_attr, CnrUVStrT);
		MANUAL(cnr_attr, CnrSatRange);
		MANUAL(cnr_attr, CnrSatPrtThr);
		MANUAL(cnr_attr, CnrSatPrcStr);
		MANUAL(cnr_attr, CnrSatStrH);
		MANUAL(cnr_attr, CnrSatStrT);
		MANUAL(cnr_attr, CnrSatBldCoring);

		MANUAL(cnr_filter_attr, SubImgNrFltKsize);
		MANUAL(cnr_filter_attr, SubImgNrEdgeDirPN);
		MANUAL(cnr_filter_attr, SubImgNrEdgeDirHV);
		MANUAL(cnr_filter_attr, SubImgNrEdgeKsize);
		MANUAL(cnr_filter_attr, SubImgNrYCRef);
		MANUAL(cnr_filter_attr, SubImgNrUVCRef);
		MANUAL(cnr_filter_attr, OutierThY);
		MANUAL(cnr_filter_attr, OutierThUV);
		MANUAL(cnr_filter_attr, YOutierDifTh);
		MANUAL(cnr_filter_attr, UOutierDifTh);
		MANUAL(cnr_filter_attr, VOutierDifTh);
		for (CVI_U32 idx = 0 ; idx < CNR_REFCTHR_LUT_NUM ; idx++) {
			MANUAL(cnr_filter_attr, SubImgNrRefCThrYDif[idx]);
			MANUAL(cnr_filter_attr, SubImgNrRefCThrUVDif[idx]);
		}
		for (CVI_U32 idx = 0 ; idx < CNR_REFCSTR_LUT_NUM ; idx++) {
			MANUAL(cnr_filter_attr, SubImgNrRefCStrY[idx]);
			MANUAL(cnr_filter_attr, SubImgNrRefCStrUV[idx]);
		}
		for (CVI_U32 idx = 0 ; idx < CNR_FLTTHR_LUT_NUM ; idx++) {
			MANUAL(cnr_filter_attr, SubImgNrDirFltThrY[idx]);
			MANUAL(cnr_filter_attr, SubImgNrDirFltThrU[idx]);
			MANUAL(cnr_filter_attr, SubImgNrDirFltThrV[idx]);
		}
		for (CVI_U32 idx = 0 ; idx < CNR_FLTSTR_LUT_NUM ; idx++) {
			MANUAL(cnr_filter_attr, SubImgNrDirFltStrY[idx]);
			MANUAL(cnr_filter_attr, SubImgNrDirFltStrU[idx]);
			MANUAL(cnr_filter_attr, SubImgNrDirFltStrV[idx]);
		}

		#undef MANUAL
	} else {
		#define AUTO(_attr, _param, type) \
		runtime->_attr._param = INTERPOLATE_LINEAR(ViPipe, type, _attr->stAuto._param)
		#define AUTO_LUT_U8(_attr, _param, _len) \
		intrplt_line_u8(ViPipe, INTPLT_POST_ISO, &(_attr->stAuto._param[0][0]), \
				_len, runtime->_attr._param)

		AUTO(cnr_attr, MedianFltKsize, INTPLT_POST_ISO);
		AUTO_LUT_U8(cnr_attr, CnrByMotion, CNR_MOTION_LUT_NUM);
		AUTO(cnr_attr, CnrRefYStr, INTPLT_POST_ISO);
		AUTO(cnr_attr, CnrRefUVStr, INTPLT_POST_ISO);
		AUTO(cnr_attr, CnrYRange, INTPLT_POST_ISO);
		AUTO(cnr_attr, CnrYThr, INTPLT_POST_ISO);
		AUTO(cnr_attr, CnrYPrcStr, INTPLT_POST_ISO);
		AUTO(cnr_attr, CnrYStrH, INTPLT_POST_ISO);
		AUTO(cnr_attr, CnrYStrT, INTPLT_POST_ISO);
		AUTO(cnr_attr, CnrUVRange, INTPLT_POST_ISO);
		AUTO(cnr_attr, CnrUVThr, INTPLT_POST_ISO);
		AUTO(cnr_attr, CnrUVPrcStr, INTPLT_POST_ISO);
		AUTO(cnr_attr, CnrUVStrH, INTPLT_POST_ISO);
		AUTO(cnr_attr, CnrUVStrT, INTPLT_POST_ISO);
		AUTO(cnr_attr, CnrSatRange, INTPLT_POST_ISO);
		AUTO(cnr_attr, CnrSatPrtThr, INTPLT_POST_ISO);
		AUTO(cnr_attr, CnrSatPrcStr, INTPLT_POST_ISO);
		AUTO(cnr_attr, CnrSatStrH, INTPLT_POST_ISO);
		AUTO(cnr_attr, CnrSatStrT, INTPLT_POST_ISO);
		AUTO(cnr_attr, CnrSatBldCoring, INTPLT_POST_ISO);

		AUTO(cnr_filter_attr, SubImgNrFltKsize, INTPLT_POST_ISO);
		AUTO(cnr_filter_attr, SubImgNrEdgeDirPN, INTPLT_POST_ISO);
		AUTO(cnr_filter_attr, SubImgNrEdgeDirHV, INTPLT_POST_ISO);
		AUTO(cnr_filter_attr, SubImgNrEdgeKsize, INTPLT_POST_ISO);
		AUTO(cnr_filter_attr, SubImgNrYCRef, INTPLT_POST_ISO);
		AUTO(cnr_filter_attr, SubImgNrUVCRef, INTPLT_POST_ISO);
		AUTO(cnr_filter_attr, OutierThY, INTPLT_POST_ISO);
		AUTO(cnr_filter_attr, OutierThUV, INTPLT_POST_ISO);
		AUTO(cnr_filter_attr, YOutierDifTh, INTPLT_POST_ISO);
		AUTO(cnr_filter_attr, UOutierDifTh, INTPLT_POST_ISO);
		AUTO(cnr_filter_attr, VOutierDifTh, INTPLT_POST_ISO);
		AUTO_LUT_U8(cnr_filter_attr, SubImgNrRefCThrYDif, CNR_REFCTHR_LUT_NUM);
		AUTO_LUT_U8(cnr_filter_attr, SubImgNrRefCThrUVDif, CNR_REFCTHR_LUT_NUM);
		AUTO_LUT_U8(cnr_filter_attr, SubImgNrRefCStrY, CNR_REFCSTR_LUT_NUM);
		AUTO_LUT_U8(cnr_filter_attr, SubImgNrRefCStrUV, CNR_REFCSTR_LUT_NUM);
		AUTO_LUT_U8(cnr_filter_attr, SubImgNrDirFltThrY, CNR_FLTTHR_LUT_NUM);
		AUTO_LUT_U8(cnr_filter_attr, SubImgNrDirFltThrU, CNR_FLTTHR_LUT_NUM);
		AUTO_LUT_U8(cnr_filter_attr, SubImgNrDirFltThrV, CNR_FLTTHR_LUT_NUM);
		AUTO_LUT_U8(cnr_filter_attr, SubImgNrDirFltStrY, CNR_FLTSTR_LUT_NUM);
		AUTO_LUT_U8(cnr_filter_attr, SubImgNrDirFltStrU, CNR_FLTSTR_LUT_NUM);
		AUTO_LUT_U8(cnr_filter_attr, SubImgNrDirFltStrV, CNR_FLTSTR_LUT_NUM);

		#undef AUTO_LUT_U8
		#undef AUTO
	}

	runtime->process_updated = CVI_TRUE;

	return ret;
}

static CVI_S32 isp_cnr_ctrl_process(VI_PIPE ViPipe)
{
	UNUSED(ViPipe);
	return CVI_SUCCESS;
}

static CVI_S32 isp_cnr_ctrl_postprocess(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_cnr_ctrl_runtime *runtime = _get_cnr_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_cnr_config *cnr_cfg =
		(struct sop_vip_isp_cnr_config *)&(post_addr->tun_cfg[tun_idx].cnr_cfg);

	struct sop_vip_isp_cnr_tun_cfg_0 *burst0_cfg = &(cnr_cfg->burst0_cfg);

	const ISP_CNR_ATTR_S *cnr_attr = NULL;
	const ISP_CNR_FILTER_ATTR_S *cnr_filter_attr = NULL;

	isp_cnr_ctrl_get_cnr_attr(ViPipe, &cnr_attr);
	isp_cnr_ctrl_get_cnr_filter_attr(ViPipe, &cnr_filter_attr);

	CVI_U32 SubImgSclFactor = cnr_attr->SubImgSclFactor;
	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	if (is_postprocess_update == CVI_FALSE) {
		cnr_cfg->update = 0;
	} else {
		cnr_cfg->update = 1;
		cnr_cfg->cnr_enable = cnr_attr->Enable && !runtime->is_module_bypass;
		cnr_cfg->cnr_chra_en = cnr_attr->CnrEnable;
		cnr_cfg->cnr_cmf_en = cnr_attr->MedianFltEnable;
		cnr_cfg->cnr_chra_sat_outbld_en = cnr_attr->CnrSatBldEnable;
		cnr_cfg->cnr_subim_outsel = cnr_attr->SubSclSel;
		cnr_cfg->cnr_chra_dbgmode = cnr_attr->CnrDebugMode;
		cnr_cfg->cnr_m_chra_bypass = cnr_attr->CnrBypass1;
		cnr_cfg->cnr_lca_enable = 0;
		/* IFE2 is the sub-image NR filter. SubImgNrEnable maps to the real RTL
		 * register cnr_ctrl_sw_hw.cnr_ife2_filter_en (RTL reset value is 1), so
		 * the parameter-table default keeps the current output. Use the shared
		 * buffer attr here, not runtime->cnr_filter_attr: the preprocess
		 * MANUAL/AUTO macros do not copy SubImgNrEnable.
		 */
		cnr_cfg->cnr_ife2_filter_en = cnr_filter_attr->SubImgNrEnable;
		cnr_cfg->cnr_scale_shift = (SubImgSclFactor + 3);

		burst0_cfg->cnr_cmf_ksize.bits.cnr_cmf_ksize = runtime->cnr_attr.MedianFltKsize;
		burst0_cfg->cnr_ife2_fsize_sel.bits.cnr_ife2_fsize_sel = runtime->cnr_filter_attr.SubImgNrFltKsize;
		burst0_cfg->cnr_ife2_eksize_sel.bits.cnr_ife2_eksize_sel = runtime->cnr_filter_attr.SubImgNrEdgeKsize;
		burst0_cfg->cnr_ife2_y_rcth.bits.cnr_ife2_y_rcth_0 = runtime->cnr_filter_attr.SubImgNrRefCThrYDif[0];
		burst0_cfg->cnr_ife2_y_rcth.bits.cnr_ife2_y_rcth_1 = runtime->cnr_filter_attr.SubImgNrRefCThrYDif[1];
		burst0_cfg->cnr_ife2_y_rcth.bits.cnr_ife2_y_rcth_2 = runtime->cnr_filter_attr.SubImgNrRefCThrYDif[2];
		burst0_cfg->cnr_ife2_y_cwt.bits.cnr_ife2_y_cwt = runtime->cnr_filter_attr.SubImgNrYCRef;
		burst0_cfg->cnr_ife2_y_rcwt.bits.cnr_ife2_y_rcwt_0 = runtime->cnr_filter_attr.SubImgNrRefCStrY[0];
		burst0_cfg->cnr_ife2_y_rcwt.bits.cnr_ife2_y_rcwt_1 = runtime->cnr_filter_attr.SubImgNrRefCStrY[1];
		burst0_cfg->cnr_ife2_y_rcwt.bits.cnr_ife2_y_rcwt_2 = runtime->cnr_filter_attr.SubImgNrRefCStrY[2];
		burst0_cfg->cnr_ife2_y_rcwt.bits.cnr_ife2_y_rcwt_3 = runtime->cnr_filter_attr.SubImgNrRefCStrY[3];
		burst0_cfg->cnr_ife2_y_outl_th.bits.cnr_ife2_y_outl_th = runtime->cnr_filter_attr.OutierThY;
		burst0_cfg->cnr_ife2_uv_rcth.bits.cnr_ife2_uv_rcth_0 = runtime->cnr_filter_attr.SubImgNrRefCThrUVDif[0];
		burst0_cfg->cnr_ife2_uv_rcth.bits.cnr_ife2_uv_rcth_1 = runtime->cnr_filter_attr.SubImgNrRefCThrUVDif[1];
		burst0_cfg->cnr_ife2_uv_rcth.bits.cnr_ife2_uv_rcth_2 = runtime->cnr_filter_attr.SubImgNrRefCThrUVDif[2];
		burst0_cfg->cnr_ife2_uv_cwt.bits.cnr_ife2_uv_cwt = runtime->cnr_filter_attr.SubImgNrUVCRef;
		burst0_cfg->cnr_ife2_uv_rcwt.bits.cnr_ife2_uv_rcwt_0 = runtime->cnr_filter_attr.SubImgNrRefCStrUV[0];
		burst0_cfg->cnr_ife2_uv_rcwt.bits.cnr_ife2_uv_rcwt_1 = runtime->cnr_filter_attr.SubImgNrRefCStrUV[1];
		burst0_cfg->cnr_ife2_uv_rcwt.bits.cnr_ife2_uv_rcwt_2 = runtime->cnr_filter_attr.SubImgNrRefCStrUV[2];
		burst0_cfg->cnr_ife2_uv_rcwt.bits.cnr_ife2_uv_rcwt_3 = runtime->cnr_filter_attr.SubImgNrRefCStrUV[3];
		burst0_cfg->cnr_ife2_uv_outl_th.bits.cnr_ife2_uv_outl_th = runtime->cnr_filter_attr.OutierThUV;
		burst0_cfg->cnr_ife2_y_outl_dth.bits.cnr_ife2_y_outl_dth = runtime->cnr_filter_attr.YOutierDifTh;
		burst0_cfg->cnr_ife2_u_outl_dth.bits.cnr_ife2_u_outl_dth = runtime->cnr_filter_attr.UOutierDifTh;
		burst0_cfg->cnr_ife2_v_outl_dth.bits.cnr_ife2_v_outl_dth = runtime->cnr_filter_attr.VOutierDifTh;
		burst0_cfg->cnr_ife2_ed_pn_th.bits.cnr_ife2_ed_pn_th = runtime->cnr_filter_attr.SubImgNrEdgeDirPN;
		burst0_cfg->cnr_ife2_ed_hv_th.bits.cnr_ife2_ed_hv_th = runtime->cnr_filter_attr.SubImgNrEdgeDirHV;
		burst0_cfg->cnr_ife2_y_fth.bits.cnr_ife2_y_fth_0 = runtime->cnr_filter_attr.SubImgNrDirFltThrY[0];
		burst0_cfg->cnr_ife2_y_fth.bits.cnr_ife2_y_fth_1 = runtime->cnr_filter_attr.SubImgNrDirFltThrY[1];
		burst0_cfg->cnr_ife2_y_fth.bits.cnr_ife2_y_fth_2 = runtime->cnr_filter_attr.SubImgNrDirFltThrY[2];
		burst0_cfg->cnr_ife2_y_fth.bits.cnr_ife2_y_fth_3 = runtime->cnr_filter_attr.SubImgNrDirFltThrY[3];
		burst0_cfg->cnr_ife2_y_fth_4.bits.cnr_ife2_y_fth_4 = runtime->cnr_filter_attr.SubImgNrDirFltThrY[4];
		burst0_cfg->cnr_ife2_y_fwt.bits.cnr_ife2_y_fwt_0 = runtime->cnr_filter_attr.SubImgNrDirFltStrY[0];
		burst0_cfg->cnr_ife2_y_fwt.bits.cnr_ife2_y_fwt_1 = runtime->cnr_filter_attr.SubImgNrDirFltStrY[1];
		burst0_cfg->cnr_ife2_y_fwt.bits.cnr_ife2_y_fwt_2 = runtime->cnr_filter_attr.SubImgNrDirFltStrY[2];
		burst0_cfg->cnr_ife2_y_fwt.bits.cnr_ife2_y_fwt_3 = runtime->cnr_filter_attr.SubImgNrDirFltStrY[3];
		burst0_cfg->cnr_ife2_y_fwt.bits.cnr_ife2_y_fwt_4 = runtime->cnr_filter_attr.SubImgNrDirFltStrY[4];
		burst0_cfg->cnr_ife2_y_fwt.bits.cnr_ife2_y_fwt_5 = runtime->cnr_filter_attr.SubImgNrDirFltStrY[5];
		burst0_cfg->cnr_ife2_u_fth.bits.cnr_ife2_u_fth_0 = runtime->cnr_filter_attr.SubImgNrDirFltThrU[0];
		burst0_cfg->cnr_ife2_u_fth.bits.cnr_ife2_u_fth_1 = runtime->cnr_filter_attr.SubImgNrDirFltThrU[1];
		burst0_cfg->cnr_ife2_u_fth.bits.cnr_ife2_u_fth_2 = runtime->cnr_filter_attr.SubImgNrDirFltThrU[2];
		burst0_cfg->cnr_ife2_u_fth.bits.cnr_ife2_u_fth_3 = runtime->cnr_filter_attr.SubImgNrDirFltThrU[3];
		burst0_cfg->cnr_ife2_u_fth_4.bits.cnr_ife2_u_fth_4 = runtime->cnr_filter_attr.SubImgNrDirFltThrU[4];
		burst0_cfg->cnr_ife2_u_fwt.bits.cnr_ife2_u_fwt_0 = runtime->cnr_filter_attr.SubImgNrDirFltStrU[0];
		burst0_cfg->cnr_ife2_u_fwt.bits.cnr_ife2_u_fwt_1 = runtime->cnr_filter_attr.SubImgNrDirFltStrU[1];
		burst0_cfg->cnr_ife2_u_fwt.bits.cnr_ife2_u_fwt_2 = runtime->cnr_filter_attr.SubImgNrDirFltStrU[2];
		burst0_cfg->cnr_ife2_u_fwt.bits.cnr_ife2_u_fwt_3 = runtime->cnr_filter_attr.SubImgNrDirFltStrU[3];
		burst0_cfg->cnr_ife2_u_fwt.bits.cnr_ife2_u_fwt_4 = runtime->cnr_filter_attr.SubImgNrDirFltStrU[4];
		burst0_cfg->cnr_ife2_u_fwt.bits.cnr_ife2_u_fwt_5 = runtime->cnr_filter_attr.SubImgNrDirFltStrU[5];
		burst0_cfg->cnr_ife2_v_fth.bits.cnr_ife2_v_fth_0 = runtime->cnr_filter_attr.SubImgNrDirFltThrV[0];
		burst0_cfg->cnr_ife2_v_fth.bits.cnr_ife2_v_fth_1 = runtime->cnr_filter_attr.SubImgNrDirFltThrV[1];
		burst0_cfg->cnr_ife2_v_fth.bits.cnr_ife2_v_fth_2 = runtime->cnr_filter_attr.SubImgNrDirFltThrV[2];
		burst0_cfg->cnr_ife2_v_fth.bits.cnr_ife2_v_fth_3 = runtime->cnr_filter_attr.SubImgNrDirFltThrV[3];
		burst0_cfg->cnr_ife2_v_fth_4.bits.cnr_ife2_v_fth_4 = runtime->cnr_filter_attr.SubImgNrDirFltThrV[4];
		burst0_cfg->cnr_ife2_v_fwt.bits.cnr_ife2_v_fwt_0 = runtime->cnr_filter_attr.SubImgNrDirFltStrV[0];
		burst0_cfg->cnr_ife2_v_fwt.bits.cnr_ife2_v_fwt_1 = runtime->cnr_filter_attr.SubImgNrDirFltStrV[1];
		burst0_cfg->cnr_ife2_v_fwt.bits.cnr_ife2_v_fwt_2 = runtime->cnr_filter_attr.SubImgNrDirFltStrV[2];
		burst0_cfg->cnr_ife2_v_fwt.bits.cnr_ife2_v_fwt_3 = runtime->cnr_filter_attr.SubImgNrDirFltStrV[3];
		burst0_cfg->cnr_ife2_v_fwt.bits.cnr_ife2_v_fwt_4 = runtime->cnr_filter_attr.SubImgNrDirFltStrV[4];
		burst0_cfg->cnr_ife2_v_fwt.bits.cnr_ife2_v_fwt_5 = runtime->cnr_filter_attr.SubImgNrDirFltStrV[5];
		burst0_cfg->cnr_ife2_yftr_en.bits.cnr_ife2_yftr_en = cnr_filter_attr->YNrEnable;
		burst0_cfg->cnr_ife2_egd_en.bits.cnr_ife2_egd_en = cnr_filter_attr->EdgeDebugEnable;
		burst0_cfg->cnr_ife2_rc_en.bits.cnr_ife2_rc_en = cnr_filter_attr->RefCenterDebugEnable;
		burst0_cfg->cnr_chra_refy_wt.bits.cnr_chra_refy_wt = runtime->cnr_attr.CnrRefYStr;
		burst0_cfg->cnr_chra_refc_wt.bits.cnr_chra_refc_wt = runtime->cnr_attr.CnrRefUVStr;
		burst0_cfg->cnr_chra_out_wt_lut.bits.cnr_chra_out_wt_lut_0 = runtime->cnr_attr.CnrByMotion[0];
		burst0_cfg->cnr_chra_out_wt_lut.bits.cnr_chra_out_wt_lut_1 = runtime->cnr_attr.CnrByMotion[1];
		burst0_cfg->cnr_chra_out_wt_lut.bits.cnr_chra_out_wt_lut_2 = runtime->cnr_attr.CnrByMotion[2];
		burst0_cfg->cnr_chra_y_rng.bits.cnr_chra_y_rng = runtime->cnr_attr.CnrYRange;
		burst0_cfg->cnr_chra_y_wtprc.bits.cnr_chra_y_wtprc = runtime->cnr_attr.CnrYPrcStr;
		burst0_cfg->cnr_chra_y_th.bits.cnr_chra_y_th = runtime->cnr_attr.CnrYThr;
		burst0_cfg->cnr_chra_y_wts.bits.cnr_chra_y_wts = runtime->cnr_attr.CnrYStrH;
		burst0_cfg->cnr_chra_y_wte.bits.cnr_chra_y_wte = runtime->cnr_attr.CnrYStrT;
		burst0_cfg->cnr_chra_uv_rng.bits.cnr_chra_uv_rng = runtime->cnr_attr.CnrUVRange;
		burst0_cfg->cnr_chra_uv_wtprc.bits.cnr_chra_uv_wtprc = runtime->cnr_attr.CnrUVPrcStr;
		burst0_cfg->cnr_chra_uv_th.bits.cnr_chra_uv_th = runtime->cnr_attr.CnrUVThr;
		burst0_cfg->cnr_chra_uv_wts.bits.cnr_chra_uv_wts = runtime->cnr_attr.CnrUVStrH;
		burst0_cfg->cnr_chra_uv_wte.bits.cnr_chra_uv_wte = runtime->cnr_attr.CnrUVStrT;
		burst0_cfg->cnr_chra_sat_rng.bits.cnr_chra_sat_rng = runtime->cnr_attr.CnrSatRange;
		burst0_cfg->cnr_chra_sat_wtprc.bits.cnr_chra_sat_wtprc = runtime->cnr_attr.CnrSatPrcStr;

		burst0_cfg->cnr_chra_sat_th.bits.cnr_chra_sat_th = runtime->cnr_attr.CnrSatPrtThr;
		burst0_cfg->cnr_chra_sat_wts.bits.cnr_chra_sat_wts = runtime->cnr_attr.CnrSatStrH;
		burst0_cfg->cnr_chra_sat_wte.bits.cnr_chra_sat_wte = runtime->cnr_attr.CnrSatStrT;
		burst0_cfg->cnr_chra_sat_outbld_coring.bits.cnr_chra_sat_outbld_coring =
			runtime->cnr_attr.CnrSatBldCoring;
	}

	runtime->postprocess_updated = CVI_FALSE;

	return ret;
}

