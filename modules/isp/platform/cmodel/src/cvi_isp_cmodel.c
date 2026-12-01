/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: cvi_isp.c
 * Description:
 *
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <pthread.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include "cvi_isp.h"
#include "cvi_ae.h"
#include "cvi_awb.h"
#include "cvi_comm_isp.h"
#include "isp_main_local.h"
#include "isp_defines.h"
#include "isp_3a.h"
#include "isp_mgr.h"
#include "isp_tun_buf_ctrl.h"
#include "isp_ioctl.h"
#include "isp_ipc_local.h"
#include "peri.h"
#include "isp_sts_ctrl.h"
#include "isp_freeze.h"
#include "isp_feature.h"
#include "isp_mgr_buf.h"

#include "cvi_cmodel.h"
#include "adaptive_utils.h"
#include "isp_ini_fill_ctrl.h"
#include "isp_3a_algo.h"
#include "module_ctrl/isp_module_ctrl_ini.h"

static int isp_apply_sts_info(VI_PIPE ViPipe);
static int isp_apply_3a_algo_info(VI_PIPE ViPipe);
static int isp_ini_fill_cmodel_top(VI_PIPE ViPipe);
static int isp_ini_fill_module(VI_PIPE ViPipe);

CVI_S32 CVI_ISP_Run(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CHECK_DEV_VALUE(ViPipe);
	ISP_CTX_S *pstIspCtx = NULL;

	isp_ini_fill_ctrl_init();

	isp_apply_sts_info(ViPipe);
	isp_apply_3a_algo_info(ViPipe);

	ISP_GET_CTX(ViPipe, pstIspCtx);
	isp_mgr_pre_sof(ViPipe, pstIspCtx->frameCnt);
	isp_mgr_pre_eof(ViPipe, pstIspCtx->frameCnt);
	isp_mgr_post_eof(ViPipe, pstIspCtx->frameCnt);

	isp_ini_fill_cmodel_top(ViPipe);
	isp_ini_fill_module(ViPipe);

	isp_ini_fill_ctrl_uninit();

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_Init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_mgr_init(ViPipe);
	return ret;
}

CVI_S32 CVI_ISP_Exit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_mgr_uninit(ViPipe);
	isp_mgr_buf_uninit(ViPipe);

	return ret;
}

CVI_S32 isp_control_set_fd_info(VI_PIPE ViPipe)
{
	UNUSED(ViPipe);
	return CVI_SUCCESS;
}

static int isp_apply_sts_info(VI_PIPE ViPipe)
{
	/* Match hardware AE DMA layout: {g_over, b, g, r} per zone block
	 * isp_sts_ctrl_unpack_ae_sts() reads with the same {g_over,b,g,r} struct.
	 */
	typedef struct {
		uint16_t g_over;
		uint16_t b;
		uint16_t g;
		uint16_t r;
	} ae_block_unit_s;

	ISP_WB_STATISTICS_S awb_sts;
	struct sop_isp_sts_mem sts_mem[ISP_MAX_STS_BUF_NUM];

	memset(&awb_sts, 0, sizeof(ISP_WB_STATISTICS_S));
	isp_get_cmodel_awb_sts_info(&awb_sts);

	memset(sts_mem, 0, sizeof(struct sop_isp_sts_mem) * ISP_MAX_STS_BUF_NUM);

	isp_ioctl_get_ptr(ViPipe, VI_IOCTL_STS_MEM, &sts_mem[0],
		sizeof(struct sop_isp_sts_mem) * ISP_MAX_STS_BUF_NUM);

	ae_block_unit_s *ae_sts_out = NULL;

	for (int i = 0; i < ISP_MAX_STS_BUF_NUM; i++) {
		for (int j = 0; j < ISP_CHANNEL_MAX_NUM; j++) {

			if (j == ISP_CHANNEL_LE) {
				ae_sts_out = (ae_block_unit_s *) sts_mem[i].ae_le.vir_addr;
			} else {
				ae_sts_out = (ae_block_unit_s *) sts_mem[i].ae_se.vir_addr;
			}

			for (int k = 0; k < AWB_ZONE_NUM; k++) {
				/* DMA writes in 128-bit units, swapping adjacent columns
				 * (cidx ^ 1) in memory — write with the same swap so
				 * isp_sts_ctrl_unpack_ae_sts() reads back correctly.
				 */
				ae_sts_out->g_over = 0;
				ae_sts_out->b = awb_sts.au16ZoneAvgB[j][k ^ 1];
				ae_sts_out->g = awb_sts.au16ZoneAvgG[j][k ^ 1];
				ae_sts_out->r = awb_sts.au16ZoneAvgR[j][k ^ 1];
				ae_sts_out++;
			}
		}
	}

	// TODO histogram

	return CVI_SUCCESS;
}

