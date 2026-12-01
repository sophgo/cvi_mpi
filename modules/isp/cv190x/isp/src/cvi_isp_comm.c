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
#include "isp_debug.h"
#include "cvi_isp.h"
#include "cvi_ae.h"
#include "cvi_awb.h"
#include "cvi_af.h"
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

CVI_S32 CVI_ISP_SetPubAttr(VI_PIPE ViPipe, const ISP_PUB_ATTR_S *pstPubAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstPubAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	ISP_LOG_INFO("fps %f -> %f\n",
		pstIspCtx->stSnsImageMode.f32Fps,
		pstPubAttr->f32FrameRate);

	pstIspCtx->enBayer = pstPubAttr->enBayer;
	pstIspCtx->u8SnsWDRMode = pstPubAttr->enWDRMode;
	pstIspCtx->stSysRect.s32X = pstPubAttr->stWndRect.s32X;
	pstIspCtx->stSysRect.s32Y = pstPubAttr->stWndRect.s32Y;
	pstIspCtx->stSysRect.u32Width = pstPubAttr->stWndRect.u32Width;
	pstIspCtx->stSysRect.u32Height = pstPubAttr->stWndRect.u32Height;
	pstIspCtx->stSnsImageMode.f32Fps = pstPubAttr->f32FrameRate;
	pstIspCtx->stSnsImageMode.u16Width = pstPubAttr->stSnsSize.u32Width;
	pstIspCtx->stSnsImageMode.u16Height = pstPubAttr->stSnsSize.u32Height;
	pstIspCtx->stSnsImageMode.u8SnsMode = pstPubAttr->u8SnsMode;

	ISP_LOG_INFO("set pub attr, b:%d,wm:%d,(%d,%d,%d,%d),fps:%f,(%d,%d),sm:%d\n",
		pstPubAttr->enBayer,
		pstPubAttr->enWDRMode,
		pstPubAttr->stWndRect.s32X,
		pstPubAttr->stWndRect.s32Y,
		pstPubAttr->stWndRect.u32Width,
		pstPubAttr->stWndRect.u32Height,
		pstPubAttr->f32FrameRate,
		pstPubAttr->stSnsSize.u32Width,
		pstPubAttr->stSnsSize.u32Height,
		pstPubAttr->u8SnsMode);

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetPubAttr(VI_PIPE ViPipe, ISP_PUB_ATTR_S *pstPubAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstPubAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	pstPubAttr->enBayer = pstIspCtx->enBayer;
	pstPubAttr->enWDRMode = pstIspCtx->u8SnsWDRMode;
	pstPubAttr->stSnsSize.u32Width = pstIspCtx->stSnsImageMode.u16Width;
	pstPubAttr->stSnsSize.u32Height = pstIspCtx->stSnsImageMode.u16Height;
	pstPubAttr->stWndRect.s32X = pstIspCtx->stSysRect.s32X;
	pstPubAttr->stWndRect.s32Y = pstIspCtx->stSysRect.s32Y;
	pstPubAttr->stWndRect.u32Width = pstIspCtx->stSysRect.u32Width;
	pstPubAttr->stWndRect.u32Height = pstIspCtx->stSysRect.u32Height;
	pstPubAttr->f32FrameRate = pstIspCtx->stSnsImageMode.f32Fps;
	pstPubAttr->u8SnsMode = pstIspCtx->stSnsImageMode.u8SnsMode;

	return CVI_SUCCESS;
}

/*TODO. Ctrl Param still need to be implement*/
CVI_S32 CVI_ISP_SetCtrlParam(VI_PIPE ViPipe, const ISP_CTRL_PARAM_S *pstIspCtrlParam)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstIspCtrlParam == CVI_NULL) {
		return CVI_FAILURE;
	}

	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	pstIspCtx->ispProcCtrl.u32AEStatIntvl = pstIspCtrlParam->u32AEStatIntvl;
	pstIspCtx->ispProcCtrl.u32AWBStatIntvl = pstIspCtrlParam->u32AWBStatIntvl;
	pstIspCtx->ispProcCtrl.u32AFStatIntvl = pstIspCtrlParam->u32AFStatIntvl;
	pstIspCtx->ispProcCtrl.u32PwmNumber = pstIspCtrlParam->u32PwmNumber;
	pstIspCtx->ispProcCtrl.u32DebugMode = pstIspCtrlParam->u32DebugMode;

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetCtrlParam(VI_PIPE ViPipe, ISP_CTRL_PARAM_S *pstIspCtrlParam)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstIspCtrlParam == CVI_NULL) {
		return CVI_FAILURE;
	}

	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	pstIspCtrlParam->u32AEStatIntvl = pstIspCtx->ispProcCtrl.u32AEStatIntvl;
	pstIspCtrlParam->u32AWBStatIntvl = pstIspCtx->ispProcCtrl.u32AWBStatIntvl;
	pstIspCtrlParam->u32AFStatIntvl = pstIspCtx->ispProcCtrl.u32AFStatIntvl;
	pstIspCtrlParam->u32PwmNumber = pstIspCtx->ispProcCtrl.u32PwmNumber;
	pstIspCtrlParam->u32DebugMode = pstIspCtx->ispProcCtrl.u32DebugMode;

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetAEStatistics(VI_PIPE ViPipe, ISP_AE_STATISTICS_S *pstAeStat)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstAeStat == CVI_NULL) {
		return CVI_FAILURE;
	}

	ISP_CTX_S *pstIspCtx = CVI_NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);
	ISP_STATISTICS_CTRL_U unStatKey = pstIspCtx->stsCfgInfo.unKey;

	ISP_AE_STATISTICS_COMPAT_S *ae_sts;

	/*TODO@CF. Need lock when get statistic data value.*/
	isp_sts_ctrl_get_ae_sts(ViPipe, &ae_sts);

	unStatKey = pstIspCtx->stsCfgInfo.unKey;
	/*TODO@CF. Need add sts enable check here.*/
	for (CVI_U32 i = 0; i < ISP_CHANNEL_MAX_NUM; i++) {
		for (CVI_U32 j = 0; j < AE_MAX_NUM; j++) {
			for (CVI_U32 m = 0; m < MAX_HIST_BINS; m++)
				pstAeStat->au32FEHist1024Value[i][j][m] =
					ae_sts->aeStat1[j].au32HistogramMemArray[i][m];
			// Give global data only when Stat enable.
			if (unStatKey.bit1FEAeGloStat) {
				pstAeStat->au16FEGlobalAvg[i][j][0] = ae_sts->aeStat2[j].u16GlobalAvgB[i];
				pstAeStat->au16FEGlobalAvg[i][j][1] = ae_sts->aeStat2[j].u16GlobalAvgGr[i];
				pstAeStat->au16FEGlobalAvg[i][j][2] = ae_sts->aeStat2[j].u16GlobalAvgGb[i];
				pstAeStat->au16FEGlobalAvg[i][j][3] = ae_sts->aeStat2[j].u16GlobalAvgR[i];
			}
			// Give local data only when Stat enable.
			if (unStatKey.bit1FEAeLocStat) {
				for (CVI_U32 col = 0; col < AE_ZONE_COLUMN; col++) {
					for (CVI_U32 row = 0; row < AE_ZONE_ROW; row++) {
						pstAeStat->au16FEZoneAvg[i][j][row][col][0] =
							ae_sts->aeStat3[j].au16ZoneAvg[i][row][col][0];
						pstAeStat->au16FEZoneAvg[i][j][row][col][1] =
							ae_sts->aeStat3[j].au16ZoneAvg[i][row][col][1];
						pstAeStat->au16FEZoneAvg[i][j][row][col][2] =
							ae_sts->aeStat3[j].au16ZoneAvg[i][row][col][2];
						pstAeStat->au16FEZoneAvg[i][j][row][col][3] =
							ae_sts->aeStat3[j].au16ZoneAvg[i][row][col][3];
					}
				}
			}
		}
	}
#if 0
	for (i = 0; i < ISP_CHANNEL_MAX_NUM; i++) {
		for (j = 0; j < MAX_HIST_BINS; j++) {
			printf("pstAeStat->au32FEHist1024Value[%d][%d] %d\n", i, j,
				pstAeStat->au32FEHist1024Value[i][j]);
		}
		for (j = 0; j < AE_MAX_NUM; j++) {
			printf("pstAeStat->au16FEGlobalAvg[%d][%d][0] %d %d %d %d\n", i, j,
				pstAeStat->au16FEGlobalAvg[i][j][0], pstAeStat->au16FEGlobalAvg[i][j][1],
				pstAeStat->au16FEGlobalAvg[i][j][2], pstAeStat->au16FEGlobalAvg[i][j][3]);
			for (l = 0; l < AE_ZONE_COL; l++) {
				for (k = 0; k < AE_ZONE_ROW; k++) {
					printf("pstAeStat->au16FEZoneAvg[%d][%d][%d][0] %d %d %d %d\n", i, k, l,
						pstAeStat->au16FEZoneAvg[i][j][k][l][0],
						pstAeStat->au16FEZoneAvg[i][j][k][l][1],
						pstAeStat->au16FEZoneAvg[i][j][k][l][2],
						pstAeStat->au16FEZoneAvg[i][j][k][l][3]);
				}
			}
		}
	}