static int isp_apply_3a_algo_info(VI_PIPE ViPipe)
{
	int ret = 0;
	ISP_EXP_INFO_S exp_info;
	ISP_WB_INFO_S wb_info;

	memset(&exp_info, 0, sizeof(ISP_EXP_INFO_S));
	memset(&wb_info, 0, sizeof(ISP_WB_INFO_S));
	isp_get_cmodel_3a_algo_info(&exp_info, &wb_info);
	/* wb_info not used: WB is in OP_TYPE_AUTO so the AWB algorithm computes gains */
	(void)wb_info;

	ISP_EXPOSURE_ATTR_S ae_attr;
	ISP_WDR_EXPOSURE_ATTR_S ae_wdr_attr;

	ret = CVI_ISP_GetExposureAttr(ViPipe, &ae_attr);
	if (ret != CVI_SUCCESS) {
		ISP_LOG_ERR("CVI_ISP_GetExposureAttr failed with: %#x!\n", ret);
		return ret;
	}

	ret = CVI_ISP_GetWDRExposureAttr(ViPipe, &ae_wdr_attr);
	if (ret != CVI_SUCCESS) {
		ISP_LOG_ERR("CVI_ISP_GetWDRExposureAttr failed with: %#x!\n", ret);
		return ret;
	}

	ae_attr.enOpType = OP_TYPE_MANUAL;
	ae_attr.stManual.enExpTimeOpType = OP_TYPE_MANUAL;
	ae_attr.stManual.enAGainOpType = OP_TYPE_MANUAL;
	ae_attr.stManual.enDGainOpType = OP_TYPE_MANUAL;
	ae_attr.stManual.enISPDGainOpType = OP_TYPE_MANUAL;
	ae_attr.stManual.enGainType = AE_TYPE_GAIN;

	ae_attr.stManual.u32ExpTime = exp_info.u32ExpTime;
	ae_attr.stManual.u32AGain = exp_info.u32AGain;
	ae_attr.stManual.u32DGain = exp_info.u32DGain;
	ae_attr.stManual.u32ISPDGain = exp_info.u32ISPDGain;

	ae_wdr_attr.enExpRatioType = OP_TYPE_MANUAL;

	for (uint32_t i = 0; i < WDR_EXP_RATIO_NUM; i++) {
		if (exp_info.u32WDRExpRatio == 0) {
			ae_wdr_attr.au32ExpRatio[i] = 256;
		} else {
			ae_wdr_attr.au32ExpRatio[i] = exp_info.u32WDRExpRatio;
		}
	}

	memcpy((CVI_U8 *)&ae_attr.stAuto.au32Reserve[0],
	       (CVI_U8 *)&exp_info.fLightValue, sizeof(CVI_FLOAT));

	ret = CVI_ISP_SetExposureAttr(ViPipe, &ae_attr);
	if (ret != CVI_SUCCESS) {
		ISP_LOG_ERR("CVI_ISP_SetExposureAttr failed with: %#x!\n", ret);
		return ret;
	}

	ret = CVI_ISP_SetWDRExposureAttr(ViPipe, &ae_wdr_attr);
	if (ret != CVI_SUCCESS) {
		ISP_LOG_ERR("CVI_ISP_SetWDRExposureAttr failed with: %#x!\n", ret);
		return ret;
	}

	return ret;
}

static int isp_ini_fill_cmodel_top(VI_PIPE ViPipe)
{
	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	isp_ini_fill_section("cmodel_top");
	isp_ini_fill_value("cmodel_top:reg_pre_img_bayerid", pstIspCtx->enBayer);
	isp_ini_fill_value("cmodel_top:reg_img_bayerid", pstIspCtx->enBayer);
	isp_ini_fill_value("cmodel_top:reg_img_width", pstIspCtx->stSnsImageMode.u16Width);
	isp_ini_fill_value("cmodel_top:reg_img_height", pstIspCtx->stSnsImageMode.u16Height);
	isp_ini_fill_value("cmodel_top:reg_img_iso", pstIspCtx->stAeResult.u32Iso);
	isp_ini_fill_value("cmodel_top:reg_img_lv", pstIspCtx->stAeResult.s16CurrentLV);
	if (pstIspCtx->u8SnsWDRMode) {
		isp_ini_fill_value("cmodel_top:reg_hdr_enable", 1);
		isp_ini_fill_value("cmodel_top:reg_u2_fusion_fnum", 1);
	} else {
		isp_ini_fill_value("cmodel_top:reg_hdr_enable", 0);
		isp_ini_fill_value("cmodel_top:reg_u2_fusion_fnum", 0);
	}

	/* sync from cmodel, may not use */
	isp_ini_fill_value("cmodel_top:reg_dci_rgb0yuv1", 0);
	isp_ini_fill_value("cmodel_top:reg_rgbir_enable", 0);
	isp_ini_fill_value("cmodel_top:reg_dcmpd_enable", 0);
	isp_ini_fill_value("cmodel_top:reg_3exp_hdr_enable", 0);
	isp_ini_fill_value("cmodel_top:reg_rccb_enable", 0);
	isp_ini_fill_value("cmodel_top:reg_radial_crop_enable", 0);
	isp_ini_fill_value("cmodel_top:reg_af_raw0yuv1", 0);
	isp_ini_fill_value("cmodel_top:reg_u13_fusion_evratio", 0);

	return 0;
}