#endif
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetWBStatistics(VI_PIPE ViPipe, ISP_WB_STATISTICS_S *pstAwbStat)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstAwbStat == CVI_NULL) {
		return CVI_FAILURE;
	}

	ISP_CTX_S *pstIspCtx = CVI_NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);
	ISP_STATISTICS_CTRL_U unStatKey = pstIspCtx->stsCfgInfo.unKey;

	/*TODO@CF. Need lock when get statistic data value.*/
	ISP_WB_STATISTICS_S *awb_sts;

	isp_sts_ctrl_get_awb_sts(ViPipe, &awb_sts);

	// Global AWB info enable.
	for (CVI_U32 i = 0; i < ISP_CHANNEL_MAX_NUM; i++) {
		if (unStatKey.bit1AwbStat1) {
			pstAwbStat->u16GlobalB[i] = awb_sts->u16GlobalB[i];
			pstAwbStat->u16GlobalG[i] = awb_sts->u16GlobalG[i];
			pstAwbStat->u16GlobalR[i] = awb_sts->u16GlobalR[i];
			pstAwbStat->u16CountAll[i] = 0xFFFF;
		}

		// Local AWB info enable.
		if (unStatKey.bit1AwbStat2) {
			for (CVI_U32 j = 0; j < AWB_ZONE_NUM; j++) {
				pstAwbStat->au16ZoneAvgB[i][j] = awb_sts->au16ZoneAvgB[i][j];
				pstAwbStat->au16ZoneAvgG[i][j] = awb_sts->au16ZoneAvgG[i][j];
				pstAwbStat->au16ZoneAvgR[i][j] = awb_sts->au16ZoneAvgR[i][j];
				pstAwbStat->au16ZoneCountAll[i][j] = 0xFFFF;
			}
		}
	}
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetFocusStatistics(VI_PIPE ViPipe, ISP_AF_STATISTICS_S *pstAfStat)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstAfStat == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_U32 row, col;
	CVI_U32 afWinXNum = AF_ZONE_COLUMN, afWinYNum = AF_ZONE_ROW;
	ISP_CTX_S *pstIspCtx = CVI_NULL;
	ISP_STATISTICS_CTRL_U unStatKey;

	/*TODO@CF. Need lock when get statistic data value.*/
	ISP_GET_CTX(ViPipe, pstIspCtx);

	unStatKey = pstIspCtx->stsCfgInfo.unKey;

	ISP_AF_STATISTICS_S *af_sts;

	isp_sts_ctrl_get_af_sts(ViPipe, &af_sts);

	if (unStatKey.bit1FEAfStat) {
		for (row = 0; row < afWinYNum; row++) {
			for (col = 0; col < afWinXNum; col++) {
				pstAfStat->stFEAFStat.stZoneMetrics[row][col].u16HlCnt =
					af_sts->stFEAFStat.stZoneMetrics[row][col].u16HlCnt;
				pstAfStat->stFEAFStat.stZoneMetrics[row][col].u32v0 =
					af_sts->stFEAFStat.stZoneMetrics[row][col].u32v0;
				pstAfStat->stFEAFStat.stZoneMetrics[row][col].u64h0 =
					af_sts->stFEAFStat.stZoneMetrics[row][col].u64h0;
				pstAfStat->stFEAFStat.stZoneMetrics[row][col].u64h1 =
					af_sts->stFEAFStat.stZoneMetrics[row][col].u64h1;
			}
		}
	}

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetLightboxGain(VI_PIPE ViPipe, ISP_AWB_LightBox_Gain_S *pstAWBLightBoxGain)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstAWBLightBoxGain == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_U32 rSum = 0, bSum = 0, gSum = 0;
	CVI_U32 col, row, index = 0;
	CVI_U32 colStart, colEnd;
	CVI_U32 rowStart, rowEnd;
	CVI_S32 s32Ret;
	ISP_WB_STATISTICS_S *pstWBStat = NULL;

	pstWBStat = ISP_MALLOC(sizeof(ISP_WB_STATISTICS_S));
	if (pstWBStat == NULL) {
		ISP_LOG_ERR("%s\n", "malloc fail");
		return CVI_FAILURE;
	}
	ISP_STATISTICS_CFG_S *pstStatCfg = NULL;

	pstStatCfg = ISP_MALLOC(sizeof(ISP_STATISTICS_CFG_S));
	if (pstStatCfg == NULL) {
		ISP_LOG_ERR("%s\n", "malloc fail");
		free(pstWBStat);
		return CVI_FAILURE;
	}
	CVI_U32 centerRowNum = 0, centerColNum = 0;
	CVI_U32 rowStartOffset = 0, rowEndOffset = 0;
	CVI_U32 colStartOffset = 0, colEndOffset = 0;

	s32Ret = CVI_ISP_GetStatisticsConfig(ViPipe, pstStatCfg);
	if (s32Ret != CVI_SUCCESS) {
		ISP_LOG_DEBUG("CVI_ISP_GetStatisticsConfig fail, 0x%x\n", s32Ret);
		free(pstWBStat);
		free(pstStatCfg);
		return CVI_FAILURE;
	}
	s32Ret = CVI_ISP_GetWBStatistics(ViPipe, pstWBStat);
	if (s32Ret != CVI_SUCCESS) {
		ISP_LOG_DEBUG("CVI_ISP_GetWBStatistics fail, 0x%x\n", s32Ret);
		free(pstWBStat);
		free(pstStatCfg);
		return CVI_FAILURE;
	}

	// calculate how many block is 1/8 image.
	centerRowNum = (pstStatCfg->stWBCfg.u16ZoneRow + 7) >> 3;
	centerColNum = (pstStatCfg->stWBCfg.u16ZoneCol + 7) >> 3;

	// when 1/8 image size block num is even. End offset more.
	rowStartOffset = centerRowNum >> 1;
	rowEndOffset = centerRowNum - rowStartOffset;
	colStartOffset = centerColNum >> 1;
	colEndOffset = centerColNum - colStartOffset;

	colStart = (pstStatCfg->stWBCfg.u16ZoneCol >> 1) - colStartOffset;
	colEnd   = (pstStatCfg->stWBCfg.u16ZoneCol >> 1) + colEndOffset;
	rowStart = (pstStatCfg->stWBCfg.u16ZoneRow >> 1) - rowStartOffset;
	rowEnd   = (pstStatCfg->stWBCfg.u16ZoneRow >> 1) + rowEndOffset;
	/*Get_statistics*/
	for (row = rowStart; row < rowEnd; row++) {
		for (col = colStart; col < colEnd; col++) {
			index = row * pstStatCfg->stWBCfg.u16ZoneCol + col;
			rSum += pstWBStat->au16ZoneAvgR[0][index];
			bSum += pstWBStat->au16ZoneAvgB[0][index];
			gSum += pstWBStat->au16ZoneAvgG[0][index];
		}
	}

	rSum = (rSum == 0) ? 1 : rSum;
	bSum = (bSum == 0) ? 1 : bSum;
	// center block R/B gain for calibration. 1024 = 1x.
	pstAWBLightBoxGain->u16AvgRgain = (gSum << 10) / rSum;
	pstAWBLightBoxGain->u16AvgBgain = (gSum << 10) / bSum;

	free(pstWBStat);
	free(pstStatCfg);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetMGStatistics(VI_PIPE ViPipe, ISP_MG_STATISTICS_S *pstMgStat)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstMgStat == CVI_NULL) {
		return CVI_FAILURE;
	}

	/*TODO@CF. Need check what is MGstatistics*/
	return CVI_SUCCESS;
}

static CVI_S32 isp_check_statistics_ae_attr_valid(const ISP_AE_STATISTICS_CFG_S *pstAEStatisticsCfg)
{
	CVI_S32 ret = CVI_SUCCESS;

	CHECK_VALID_ARRAY_2D(pstAEStatisticsCfg, au8Weight, AE_WEIGHT_ZONE_ROW,
			     AE_WEIGHT_ZONE_COLUMN, 0x0, 0xF);

	return ret;
}

static CVI_S32 isp_check_statistics_wb_attr_valid(const ISP_WB_STATISTICS_CFG_S *pstWBStatisticsCfg)
{
	CVI_S32 ret = CVI_SUCCESS;

	CHECK_VALID_CONST(pstWBStatisticsCfg, u16ZoneRow, 0x0, AWB_ZONE_ORIG_ROW);
	CHECK_VALID_CONST(pstWBStatisticsCfg, u16ZoneCol, 0x0, AWB_ZONE_ORIG_COLUMN);
	CHECK_VALID_CONST(pstWBStatisticsCfg, u16BlackLevel, 0x0, 0xfff);
	CHECK_VALID_CONST(pstWBStatisticsCfg, u16WhiteLevel, (pstWBStatisticsCfg->u16BlackLevel)+1, 0xfff);

	return ret;
}

static CVI_S32 isp_check_statistics_focus_attr_valid(const ISP_FOCUS_STATISTICS_CFG_S *pstFocusStatisticsCfg)
{
	CVI_S32 ret = CVI_SUCCESS;

	//CHECK_VALID_CONST(pstFocusStatisticsCfg, stConfig.u8ThHigh, 0x0, 0xff);
	CHECK_VALID_CONST(pstFocusStatisticsCfg, stConfig.u8ThLow, 0x0,
		pstFocusStatisticsCfg->stConfig.u8ThHigh);
	CHECK_VALID_CONST(pstFocusStatisticsCfg, stConfig.u8GainLow, 0x0, 0xfe);
	CHECK_VALID_CONST(pstFocusStatisticsCfg, stConfig.u8GainHigh, 0x0, 0xfe);
	CHECK_VALID_CONST(pstFocusStatisticsCfg, stConfig.u8SlopLow, 0x0, 0xf);
	CHECK_VALID_CONST(pstFocusStatisticsCfg, stConfig.u8SlopHigh, 0x0, 0xf);

	return ret;
}

CVI_S32 CVI_ISP_SetStatisticsConfig(VI_PIPE ViPipe, const ISP_STATISTICS_CFG_S *pstStatCfg)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstStatCfg == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	ret = isp_check_statistics_ae_attr_valid(&(pstStatCfg->stAECfg));
	if (ret != CVI_SUCCESS)
		return ret;
	ret = isp_check_statistics_wb_attr_valid(&(pstStatCfg->stWBCfg));
	if (ret != CVI_SUCCESS)
		return ret;
	ret = isp_check_statistics_focus_attr_valid(&(pstStatCfg->stFocusCfg));
	if (ret != CVI_SUCCESS)
		return ret;

	memcpy(&pstIspCtx->stsCfgInfo, pstStatCfg, sizeof(ISP_STATISTICS_CFG_S));

	CVI_ISP_SetAEStatisticsConfig(ViPipe, &pstIspCtx->stsCfgInfo.stAECfg);

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetStatisticsConfig(VI_PIPE ViPipe, ISP_STATISTICS_CFG_S *pstStatCfg)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstStatCfg == CVI_NULL) {
		return CVI_FAILURE;
	}

	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	CVI_ISP_GetAEStatisticsConfig(ViPipe, &pstIspCtx->stsCfgInfo.stAECfg);

	memcpy(pstStatCfg, &pstIspCtx->stsCfgInfo, sizeof(ISP_STATISTICS_CFG_S));
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_SetModParam(const ISP_MOD_PARAM_S *pstModParam)
{
	ISP_LOG_DEBUG("+\n");
	if (pstModParam == CVI_NULL) {
		return CVI_FAILURE;
	}

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetModParam(ISP_MOD_PARAM_S *pstModParam)
{
	if (pstModParam == CVI_NULL) {
		return CVI_FAILURE;
	}

	// BotHalf = 1 means botoom half.
	pstModParam->u32IntBotHalf = 1;

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_SetRegister(VI_PIPE ViPipe, CVI_U32 u32Addr, CVI_U32 u32Value)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	CVI_S32 s32Ret = 0;

	if ((u32Addr < ISP_BASE_ADDR) || (u32Addr > (ISP_BASE_ADDR + ISP_REG_RANGE))) {
		ISP_LOG_DEBUG("addr %#x is over ISP register range\n", u32Addr);
		return CVI_FAILURE;
	}
	s32Ret = regInit();
	if (s32Ret != CVI_SUCCESS) {
		ISP_LOG_DEBUG("Init register address fail\n");
		return CVI_FAILURE;
	}
	regWrite(u32Addr, u32Value);
	regExit();
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetRegister(VI_PIPE ViPipe, CVI_U32 u32Addr, CVI_U32 *pu32Value)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pu32Value == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 s32Ret = 0;

	if ((u32Addr < ISP_BASE_ADDR) || (u32Addr > (ISP_BASE_ADDR + ISP_REG_RANGE))) {
		ISP_LOG_DEBUG("addr %#x is over ISP register range\n", u32Addr);
		return CVI_FAILURE;
	}
	s32Ret = regInit();
	if (s32Ret != CVI_SUCCESS) {
		ISP_LOG_DEBUG("Init register address fail\n");
		return CVI_FAILURE;
	}
	*pu32Value = regRead(u32Addr);
	regExit();
	return CVI_SUCCESS;
}

static CVI_S32 isp_get_module_info(VI_PIPE ViPipe, ISP_INNER_STATE_INFO_S *innerParam)
{
	CVI_S32 ret = CVI_SUCCESS;

	struct ccm_info ccm_info;
	struct blc_info blc_info;
	struct drc_algo_info drc_info;
	struct mlsc_info info;

	isp_ccm_ctrl_get_ccm_info(ViPipe, &ccm_info);
	isp_blc_ctrl_get_blc_info(ViPipe, &blc_info);
	isp_drc_ctrl_get_algo_info(ViPipe, &drc_info);
	isp_mlsc_ctrl_get_mlsc_info(ViPipe, &info);

	// Get ccm interpolation result.
	for (CVI_U32 i = 0; i < 9; i++) {
		innerParam->ccm[i] = ccm_info.CCM[i];
	}
	// Get blc interpolation result.
	innerParam->blcOffsetR = blc_info.OffsetR;
	innerParam->blcOffsetGr = blc_info.OffsetGr;
	innerParam->blcOffsetGb = blc_info.OffsetGb;
	innerParam->blcOffsetB = blc_info.OffsetB;
	innerParam->blcDgainR = blc_info.DgainR;
	innerParam->blcDgainGr = blc_info.DgainGr;
	innerParam->blcDgainGb = blc_info.DgainGb;
	innerParam->blcDgainB = blc_info.DgainB;

	// Get drc info.
	ISP_FORLOOP_SET(innerParam->drc_outbld_curve_l_lut, drc_info.drc_outbld_curve_l_lut, DRC_CURVE_L_LUT_NUM);
	ISP_FORLOOP_SET(innerParam->drc_outbld_curve_r_lut, drc_info.drc_outbld_curve_r_lut, DRC_CURVE_R_LUT_NUM);

	if (drc_info.drc_hist)
		ISP_FORLOOP_SET(innerParam->drc_hist, drc_info.drc_hist, DRC_HIST_BINS_NUM);
	if (drc_info.dci_hist)
		ISP_FORLOOP_SET(innerParam->dci_hist, drc_info.dci_hist, DCI_HIST_BINS_NUM);
	if (drc_info.rlsc_hist_r)
		ISP_FORLOOP_SET(innerParam->rlsc_hist_r, drc_info.rlsc_hist_r, RLSC_HIST_BINS_NUM);
	if (drc_info.rlsc_hist_g)
		ISP_FORLOOP_SET(innerParam->rlsc_hist_g, drc_info.rlsc_hist_g, RLSC_HIST_BINS_NUM);
	if (drc_info.rlsc_hist_b)
		ISP_FORLOOP_SET(innerParam->rlsc_hist_b, drc_info.rlsc_hist_b, RLSC_HIST_BINS_NUM);

	ISP_FORLOOP_SET(innerParam->mlscGainTable.RGain, info.lut_r, CVI_ISP_LSC_GRID_POINTS);
	ISP_FORLOOP_SET(innerParam->mlscGainTable.GGain, info.lut_g, CVI_ISP_LSC_GRID_POINTS);
	ISP_FORLOOP_SET(innerParam->mlscGainTable.BGain, info.lut_b, CVI_ISP_LSC_GRID_POINTS);

	return ret;
}

// For Tool get some parameter use at calculate IQ.
CVI_S32 CVI_ISP_QueryInnerStateInfo(VI_PIPE ViPipe, ISP_INNER_STATE_INFO_S *pstInnerStateInfo)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstInnerStateInfo == CVI_NULL) {
		return CVI_FAILURE;
	}

	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	isp_get_module_info(ViPipe, pstInnerStateInfo);

	pstInnerStateInfo->bWDRSwitchFinish = pstIspCtx->bWDRSwitchFinish;
	// exposure ratio default return 64.
	for (CVI_U32 i = 0; i < ISP_WDR_FRAME_IDX_SIZE; i++)
		pstInnerStateInfo->u32WDRExpRatioActual[i] = 64;
	if (pstIspCtx->u8SnsWDRMode == WDR_MODE_2To1_LINE) {
		pstInnerStateInfo->u32WDRExpRatioActual[ISP_WDR_FRAME_IDX_1]
			= pstIspCtx->stAeResult.u32ExpRatio;
	} else {
		// When not linear or 2TO1 mode. Print not support Log.
		if (pstIspCtx->u8SnsWDRMode != WDR_MODE_NONE) {
			ISP_LOG_DEBUG("This Wdr mode not support get exposure ratio now\n");
		}
	}
	return CVI_SUCCESS;
}

// cross-module size contract: the public 2bpp cap must track the libisp
// packed snapshot quota (max stride_2bpp = ceil(480/4) = 120 bytes/row x
// 270 rows == VI_MO_SNAPSHOT_PACKED_MAX == VI_MO_SNAPSHOT_MAX / 4)
_Static_assert(VI_MO_SNAPSHOT_PACKED_MAX == CVI_MMAP_STS_DATA_MAX,
	"CVI_MMAP_STS_DATA_MAX must equal VI_MO_SNAPSHOT_PACKED_MAX");

// TNR MO motion map (MoMp) 2bpp export: the libisp post_eof snapshot
// (isp_sts_ctrl_set_mo_sts) already extracted MoMp from the kernel's raw
// per-4x4-block byte (MoMp in bits[5:4], Mo_Acc in bits[3:0]) and packed 4
// map pixels into one byte, pixel order LSB-first:
//   out = v0 | (v1 << 2) | (v2 << 4) | (v3 << 6), rows packed independently.
// This API only bounds-checks the caller buffer and copies the packed map.
// The snapshot is a single slot overwritten in place by the ISP post_eof
// writer with no lock, so this copy may catch a frame that is being
// updated (torn frame). Accepted: the snapshot only serves the debug MoMap
// display, and each call returns whatever the latest write has produced.
CVI_S32 CVI_ISP_GetMmapSts(VI_PIPE ViPipe, CVI_U8 *pu8Buf, CVI_U32 u32BufSize,
	CVI_MMAP_STS_INFO_S *pstInfo)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if ((pu8Buf == CVI_NULL) || (pstInfo == CVI_NULL)) {
		return CVI_FAILURE;
	}

	struct isp_mo_snapshot *mo_sts = CVI_NULL;

	if ((isp_sts_ctrl_get_mo_sts(ViPipe, &mo_sts) != CVI_SUCCESS) ||
		(mo_sts == CVI_NULL) || !mo_sts->valid) {
		return CVI_FAILURE;
	}

	// the header is read exactly once: the single slot can be rewritten in
	// place by the post_eof writer while we copy, so re-reading mo_sts->*
	// after the memcpy could make pstInfo describe a different frame than
	// the bytes actually copied into pu8Buf
	CVI_U16 u16MapW = mo_sts->map_w;
	CVI_U16 u16MapH = mo_sts->map_h;
	CVI_U16 u16Stride2bpp = mo_sts->stride_2bpp;
	CVI_U32 u32FrameId = mo_sts->frame_id;

	if ((u16MapW == 0) || (u16MapH == 0)) {
		return CVI_FAILURE;
	}

	CVI_U32 u32DataSize = (CVI_U32)u16Stride2bpp * u16MapH;

	// source-side guard: stride_2bpp / map_h come from the snapshot header,
	// a corrupted header or an ABI mismatch must not turn into an
	// out-of-bounds read of snap->map
	if (u32DataSize > CVI_MMAP_STS_DATA_MAX) {
		return CVI_FAILURE;
	}

	// buffer size guard: fail without writing a single byte of pu8Buf
	// when the packed data (stride_2bpp * map_h) would not fit
	if (u32DataSize > u32BufSize) {
		return CVI_FAILURE;
	}

	memcpy(pu8Buf, mo_sts->map, u32DataSize);

	pstInfo->u16MapW = u16MapW;
	pstInfo->u16MapH = u16MapH;
	pstInfo->u16Stride2bpp = u16Stride2bpp;
	pstInfo->u16Format = 0;
	pstInfo->u32DataSize = u32DataSize;
	pstInfo->u32FrameId = u32FrameId;

	return CVI_SUCCESS;
}

// daemon-side gate for the mo snapshot path, see the declaration in
// cvi_isp.h: a plain bool write into the shared sts_ctrl runtime
CVI_S32 CVI_ISP_SetMmapSnapEnable(VI_PIPE ViPipe, CVI_BOOL bEnable)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	// only touch the runtime of pipes this process has actually mapped
	// (same door the isp-daemon2 telemetry worker uses); an unmapped
	// pipe has no valid runtime here and keeps its zero-default gate
	if (get_post_tuning_buf_addr(ViPipe) == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	// cross-process single-bool write, plain non-atomic store
	runtime->bMoSnapEn = bEnable;

	return CVI_SUCCESS;
}

//-----------------------------------------------------------------------------
//  Black Level Correction(BLC)
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_GetBlackLevelAttr(VI_PIPE ViPipe, ISP_BLACK_LEVEL_ATTR_S *pstBlackLevelAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstBlackLevelAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_BLACK_LEVEL_ATTR_S *pTemp = NULL;

	ret = isp_blc_ctrl_get_black_level_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstBlackLevelAttr, pTemp, sizeof(ISP_BLACK_LEVEL_ATTR_S));
	}

	return ret;
}