static int isp_ini_fill_crop(VI_PIPE ViPipe)
{
	ISP_CTX_S *pstIspCtx = NULL;
	int w, h;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	w = pstIspCtx->stSnsImageMode.u16Width;
	h = pstIspCtx->stSnsImageMode.u16Height;

	isp_ini_fill_section("crop0");
	isp_ini_fill_value("crop0:reg_crop_enable", 0);
	isp_ini_fill_value("crop0:reg_crop_start_y", 0);
	isp_ini_fill_value("crop0:reg_crop_end_y", h - 1);
	isp_ini_fill_value("crop0:reg_crop_start_x", 0);
	isp_ini_fill_value("crop0:reg_crop_end_x", w - 1);

	isp_ini_fill_section("crop1");
	isp_ini_fill_value("crop1:reg_crop_enable", 0);
	isp_ini_fill_value("crop1:reg_crop_start_y", 0);
	isp_ini_fill_value("crop1:reg_crop_end_y", h - 1);
	isp_ini_fill_value("crop1:reg_crop_start_x", 0);
	isp_ini_fill_value("crop1:reg_crop_end_x", w - 1);

	return 0;
}

static int isp_ini_fill_rgb_dither(VI_PIPE ViPipe)
{
	UNUSED(ViPipe);
	isp_ini_fill_section("rgb_dither");
	isp_ini_fill_value("rgb_dither:reg_rgb_dither_enable", 0);
	isp_ini_fill_value("rgb_dither:reg_rgb_dither_mod_en", 0);
	isp_ini_fill_value("rgb_dither:reg_rgb_dither_histidx_en", 0);
	isp_ini_fill_value("rgb_dither:reg_rgb_dither_fmnum_en", 0);

	return 0;
}

static int isp_ini_fill_yuv_dither(VI_PIPE ViPipe)
{
	UNUSED(ViPipe);
	isp_ini_fill_section("yuv_dither");
	isp_ini_fill_value("yuv_dither:reg_y_dither_enable", 0);
	isp_ini_fill_value("yuv_dither:reg_y_dither_mod_enable", 1);
	isp_ini_fill_value("yuv_dither:reg_y_dither_histidx_enable", 1);
	isp_ini_fill_value("yuv_dither:reg_y_dither_fmnum_enable", 1);
	isp_ini_fill_value("yuv_dither:reg_uv_dither_enable", 0);
	isp_ini_fill_value("yuv_dither:reg_uv_dither_mod_enable", 1);
	isp_ini_fill_value("yuv_dither:reg_uv_dither_histidx_enable", 1);
	isp_ini_fill_value("yuv_dither:reg_uv_dither_fmnum_enable", 1);

	return 0;
}

static int isp_ini_fill_module(VI_PIPE ViPipe)
{
	isp_blc_ctrl_postprocess_fill_file(ViPipe);
	isp_bnr_ctrl_postprocess_fill_file(ViPipe);
	isp_ca2_ctrl_postprocess_fill_file(ViPipe);
	isp_ca_ctrl_postprocess_fill_file(ViPipe);
	isp_cadj_ctrl_postprocess_fill_file(ViPipe);
	isp_ccm_ctrl_postprocess_fill_file(ViPipe);
	isp_cctrl_ctrl_postprocess_fill_file(ViPipe);
	isp_cnr_ctrl_postprocess_fill_file(ViPipe);
	isp_crosstalk_ctrl_postprocess_fill_file(ViPipe);
	isp_csc_ctrl_postprocess_fill_file(ViPipe);
	isp_dci_ctrl_postprocess_fill_file(ViPipe);
	isp_demosaic_ctrl_postprocess_fill_file(ViPipe);
	isp_dpc_ctrl_postprocess_fill_file(ViPipe);
	isp_drc_ctrl_postprocess_fill_file(ViPipe);
	isp_gamma_ctrl_postprocess_fill_file(ViPipe);
	isp_ldci_ctrl_postprocess_fill_file(ViPipe);
	isp_mlsc_ctrl_postprocess_fill_file(ViPipe);
	isp_mono_ctrl_postprocess_fill_file(ViPipe);
	isp_presharpen_ctrl_postprocess_fill_file(ViPipe);
	isp_rlsc_ctrl_postprocess_fill_file(ViPipe);
	isp_sharpen_ctrl_postprocess_fill_file(ViPipe);
	isp_sts_ctrl_postprocess_fill_file(ViPipe);
	isp_tnr_ctrl_postprocess_fill_file(ViPipe);
	isp_wb_ctrl_postprocess_fill_file(ViPipe);
	isp_ycontrast_ctrl_postprocess_fill_file(ViPipe);
	isp_ini_fill_crop(ViPipe);
	isp_ini_fill_rgb_dither(ViPipe);
	isp_ini_fill_yuv_dither(ViPipe);

	return 0;
}