CVI_S32 CVI_ISP_SetBlackLevelAttr(VI_PIPE ViPipe, const ISP_BLACK_LEVEL_ATTR_S *pstBlackLevelAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstBlackLevelAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_blc_ctrl_set_black_level_attr(ViPipe, pstBlackLevelAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetLocalBlackLevelAttr(VI_PIPE ViPipe, ISP_LOCAL_BLACK_LEVEL_ATTR_S *pstLocalBlackLevelAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstLocalBlackLevelAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_LOCAL_BLACK_LEVEL_ATTR_S *pTemp = NULL;

	ret = isp_blc_ctrl_get_local_black_level_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstLocalBlackLevelAttr, pTemp, sizeof(ISP_LOCAL_BLACK_LEVEL_ATTR_S));
	}

	return ret;
}

CVI_S32 CVI_ISP_SetLocalBlackLevelAttr(VI_PIPE ViPipe, const ISP_LOCAL_BLACK_LEVEL_ATTR_S *pstLocalBlackLevelAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstLocalBlackLevelAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_blc_ctrl_set_local_black_level_attr(ViPipe, pstLocalBlackLevelAttr);

	return ret;
}

//-----------------------------------------------------------------------------
//  Dead pixel correction (DPC)
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetDPDynamicAttr(VI_PIPE ViPipe, const ISP_DP_DYNAMIC_ATTR_S *pstDPCDynamicAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstDPCDynamicAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_dpc_ctrl_set_dp_dynamic_attr(ViPipe, pstDPCDynamicAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetDPDynamicAttr(VI_PIPE ViPipe, ISP_DP_DYNAMIC_ATTR_S *pstDPCDynamicAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstDPCDynamicAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_DP_DYNAMIC_ATTR_S *pTemp = NULL;

	ret = isp_dpc_ctrl_get_dp_dynamic_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstDPCDynamicAttr, pTemp, sizeof(ISP_DP_DYNAMIC_ATTR_S));
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  Crosstalk
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetCrosstalkAttr(VI_PIPE ViPipe, const ISP_CROSSTALK_ATTR_S *pstCrosstalkAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCrosstalkAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_crosstalk_ctrl_set_crosstalk_attr(ViPipe, pstCrosstalkAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetCrosstalkAttr(VI_PIPE ViPipe, ISP_CROSSTALK_ATTR_S *pstCrosstalkAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCrosstalkAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_CROSSTALK_ATTR_S *pTemp = NULL;

	ret = isp_crosstalk_ctrl_get_crosstalk_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstCrosstalkAttr, pTemp, sizeof(ISP_CROSSTALK_ATTR_S));
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  Bayer domain noise reduction (BNR)
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetBNRAttr(VI_PIPE ViPipe, const ISP_BNR_ATTR_S *pstBNRAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstBNRAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_bnr_ctrl_set_bnr_attr(ViPipe, pstBNRAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetBNRAttr(VI_PIPE ViPipe, ISP_BNR_ATTR_S *pstBNRAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstBNRAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_BNR_ATTR_S *pTemp = NULL;

	ret = isp_bnr_ctrl_get_bnr_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstBNRAttr, pTemp, sizeof(ISP_BNR_ATTR_S));
	}

	return ret;
}

CVI_S32 CVI_ISP_SetBNRFilterAttr(VI_PIPE ViPipe, const ISP_BNR_FILTER_ATTR_S *pstBNRFilterAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstBNRFilterAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_bnr_ctrl_set_bnr_filter_attr(ViPipe, pstBNRFilterAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetBNRFilterAttr(VI_PIPE ViPipe, ISP_BNR_FILTER_ATTR_S *pstBNRFilterAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstBNRFilterAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_BNR_FILTER_ATTR_S *pTemp = NULL;

	ret = isp_bnr_ctrl_get_bnr_filter_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstBNRFilterAttr, pTemp, sizeof(ISP_BNR_FILTER_ATTR_S));
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  Demosaic
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetDemosaicAttr(VI_PIPE ViPipe, const ISP_DEMOSAIC_ATTR_S *pstDemosaicAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstDemosaicAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_demosaic_ctrl_set_demosaic_attr(ViPipe, pstDemosaicAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetDemosaicAttr(VI_PIPE ViPipe, ISP_DEMOSAIC_ATTR_S *pstDemosaicAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstDemosaicAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_DEMOSAIC_ATTR_S *pTemp = NULL;

	ret = isp_demosaic_ctrl_get_demosaic_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstDemosaicAttr, pTemp, sizeof(ISP_DEMOSAIC_ATTR_S));
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  Mesh lens shading correction (MLSC)
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetMeshShadingAttr(VI_PIPE ViPipe, const ISP_MESH_SHADING_ATTR_S *pstMeshShadingAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstMeshShadingAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_mlsc_ctrl_set_mesh_shading_attr(ViPipe, pstMeshShadingAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetMeshShadingAttr(VI_PIPE ViPipe, ISP_MESH_SHADING_ATTR_S *pstMeshShadingAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstMeshShadingAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_MESH_SHADING_ATTR_S *pTemp = NULL;

	ret = isp_mlsc_ctrl_get_mesh_shading_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstMeshShadingAttr, pTemp, sizeof(ISP_MESH_SHADING_ATTR_S));
	}

	return ret;
}

CVI_S32 CVI_ISP_SetMeshShadingGainLutAttr(VI_PIPE ViPipe
	, const ISP_MESH_SHADING_GAIN_LUT_ATTR_S *pstMeshShadingGainLutAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstMeshShadingGainLutAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_mlsc_ctrl_set_mesh_shading_gain_lut_attr(ViPipe, pstMeshShadingGainLutAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetMeshShadingGainLutAttr(VI_PIPE ViPipe, ISP_MESH_SHADING_GAIN_LUT_ATTR_S *pstMeshShadingGainLutAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstMeshShadingGainLutAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_MESH_SHADING_GAIN_LUT_ATTR_S *pTemp = NULL;

	ret = isp_mlsc_ctrl_get_mesh_shading_gain_lut_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstMeshShadingGainLutAttr, pTemp,
			sizeof(ISP_MESH_SHADING_GAIN_LUT_ATTR_S));
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  Radial lens shading correction (RLSC)
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetRadialShadingAttr(VI_PIPE ViPipe, const ISP_RADIAL_SHADING_ATTR_S *pstRadialShadingAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstRadialShadingAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_rlsc_ctrl_set_radial_shading_attr(ViPipe, pstRadialShadingAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetRadialShadingAttr(VI_PIPE ViPipe, ISP_RADIAL_SHADING_ATTR_S *pstRadialShadingAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstRadialShadingAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_RADIAL_SHADING_ATTR_S *pTemp = NULL;

	ret = isp_rlsc_ctrl_get_radial_shading_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstRadialShadingAttr, pTemp, sizeof(ISP_RADIAL_SHADING_ATTR_S));
	}

	return ret;
}

CVI_S32 CVI_ISP_SetRadialShadingGainLutAttr(VI_PIPE ViPipe, const ISP_RADIAL_SHADING_GAIN_LUT_ATTR_S *pstRadialShadingGainLutAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstRadialShadingGainLutAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_rlsc_ctrl_set_radial_shading_gain_lut_attr(ViPipe, pstRadialShadingGainLutAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetRadialShadingGainLutAttr(VI_PIPE ViPipe, ISP_RADIAL_SHADING_GAIN_LUT_ATTR_S *pstRadialShadingGainLutAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstRadialShadingGainLutAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_RADIAL_SHADING_GAIN_LUT_ATTR_S *pTemp = NULL;

	ret = isp_rlsc_ctrl_get_radial_shading_gain_lut_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstRadialShadingGainLutAttr, pTemp,
			sizeof(ISP_RADIAL_SHADING_GAIN_LUT_ATTR_S));
	}

	return ret;
}

//  CCM
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetSaturationAttr(VI_PIPE ViPipe, const ISP_SATURATION_ATTR_S *pstSaturationAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstSaturationAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_ccm_ctrl_set_saturation_attr(ViPipe, pstSaturationAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetSaturationAttr(VI_PIPE ViPipe, ISP_SATURATION_ATTR_S *pstSaturationAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstSaturationAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_SATURATION_ATTR_S *pTemp = NULL;

	ret = isp_ccm_ctrl_get_saturation_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstSaturationAttr, pTemp, sizeof(ISP_SATURATION_ATTR_S));
	}

	return ret;
}

CVI_S32 CVI_ISP_SetCCMSaturationAttr(VI_PIPE ViPipe, const ISP_CCM_SATURATION_ATTR_S *pstCCMSaturationAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCCMSaturationAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_ccm_ctrl_set_ccm_saturation_attr(ViPipe, pstCCMSaturationAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetCCMSaturationAttr(VI_PIPE ViPipe, ISP_CCM_SATURATION_ATTR_S *pstCCMSaturationAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCCMSaturationAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_CCM_SATURATION_ATTR_S *pTemp = NULL;

	ret = isp_ccm_ctrl_get_ccm_saturation_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstCCMSaturationAttr, pTemp, sizeof(ISP_CCM_SATURATION_ATTR_S));
	}

	return ret;
}

CVI_S32 CVI_ISP_SetCCMAttr(VI_PIPE ViPipe, const ISP_CCM_ATTR_S *pstCCMAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCCMAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_ccm_ctrl_set_ccm_attr(ViPipe, pstCCMAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetCCMAttr(VI_PIPE ViPipe, ISP_CCM_ATTR_S *pstCCMAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCCMAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_CCM_ATTR_S *pTemp = NULL;

	ret = isp_ccm_ctrl_get_ccm_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstCCMAttr, pTemp, sizeof(ISP_CCM_ATTR_S));
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  CSC
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetCSCAttr(VI_PIPE ViPipe, const ISP_CSC_ATTR_S *pstCscAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCscAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_csc_ctrl_set_csc_attr(ViPipe, pstCscAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetCSCAttr(VI_PIPE ViPipe, ISP_CSC_ATTR_S *pstCscAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCscAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_CSC_ATTR_S *pTemp = NULL;

	ret = isp_csc_ctrl_get_csc_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstCscAttr, pTemp, sizeof(ISP_CSC_ATTR_S));
	}

	return ret;
}
//-----------------------------------------------------------------------------
//  Color tone
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetColorToneAttr(VI_PIPE ViPipe, const ISP_COLOR_TONE_ATTR_S *pstColorToneAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstColorToneAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_wb_ctrl_set_wb_colortone_attr(ViPipe, pstColorToneAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetColorToneAttr(VI_PIPE ViPipe, ISP_COLOR_TONE_ATTR_S *pstColorToneAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstColorToneAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_COLOR_TONE_ATTR_S *pTemp = NULL;

	ret = isp_wb_ctrl_get_wb_colortone_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstColorToneAttr, pTemp, sizeof(ISP_COLOR_TONE_ATTR_S));
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  DRC
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetDRCAttr(VI_PIPE ViPipe, const ISP_DRC_ATTR_S *pstDRCAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstDRCAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_drc_ctrl_set_drc_attr(ViPipe, pstDRCAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetDRCAttr(VI_PIPE ViPipe, ISP_DRC_ATTR_S *pstDRCAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstDRCAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_DRC_ATTR_S *pTemp = NULL;

	ret = isp_drc_ctrl_get_drc_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstDRCAttr, pTemp, sizeof(ISP_DRC_ATTR_S));
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  Gamma
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetGammaAttr(VI_PIPE ViPipe, const ISP_GAMMA_ATTR_S *pstGammaAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstGammaAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_rgbgamma_ctrl_set_gamma_attr(ViPipe, pstGammaAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetGammaAttr(VI_PIPE ViPipe, ISP_GAMMA_ATTR_S *pstGammaAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstGammaAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_GAMMA_ATTR_S *pTemp = NULL;

	ret = isp_rgbgamma_ctrl_get_gamma_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstGammaAttr, pTemp, sizeof(ISP_GAMMA_ATTR_S));
	}

	return ret;
}

CVI_S32 CVI_ISP_GetGammaCurveByType(VI_PIPE ViPipe,
	ISP_GAMMA_ATTR_S *pstGammaAttr, const ISP_GAMMA_CURVE_TYPE_E curveType)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstGammaAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	pstGammaAttr->Enable = CVI_TRUE;
	pstGammaAttr->enCurveType = curveType;
	ret = isp_rgbgamma_ctrl_get_gamma_curve_by_type(ViPipe, curveType, pstGammaAttr->Table);

	return ret;
}

//-----------------------------------------------------------------------------
//  LDCI
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetLDCIAttr(VI_PIPE ViPipe, const ISP_LDCI_ATTR_S *pstLDCIAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstLDCIAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_ldci_ctrl_set_ldci_attr(ViPipe, pstLDCIAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetLDCIAttr(VI_PIPE ViPipe, ISP_LDCI_ATTR_S *pstLDCIAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstLDCIAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_LDCI_ATTR_S *pstTemp = NULL;

	ret = isp_ldci_ctrl_get_ldci_attr(ViPipe, &pstTemp);
	if (pstTemp != NULL) {
		memcpy(pstLDCIAttr, pstTemp, sizeof(ISP_LDCI_ATTR_S));
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  DCI
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetDCIAttr(VI_PIPE ViPipe, const ISP_DCI_ATTR_S *pstDCIAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstDCIAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_dci_ctrl_set_dci_attr(ViPipe, pstDCIAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetDCIAttr(VI_PIPE ViPipe, ISP_DCI_ATTR_S *pstDCIAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstDCIAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_DCI_ATTR_S *pstTemp = NULL;

	ret = isp_dci_ctrl_get_dci_attr(ViPipe, &pstTemp);
	if (pstTemp != NULL) {
		memcpy(pstDCIAttr, pstTemp, sizeof(ISP_DCI_ATTR_S));
	}

	return ret;
}

static int cmp_gamma_curve_by_lv(const void *a, const void *b)
{
	const ISP_DCI_GAMMA_CURVE_ATTR_S *ga = (const ISP_DCI_GAMMA_CURVE_ATTR_S *)a;
	const ISP_DCI_GAMMA_CURVE_ATTR_S *gb = (const ISP_DCI_GAMMA_CURVE_ATTR_S *)b;

	if (ga->Lv < gb->Lv) return -1;
	if (ga->Lv > gb->Lv) return 1;
	return 0;
}

CVI_S32 CVI_ISP_SetDciAutoGammaAttr(VI_PIPE ViPipe, const ISP_DCI_AUTO_GAMMA_ATTR_S *pstGammaAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstGammaAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	qsort((ISP_DCI_AUTO_GAMMA_ATTR_S *)pstGammaAttr->GammaTab, pstGammaAttr->GammaTabNum,
		sizeof(ISP_DCI_GAMMA_CURVE_ATTR_S), cmp_gamma_curve_by_lv);

	ret = isp_dci_ctrl_set_dci_auto_gamma_attr(ViPipe, pstGammaAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetDciAutoGammaAttr(VI_PIPE ViPipe, ISP_DCI_AUTO_GAMMA_ATTR_S *pstGammaAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstGammaAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_DCI_AUTO_GAMMA_ATTR_S *pTemp = NULL;

	ret = isp_dci_ctrl_get_dci_auto_gamma_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstGammaAttr, pTemp, sizeof(ISP_DCI_AUTO_GAMMA_ATTR_S));
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  CA (CA/CP)
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetCAAttr(VI_PIPE ViPipe, const ISP_CA_ATTR_S *pstCAAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCAAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_ca_ctrl_set_ca_attr(ViPipe, pstCAAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetCAAttr(VI_PIPE ViPipe, ISP_CA_ATTR_S *pstCAAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCAAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_CA_ATTR_S *pTemp = NULL;

	ret = isp_ca_ctrl_get_ca_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstCAAttr, pTemp, sizeof(ISP_CA_ATTR_S));
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  CA2
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetCA2Attr(VI_PIPE ViPipe, const ISP_CA2_ATTR_S *pstCA2Attr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCA2Attr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_ca2_ctrl_set_ca2_attr(ViPipe, pstCA2Attr);

	return ret;
}

CVI_S32 CVI_ISP_GetCA2Attr(VI_PIPE ViPipe, ISP_CA2_ATTR_S *pstCA2Attr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCA2Attr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_CA2_ATTR_S *pTemp = NULL;

	ret = isp_ca2_ctrl_get_ca2_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstCA2Attr, pTemp, sizeof(ISP_CA2_ATTR_S));
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  PreSharpen
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetPreSharpenAttr(VI_PIPE ViPipe, const ISP_PRESHARPEN_ATTR_S *pstPreSharpenAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstPreSharpenAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_presharpen_ctrl_set_presharpen_attr(ViPipe, pstPreSharpenAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetPreSharpenAttr(VI_PIPE ViPipe, ISP_PRESHARPEN_ATTR_S *pstPreSharpenAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstPreSharpenAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_PRESHARPEN_ATTR_S *pTemp = NULL;

	ret = isp_presharpen_ctrl_get_presharpen_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstPreSharpenAttr, pTemp, sizeof(ISP_PRESHARPEN_ATTR_S));
	}

	return ret;
}

CVI_S32 CVI_ISP_SetPreSharpenRefineAttr(VI_PIPE ViPipe, const ISP_PRESHARPEN_REFINE_ATTR_S *pstRefineAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstRefineAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_presharpen_ctrl_set_presharpen_refine_attr(ViPipe, pstRefineAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetPreSharpenRefineAttr(VI_PIPE ViPipe, ISP_PRESHARPEN_REFINE_ATTR_S *pstRefineAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstRefineAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_PRESHARPEN_REFINE_ATTR_S *pTemp = NULL;

	ret = isp_presharpen_ctrl_get_presharpen_refine_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstRefineAttr, pTemp, sizeof(ISP_PRESHARPEN_REFINE_ATTR_S));
	}

	return ret;
}

CVI_S32 CVI_ISP_SetPreSharpenEdgeExtAttr(VI_PIPE ViPipe, const ISP_PRESHARPEN_EDGE_EXT_ATTR_S *pstEdgeExtAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstEdgeExtAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_presharpen_ctrl_set_presharpen_edge_ext_attr(ViPipe, pstEdgeExtAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetPreSharpenEdgeExtAttr(VI_PIPE ViPipe, ISP_PRESHARPEN_EDGE_EXT_ATTR_S *pstEdgeExtAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstEdgeExtAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_PRESHARPEN_EDGE_EXT_ATTR_S *pTemp = NULL;

	ret = isp_presharpen_ctrl_get_presharpen_edge_ext_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstEdgeExtAttr, pTemp, sizeof(ISP_PRESHARPEN_EDGE_EXT_ATTR_S));
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  Time-domain noise reduction (TNR)
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_GetTNRAttr(VI_PIPE ViPipe, ISP_TNR_ATTR_S *pstTNRAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstTNRAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_TNR_ATTR_S *pTemp = NULL;

	ret = isp_tnr_ctrl_get_tnr_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstTNRAttr, pTemp, sizeof(ISP_TNR_ATTR_S));
	}

	return ret;
}

CVI_S32 CVI_ISP_GetTNRMdAttr(VI_PIPE ViPipe, ISP_TNR_MD_ATTR_S *pstTNRMdAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstTNRMdAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_TNR_MD_ATTR_S *pTemp = NULL;

	ret = isp_tnr_ctrl_get_tnr_md_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstTNRMdAttr, pTemp, sizeof(ISP_TNR_MD_ATTR_S));
	}

	return ret;
}

CVI_S32 CVI_ISP_GetTNRNrAttr(VI_PIPE ViPipe, ISP_TNR_NR_ATTR_S *pstTNRNRAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstTNRNRAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_TNR_NR_ATTR_S *pTemp = NULL;

	ret = isp_tnr_ctrl_get_tnr_nr_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstTNRNRAttr, pTemp, sizeof(ISP_TNR_NR_ATTR_S));
	}

	return ret;
}

CVI_S32 CVI_ISP_SetTNRAttr(VI_PIPE ViPipe, const ISP_TNR_ATTR_S *pstTNRAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstTNRAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_tnr_ctrl_set_tnr_attr(ViPipe, pstTNRAttr);

	return ret;
}

CVI_S32 CVI_ISP_SetTNRMdAttr(VI_PIPE ViPipe, const ISP_TNR_MD_ATTR_S *pstTNRMdAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstTNRMdAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_tnr_ctrl_set_tnr_md_attr(ViPipe, pstTNRMdAttr);

	return ret;
}

CVI_S32 CVI_ISP_SetTNRNrAttr(VI_PIPE ViPipe, const ISP_TNR_NR_ATTR_S *pstTNRNRAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstTNRNRAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_tnr_ctrl_set_tnr_nr_attr(ViPipe, pstTNRNRAttr);

	return ret;
}

//-----------------------------------------------------------------------------
//  CA2 (CA-lite)
//-----------------------------------------------------------------------------
#if 0
CVI_S32 CVI_ISP_SetCA2Attr(VI_PIPE ViPipe, const ISP_CA2_ATTR_S *pstCA2Attr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCA2Attr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_ca2_ctrl_set_ca2_attr(ViPipe, pstCA2Attr);

	return ret;
}

CVI_S32 CVI_ISP_GetCA2Attr(VI_PIPE ViPipe, ISP_CA2_ATTR_S *pstCA2Attr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCA2Attr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	ISP_CA2_ATTR_S *pTemp = NULL;

	ret = isp_ca2_ctrl_get_ca2_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstCA2Attr, pTemp, sizeof(ISP_CA2_ATTR_S));
	}

	return ret;
}
#endif

//-----------------------------------------------------------------------------
//  CNR
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetCNRAttr(VI_PIPE ViPipe, const ISP_CNR_ATTR_S *pstCNRAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCNRAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	/* CnrBypass2 maps to the cmodel-only register reg_cnr_chra_in_bypass;
	 * the cv190x RTL only has CnrBypass1 -> cnr_m_chra_bypass. The field is
	 * deprecated on silicon; the parameter table and tuning guide say so.
	 * No log here on purpose: a process-wide warn-once flag would hide the
	 * condition on the second pipe/sensor.
	 */
	ret = isp_cnr_ctrl_set_cnr_attr(ViPipe, pstCNRAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetCNRAttr(VI_PIPE ViPipe, ISP_CNR_ATTR_S *pstCNRAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCNRAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_CNR_ATTR_S *pTemp = NULL;

	ret = isp_cnr_ctrl_get_cnr_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstCNRAttr, pTemp, sizeof(ISP_CNR_ATTR_S));
	}

	return ret;
}

CVI_S32 CVI_ISP_SetCNRFilterAttr(VI_PIPE ViPipe, const ISP_CNR_FILTER_ATTR_S *pstCNRFilterAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCNRFilterAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_cnr_ctrl_set_cnr_filter_attr(ViPipe, pstCNRFilterAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetCNRFilterAttr(VI_PIPE ViPipe, ISP_CNR_FILTER_ATTR_S *pstCNRFilterAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCNRFilterAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_CNR_FILTER_ATTR_S *pTemp = NULL;

	ret = isp_cnr_ctrl_get_cnr_filter_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstCNRFilterAttr, pTemp, sizeof(ISP_CNR_FILTER_ATTR_S));
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  Sharpen
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetSharpenAttr(VI_PIPE ViPipe, const ISP_SHARPEN_ATTR_S *pstSharpenAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstSharpenAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_sharpen_ctrl_set_sharpen_attr(ViPipe, pstSharpenAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetSharpenAttr(VI_PIPE ViPipe, ISP_SHARPEN_ATTR_S *pstSharpenAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstSharpenAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_SHARPEN_ATTR_S *pTemp = NULL;

	ret = isp_sharpen_ctrl_get_sharpen_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstSharpenAttr, pTemp, sizeof(ISP_SHARPEN_ATTR_S));
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  Y Contrast
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetYContrastAttr(VI_PIPE ViPipe, const ISP_YCONTRAST_ATTR_S *pstYContrastAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstYContrastAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_ycontrast_ctrl_set_ycontrast_attr(ViPipe, pstYContrastAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetYContrastAttr(VI_PIPE ViPipe, ISP_YCONTRAST_ATTR_S *pstYContrastAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstYContrastAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_YCONTRAST_ATTR_S *pTemp = NULL;

	ret = isp_ycontrast_ctrl_get_ycontrast_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstYContrastAttr, pTemp, sizeof(ISP_YCONTRAST_ATTR_S));
	}

	return ret;
}
//  Mono
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetMonoAttr(VI_PIPE ViPipe, const ISP_MONO_ATTR_S *pstMonoAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstMonoAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_mono_ctrl_set_mono_attr(ViPipe, pstMonoAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetMonoAttr(VI_PIPE ViPipe, ISP_MONO_ATTR_S *pstMonoAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstMonoAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_MONO_ATTR_S *pTemp = NULL;

	ret = isp_mono_ctrl_get_mono_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstMonoAttr, pTemp, sizeof(ISP_MONO_ATTR_S));
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  CCTRL (Color Control)
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetCCtrlAttr(VI_PIPE ViPipe, const ISP_CCTRL_ATTR_S *pstCCtrlAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCCtrlAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_cctrl_ctrl_set_cctrl_attr(ViPipe, pstCCtrlAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetCCtrlAttr(VI_PIPE ViPipe, ISP_CCTRL_ATTR_S *pstCCtrlAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCCtrlAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_CCTRL_ATTR_S *pTemp = NULL;

	ret = isp_cctrl_ctrl_get_cctrl_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstCCtrlAttr, pTemp, sizeof(ISP_CCTRL_ATTR_S));
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  CADJ (Color Adjust)
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetCAdjAttr(VI_PIPE ViPipe, const ISP_CADJ_ATTR_S *pstCAdjAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCAdjAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_cadj_ctrl_set_cadj_attr(ViPipe, pstCAdjAttr);

	return ret;
}

CVI_S32 CVI_ISP_GetCAdjAttr(VI_PIPE ViPipe, ISP_CADJ_ATTR_S *pstCAdjAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstCAdjAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const ISP_CADJ_ATTR_S *pTemp = NULL;

	ret = isp_cadj_ctrl_get_cadj_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {
		memcpy(pstCAdjAttr, pTemp, sizeof(ISP_CADJ_ATTR_S));
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  Noise Profile
//-----------------------------------------------------------------------------
CVI_S32 CVI_ISP_SetNoiseProfileAttr(VI_PIPE ViPipe, const ISP_CMOS_NOISE_CALIBRATION_S *pstNoiseProfileAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstNoiseProfileAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	ISP_CMOS_NOISE_CALIBRATION_S *p = CVI_NULL;

	isp_mgr_buf_get_np_addr(ViPipe, (CVI_VOID **) &p);

	memcpy((CVI_VOID *) p, pstNoiseProfileAttr, sizeof(*pstNoiseProfileAttr));

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetNoiseProfileAttr(VI_PIPE ViPipe, ISP_CMOS_NOISE_CALIBRATION_S *pstNoiseProfileAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstNoiseProfileAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	ISP_CMOS_NOISE_CALIBRATION_S *p = CVI_NULL;

	isp_mgr_buf_get_np_addr(ViPipe, (CVI_VOID **) &p);

	memcpy(pstNoiseProfileAttr, p, sizeof(*pstNoiseProfileAttr));

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_IrAutoRunOnce(ISP_DEV IspDev, ISP_IR_AUTO_ATTR_S *pstIrAttr)
{
#define IR_WB_GAIN_FORMAT	256
#define	IR_WB_MAX_GAIN		4096
#define IR_DIV_0_TO_1(a)	((0 == (a)) ? 1 : (a))

	CHECK_DEV_VALUE(IspDev);
	if (pstIrAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (!pstIrAttr->bEnable) {
		pstIrAttr->enIrSwitch = ISP_IR_SWITCH_NONE;
		return CVI_SUCCESS;
	}

	ISP_EXP_INFO_S aeInfo;
	CVI_U16 grayWorldRgain, grayWorldBgain;
	CVI_U32 RGRatio, BGRatio, minRG, maxRG, minBG, maxBG;
	CVI_U32 normal2IrISO, ir2NormalISO;

	CVI_ISP_QueryExposureInfo(IspDev, &aeInfo);
	CVI_ISP_GetGrayWorldAwbInfo(IspDev, &grayWorldRgain, &grayWorldBgain);

	RGRatio = IR_WB_GAIN_FORMAT * 1024 / IR_DIV_0_TO_1(grayWorldRgain);
	BGRatio = IR_WB_GAIN_FORMAT * 1024 / IR_DIV_0_TO_1(grayWorldBgain);

	minRG = MIN(pstIrAttr->u32RGMin, IR_WB_MAX_GAIN);
	maxRG = MIN(pstIrAttr->u32RGMax, IR_WB_MAX_GAIN);
	minBG = MIN(pstIrAttr->u32BGMin, IR_WB_MAX_GAIN);
	maxBG = MIN(pstIrAttr->u32BGMax, IR_WB_MAX_GAIN);

	if (minRG > maxRG)
		minRG = maxRG;

	if (minBG > maxBG)
		minBG = maxBG;

	normal2IrISO = pstIrAttr->u32Normal2IrIsoThr;
	ir2NormalISO = pstIrAttr->u32Ir2NormalIsoThr;
	ir2NormalISO = (ir2NormalISO < 100) ? 100 : ir2NormalISO;
	if (normal2IrISO < ir2NormalISO)
		normal2IrISO = ir2NormalISO;

	if (pstIrAttr->enIrStatus == ISP_IR_STATUS_NORMAL) {
		pstIrAttr->enIrSwitch = (aeInfo.u32ISO >= normal2IrISO) ?
			ISP_IR_SWITCH_TO_IR : ISP_IR_SWITCH_NONE;
	} else {
		pstIrAttr->enIrSwitch = (aeInfo.u32ISO <= ir2NormalISO &&
			(RGRatio < minRG || RGRatio > maxRG ||
			BGRatio < minBG || BGRatio > maxBG)) ?
			ISP_IR_SWITCH_TO_NORMAL : ISP_IR_SWITCH_NONE;
	}

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_DumpHwRegisterToFile(VI_PIPE ViPipe, FILE *fp)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (fp == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	return ret;
}

CVI_S32 CVI_ISP_DumpFrameRawInfoToFile(VI_PIPE ViPipe, FILE *fp)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (fp == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_dbg_dumpFrameRawInfoToFile(ViPipe, fp);

	return ret;
}

CVI_S32 CVI_ISP_QueryWBInfo(VI_PIPE ViPipe, ISP_WB_INFO_S *pstWBInfo)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstWBInfo == CVI_NULL) {
		return CVI_FAILURE;
	}

	ISP_WB_Q_INFO_S	tWBQInfo;
	struct ccm_info ccm;

	if (CVI_AWB_QueryInfo(ViPipe, &tWBQInfo) != CVI_SUCCESS) {
		return CVI_FAILURE;
	}

	isp_ccm_ctrl_get_ccm_info(ViPipe, &ccm);

	for (uint32_t idx = 0; idx < CCM_MATRIX_SIZE; ++idx) {
		CVI_S16 s16CCM = (CVI_S16)ccm.CCM[idx];

		if (s16CCM >= 0) {
			pstWBInfo->au16CCM[idx] = s16CCM;
		} else {
			pstWBInfo->au16CCM[idx] = -s16CCM;
			pstWBInfo->au16CCM[idx] |= 0x8000;
		}
	}

	pstWBInfo->u16Rgain = tWBQInfo.u16Rgain;
	pstWBInfo->u16Grgain = tWBQInfo.u16Grgain;
	pstWBInfo->u16Gbgain = tWBQInfo.u16Gbgain;
	pstWBInfo->u16Bgain = tWBQInfo.u16Bgain;
	pstWBInfo->u16Saturation = tWBQInfo.u16Saturation;
	pstWBInfo->u16ColorTemp = tWBQInfo.u16ColorTemp;
	pstWBInfo->u16LS0CT = tWBQInfo.u16LS0CT;
	pstWBInfo->u16LS1CT = tWBQInfo.u16LS1CT;
	pstWBInfo->u16LS0Area = tWBQInfo.u16LS0Area;
	pstWBInfo->u16LS1Area = tWBQInfo.u16LS1Area;
	pstWBInfo->u8MultiDegree = tWBQInfo.u8MultiDegree;
	pstWBInfo->u16ActiveShift = tWBQInfo.u16ActiveShift;
	pstWBInfo->u32FirstStableTime = tWBQInfo.u32FirstStableTime;
	pstWBInfo->enInOutStatus = tWBQInfo.enInOutStatus;
	pstWBInfo->s16Bv = tWBQInfo.s16Bv;

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_SetStitchAttr(VI_PIPE ViPipe, ISP_STITCH_ATTR_S *pstStitchAttr)
{
	ISP_LOG_DEBUG("+\n");
	if (pstStitchAttr == CVI_NULL) {
		ISP_LOG_ERR("ViPipe %d pstStitchAttr = NULL\n", ViPipe);
		return CVI_FAILURE;
	}
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM) ||
		pstStitchAttr->u8Group >= MAX_STITCH_GROUP) {
		ISP_LOG_ERR("ViPipe %d or Grop %d error\n", ViPipe, pstStitchAttr->u8Group);
		return -ENODEV;
	}

	ISP_CTX_S * pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);
	memcpy(&pstIspCtx->stStitchAttr, pstStitchAttr, sizeof(ISP_STITCH_ATTR_S));

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetStitchAttr(VI_PIPE ViPipe, ISP_STITCH_ATTR_S *pstStitchAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}
	if (pstStitchAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	ISP_CTX_S * pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);
	memcpy(pstStitchAttr, &pstIspCtx->stStitchAttr, sizeof(ISP_STITCH_ATTR_S));

	return CVI_SUCCESS;
}

static CVI_S32 isp_stitch_calibration(VI_PIPE ViPipe, ISP_STITCH_ATTR_S *pAttr, CVI_U8 chnNum)
{
#define STITCH_GAIN_BASE 1024
#define AE_CHANNEL_GR (1)
#define AE_CHANNEL_GB (2)
#define VALUE_MIN	  (20)
#define VALUE_MAX	  (900)

	typedef struct _STITCH_CALIBRATION_INFO {
		CVI_U8 u8Group;
		CVI_U16 centerLuma;
		CVI_U16 rGain;
		CVI_U16 bGain;
	} STITCH_CALIBRATION_INFO;

	static STITCH_CALIBRATION_INFO stitchCalibInfo[VI_MAX_PIPE_NUM] = {0};

	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM) ||
		(chnNum > VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d or chnNum %d value error\n", ViPipe, chnNum);
		return -ENODEV;
	}

	if (pAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	ISP_AE_STATISTICS_COMPAT_S * ae_sts;
	ISP_WB_STATISTICS_S *awb_sts;
	ISP_FE_AE_STAT_3_S aeLumaStat;
	ISP_WB_STATISTICS_S wbStat;
	CVI_U32 GValue, i, row, column, idx, centerCnt = 0, centerG = 0;
	CVI_U16 RGain = 0, BGain = 0, pixelR, pixelG, pixelB;
	CVI_U8 centerRowStart, centerRowEnd, centerColumnStart, centerColumnEnd;
	CVI_U64 u64TotalPixelSumR = 0, u64TotalPixelSumB = 0;
	VI_PIPE maxPipe = ViPipe;

	isp_sts_ctrl_get_ae_sts(ViPipe, &ae_sts);
	isp_sts_ctrl_get_awb_sts(ViPipe, &awb_sts);

	memcpy(&aeLumaStat, &ae_sts->aeStat3[0], sizeof(ISP_FE_AE_STAT_3_S));
	memcpy(&wbStat, awb_sts, sizeof(ISP_WB_STATISTICS_S));

	centerRowStart = AE_ZONE_ROW / 2 - AE_ZONE_ROW / 4;
	centerRowEnd = AE_ZONE_ROW / 2 + AE_ZONE_ROW / 4;
	centerColumnStart = AE_ZONE_COLUMN / 2 - AE_ZONE_COLUMN / 4;
	centerColumnEnd = AE_ZONE_COLUMN / 2 + AE_ZONE_COLUMN / 4;

	for (row = centerRowStart; row < centerRowEnd; row++) {
		for (column = centerColumnStart; column < centerColumnEnd; column++) {
			GValue = (aeLumaStat.au16ZoneAvg[ISP_CHANNEL_LE][row][column][AE_CHANNEL_GR] +
					aeLumaStat.au16ZoneAvg[ISP_CHANNEL_LE][row][column][AE_CHANNEL_GB]) / 2;
			if (GValue > VALUE_MIN && GValue < VALUE_MAX) {
				centerCnt++;
				centerG += GValue;
			}
		}
	}
	stitchCalibInfo[ViPipe].centerLuma = centerG / centerCnt;

	centerRowStart = AWB_ZONE_ORIG_ROW / 2 - AWB_ZONE_ORIG_ROW / 4;
	centerRowEnd = AWB_ZONE_ORIG_ROW / 2 + AWB_ZONE_ORIG_ROW / 4;
	centerColumnStart = AWB_ZONE_ORIG_COLUMN / 2 - AWB_ZONE_ORIG_COLUMN / 4;
	centerColumnEnd = AWB_ZONE_ORIG_COLUMN / 2 + AWB_ZONE_ORIG_COLUMN / 4;

	for (row = centerRowStart; row < centerRowEnd; row++) {
		for (column = centerColumnStart; column < centerColumnEnd; column++) {
			idx = column * AWB_ZONE_ORIG_COLUMN + row;
			pixelR = wbStat.au16ZoneAvgR[ISP_CHANNEL_LE][idx];
			pixelG = wbStat.au16ZoneAvgG[ISP_CHANNEL_LE][idx];
			pixelB = wbStat.au16ZoneAvgB[ISP_CHANNEL_LE][idx];

			if ((pixelR > VALUE_MIN && pixelR < VALUE_MAX) &&
				(pixelG > VALUE_MIN && pixelG < VALUE_MAX) &&
				(pixelB > VALUE_MIN && pixelB < VALUE_MAX)) {
				RGain = pixelG * STITCH_GAIN_BASE / pixelR;
				BGain = pixelG * STITCH_GAIN_BASE / pixelB;
				u64TotalPixelSumR += RGain;
				u64TotalPixelSumB += BGain;
				centerCnt++;
			}
		}
	}

	stitchCalibInfo[ViPipe].rGain = u64TotalPixelSumR / centerCnt;
	stitchCalibInfo[ViPipe].bGain = u64TotalPixelSumB / centerCnt;
	stitchCalibInfo[ViPipe].u8Group = pAttr[ViPipe].u8Group;

	for (i = 1; i < chnNum; i++) {
		if (stitchCalibInfo[i].centerLuma > stitchCalibInfo[maxPipe].centerLuma &&
			stitchCalibInfo[i].u8Group == pAttr[ViPipe].u8Group) {
			maxPipe = i;
		}
	}

	for (i = 0; i < chnNum; i++) {
		if (stitchCalibInfo[i].centerLuma != 0 &&
			stitchCalibInfo[i].u8Group == pAttr[ViPipe].u8Group) {
			pAttr[i].u32CalibLumaRatio = stitchCalibInfo[maxPipe].centerLuma * STITCH_GAIN_BASE/
										stitchCalibInfo[i].centerLuma;
			pAttr[i].u32CalibRGainRatio = stitchCalibInfo[i].rGain * STITCH_GAIN_BASE/
										stitchCalibInfo[maxPipe].rGain;
			pAttr[i].u32CalibBGainRatio = stitchCalibInfo[i].bGain * STITCH_GAIN_BASE/
										stitchCalibInfo[maxPipe].bGain;
		} else {
			pAttr[i].u32CalibLumaRatio = STITCH_GAIN_BASE;
			pAttr[i].u32CalibRGainRatio = STITCH_GAIN_BASE;
			pAttr[i].u32CalibBGainRatio = STITCH_GAIN_BASE;
		}
		pAttr[i].u8Group = stitchCalibInfo[i].u8Group;
	}

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_StitchCalibartion(VI_PIPE ViPipe, ISP_STITCH_ATTR_S *pstAttr, CVI_U8 chnNum)
{
	ISP_LOG_DEBUG("+\n");
	if (pstAttr == CVI_NULL) {
		ISP_LOG_ERR("ViPipe %d pstAttr = NULL\n", ViPipe);
		return CVI_FAILURE;
	}

	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM) ||
			chnNum > VI_MAX_PIPE_NUM || pstAttr[ViPipe].u8Group >= MAX_STITCH_GROUP) {
		ISP_LOG_ERR("ViPipe:%d / chnNum:%d /group:%d value error\n",
						ViPipe, chnNum, pstAttr[ViPipe].u8Group);
		return -ENODEV;
	}

	return isp_stitch_calibration(ViPipe, pstAttr, chnNum);
}

CVI_S32 CVI_ISP_SetModuleEnAttr(VI_PIPE ViPipe, const ISP_ModuleEn_ATTR_S *pstModuleEnAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstModuleEnAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	CVI_VOID *p = CVI_NULL;
	// mlsc
	isp_mlsc_ctrl_get_mesh_shading_attr(ViPipe, (const ISP_MESH_SHADING_ATTR_S **)&p);
	((ISP_MESH_SHADING_ATTR_S *) p)->Enable = pstModuleEnAttr->Mlsc;
	// dpc
	isp_dpc_ctrl_get_dp_dynamic_attr(ViPipe, (const ISP_DP_DYNAMIC_ATTR_S **)&p);
	((ISP_DP_DYNAMIC_ATTR_S *) p)->Enable = pstModuleEnAttr->Dpc;
	// crosstalk
	isp_crosstalk_ctrl_get_crosstalk_attr(ViPipe, (const ISP_CROSSTALK_ATTR_S **)&p);
	((ISP_CROSSTALK_ATTR_S *) p)->Enable = pstModuleEnAttr->CrossTalk;
	// bnr
	isp_bnr_ctrl_get_bnr_attr(ViPipe, (const ISP_BNR_ATTR_S **)&p);
	((ISP_BNR_ATTR_S *) p)->Enable = pstModuleEnAttr->Bnr;
	// blc
	isp_blc_ctrl_get_black_level_attr(ViPipe, (const ISP_BLACK_LEVEL_ATTR_S **)&p);
	((ISP_BLACK_LEVEL_ATTR_S *) p)->Enable = pstModuleEnAttr->Blc;
	// rlsc
	isp_rlsc_ctrl_get_radial_shading_attr(ViPipe, (const ISP_RADIAL_SHADING_ATTR_S **)&p);
	((ISP_RADIAL_SHADING_ATTR_S *) p)->Enable = pstModuleEnAttr->Rlsc;
	// drc
	isp_drc_ctrl_get_drc_attr(ViPipe, (const ISP_DRC_ATTR_S **)&p);
	((ISP_DRC_ATTR_S *) p)->Enable = pstModuleEnAttr->Drc;
	// demosaic
	isp_demosaic_ctrl_get_demosaic_attr(ViPipe, (const ISP_DEMOSAIC_ATTR_S **)&p);
	((ISP_DEMOSAIC_ATTR_S *) p)->Enable = pstModuleEnAttr->Demosaic;
	// ccm
	isp_ccm_ctrl_get_ccm_attr(ViPipe, (const ISP_CCM_ATTR_S **)&p);
	((ISP_CCM_ATTR_S *) p)->Enable = pstModuleEnAttr->Ccm;
	// gamma
	isp_rgbgamma_ctrl_get_gamma_attr(ViPipe, (const ISP_GAMMA_ATTR_S **)&p);
	((ISP_GAMMA_ATTR_S *) p)->Enable = pstModuleEnAttr->Gamma;
	// csc
	isp_csc_ctrl_get_csc_attr(ViPipe, (const ISP_CSC_ATTR_S **)&p);
	((ISP_CSC_ATTR_S *) p)->Enable = pstModuleEnAttr->Csc;
	// ldci
	isp_ldci_ctrl_get_ldci_attr(ViPipe, (const ISP_LDCI_ATTR_S **)&p);
	((ISP_LDCI_ATTR_S *) p)->Enable = pstModuleEnAttr->Ldci;
	// dci
	isp_dci_ctrl_get_dci_attr(ViPipe, (const ISP_DCI_ATTR_S **)&p);
	((ISP_DCI_ATTR_S *) p)->Enable = pstModuleEnAttr->Dci;
	// presharpen
	isp_presharpen_ctrl_get_presharpen_attr(ViPipe, (const ISP_PRESHARPEN_ATTR_S **)&p);
	((ISP_PRESHARPEN_ATTR_S *) p)->Enable = pstModuleEnAttr->PreSharpen;
	// tnr
	isp_tnr_ctrl_get_tnr_attr(ViPipe, (const ISP_TNR_ATTR_S **)&p);
	((ISP_TNR_ATTR_S *) p)->Enable = pstModuleEnAttr->Tnr;
	// cnr
	isp_cnr_ctrl_get_cnr_attr(ViPipe, (const ISP_CNR_ATTR_S **)&p);
	((ISP_CNR_ATTR_S *) p)->Enable = pstModuleEnAttr->Cnr;
	// sharpen
	isp_sharpen_ctrl_get_sharpen_attr(ViPipe, (const ISP_SHARPEN_ATTR_S **)&p);
	((ISP_SHARPEN_ATTR_S *) p)->Enable = pstModuleEnAttr->Sharpen;
	// ca
	isp_ca_ctrl_get_ca_attr(ViPipe, (const ISP_CA_ATTR_S **)&p);
	((ISP_CA_ATTR_S *) p)->Enable = pstModuleEnAttr->Ca;
	// ca2
	isp_ca2_ctrl_get_ca2_attr(ViPipe, (const ISP_CA2_ATTR_S **)&p);
	((ISP_CA2_ATTR_S *) p)->Enable = pstModuleEnAttr->Ca2;
	// ycontrast
	isp_ycontrast_ctrl_get_ycontrast_attr(ViPipe, (const ISP_YCONTRAST_ATTR_S **)&p);
	((ISP_YCONTRAST_ATTR_S *) p)->Enable = pstModuleEnAttr->YContrast;
	// mono
	isp_mono_ctrl_get_mono_attr(ViPipe, (const ISP_MONO_ATTR_S **)&p);
	((ISP_MONO_ATTR_S *) p)->Enable = pstModuleEnAttr->Mono;
	// cctrl
	isp_cctrl_ctrl_get_cctrl_attr(ViPipe, (const ISP_CCTRL_ATTR_S **)&p);
	((ISP_CCTRL_ATTR_S *) p)->Enable = pstModuleEnAttr->Cctrl;
	// cadj
	isp_cadj_ctrl_get_cadj_attr(ViPipe, (const ISP_CADJ_ATTR_S **)&p);
	((ISP_CADJ_ATTR_S *) p)->Enable = pstModuleEnAttr->Cadj;

	return ret;
}

CVI_S32 CVI_ISP_GetModuleEnAttr(VI_PIPE ViPipe, ISP_ModuleEn_ATTR_S *pstModuleEnAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstModuleEnAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	const CVI_VOID *p = CVI_NULL;
	// mlsc
	isp_mlsc_ctrl_get_mesh_shading_attr(ViPipe, (const ISP_MESH_SHADING_ATTR_S **)&p);
	pstModuleEnAttr->Mlsc = ((ISP_MESH_SHADING_ATTR_S *) p)->Enable;
	// dpc
	isp_dpc_ctrl_get_dp_dynamic_attr(ViPipe, (const ISP_DP_DYNAMIC_ATTR_S **)&p);
	pstModuleEnAttr->Dpc = ((ISP_DP_DYNAMIC_ATTR_S *) p)->Enable;
	// crosstalk
	isp_crosstalk_ctrl_get_crosstalk_attr(ViPipe, (const ISP_CROSSTALK_ATTR_S **)&p);
	pstModuleEnAttr->CrossTalk = ((ISP_CROSSTALK_ATTR_S *) p)->Enable;
	// bnr
	isp_bnr_ctrl_get_bnr_attr(ViPipe, (const ISP_BNR_ATTR_S **)&p);
	pstModuleEnAttr->Bnr = ((ISP_BNR_ATTR_S *) p)->Enable;
	// blc
	isp_blc_ctrl_get_black_level_attr(ViPipe, (const ISP_BLACK_LEVEL_ATTR_S **)&p);
	pstModuleEnAttr->Blc = ((ISP_BLACK_LEVEL_ATTR_S *) p)->Enable;
	// rlsc
	isp_rlsc_ctrl_get_radial_shading_attr(ViPipe, (const ISP_RADIAL_SHADING_ATTR_S **)&p);
	pstModuleEnAttr->Rlsc = ((ISP_RADIAL_SHADING_ATTR_S *) p)->Enable;
	// drc
	isp_drc_ctrl_get_drc_attr(ViPipe, (const ISP_DRC_ATTR_S **)&p);
	pstModuleEnAttr->Drc = ((ISP_DRC_ATTR_S *) p)->Enable;
	// demosaic
	isp_demosaic_ctrl_get_demosaic_attr(ViPipe, (const ISP_DEMOSAIC_ATTR_S **)&p);
	pstModuleEnAttr->Demosaic = ((ISP_DEMOSAIC_ATTR_S *) p)->Enable;
	// ccm
	isp_ccm_ctrl_get_ccm_attr(ViPipe, (const ISP_CCM_ATTR_S **)&p);
	pstModuleEnAttr->Ccm = ((ISP_CCM_ATTR_S *) p)->Enable;
	// gamma
	isp_rgbgamma_ctrl_get_gamma_attr(ViPipe, (const ISP_GAMMA_ATTR_S **)&p);
	pstModuleEnAttr->Gamma = ((ISP_GAMMA_ATTR_S *) p)->Enable;
	// csc
	isp_csc_ctrl_get_csc_attr(ViPipe, (const ISP_CSC_ATTR_S **)&p);
	pstModuleEnAttr->Csc = ((ISP_CSC_ATTR_S *) p)->Enable;
	// ldci
	isp_ldci_ctrl_get_ldci_attr(ViPipe, (const ISP_LDCI_ATTR_S **)&p);
	pstModuleEnAttr->Ldci = ((ISP_LDCI_ATTR_S *) p)->Enable;
	// dci
	isp_dci_ctrl_get_dci_attr(ViPipe, (const ISP_DCI_ATTR_S **)&p);
	pstModuleEnAttr->Dci = ((ISP_DCI_ATTR_S *) p)->Enable;
	// presharpen
	isp_presharpen_ctrl_get_presharpen_attr(ViPipe, (const ISP_PRESHARPEN_ATTR_S **)&p);
	pstModuleEnAttr->PreSharpen = ((ISP_PRESHARPEN_ATTR_S *) p)->Enable;
	// tnr
	isp_tnr_ctrl_get_tnr_attr(ViPipe, (const ISP_TNR_ATTR_S **)&p);
	pstModuleEnAttr->Tnr = ((ISP_TNR_ATTR_S *) p)->Enable;
	// cnr
	isp_cnr_ctrl_get_cnr_attr(ViPipe, (const ISP_CNR_ATTR_S **)&p);
	pstModuleEnAttr->Cnr = ((ISP_CNR_ATTR_S *) p)->Enable;
	// sharpen
	isp_sharpen_ctrl_get_sharpen_attr(ViPipe, (const ISP_SHARPEN_ATTR_S **)&p);
	pstModuleEnAttr->Sharpen = ((ISP_SHARPEN_ATTR_S *) p)->Enable;
	// ca
	isp_ca_ctrl_get_ca_attr(ViPipe, (const ISP_CA_ATTR_S **)&p);
	pstModuleEnAttr->Ca = ((ISP_CA_ATTR_S *) p)->Enable;
	// ca2
	isp_ca2_ctrl_get_ca2_attr(ViPipe, (const ISP_CA2_ATTR_S **)&p);
	pstModuleEnAttr->Ca2 = ((ISP_CA2_ATTR_S *) p)->Enable;
	// ycontrast
	isp_ycontrast_ctrl_get_ycontrast_attr(ViPipe, (const ISP_YCONTRAST_ATTR_S **)&p);
	pstModuleEnAttr->YContrast = ((ISP_YCONTRAST_ATTR_S *) p)->Enable;
	// mono
	isp_mono_ctrl_get_mono_attr(ViPipe, (const ISP_MONO_ATTR_S **)&p);
	pstModuleEnAttr->Mono = ((ISP_MONO_ATTR_S *) p)->Enable;
	// cctrl
	isp_cctrl_ctrl_get_cctrl_attr(ViPipe, (const ISP_CCTRL_ATTR_S **)&p);
	pstModuleEnAttr->Cctrl = ((ISP_CCTRL_ATTR_S *) p)->Enable;
	// cadj
	isp_cadj_ctrl_get_cadj_attr(ViPipe, (const ISP_CADJ_ATTR_S **)&p);
	pstModuleEnAttr->Cadj = ((ISP_CADJ_ATTR_S *) p)->Enable;

	return ret;
}
