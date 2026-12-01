/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_3a.c
 * Description:
 *
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <errno.h>

#include "isp_main_local.h"
#include "isp_debug.h"
#include "isp_defines.h"
#include "cvi_ae.h"
#include "cvi_awb.h"
#include "isp_3a.h"
#include "isp_sts_ctrl.h"
#include "cvi_isp.h"

struct STITCH_STATISTICS_S {
	ISP_FE_AE_STAT_3_S AeStats;
	CVI_U16 statsR[ISP_CHANNEL_MAX_NUM][AWB_ZONE_NUM];
	CVI_U16 statsG[ISP_CHANNEL_MAX_NUM][AWB_ZONE_NUM];
	CVI_U16 statsB[ISP_CHANNEL_MAX_NUM][AWB_ZONE_NUM];
};

ISP_LIB_INFO_S aeAlgoLibReg[VI_MAX_PIPE_NUM * MAX_REGISTER_ALG_LIB_NUM] = { 0 };
ISP_LIB_INFO_S awbAlgoLibReg[VI_MAX_PIPE_NUM * MAX_REGISTER_ALG_LIB_NUM] = { 0 };
ISP_LIB_INFO_S afAlgoLibReg[VI_MAX_PIPE_NUM * MAX_REGISTER_ALG_LIB_NUM] = { 0 };

ISP_LIB_INFO_S *pAlgoLibReg[AAA_TYPE_MAX] = {
	[AAA_TYPE_AE] = aeAlgoLibReg,
	[AAA_TYPE_AWB] = awbAlgoLibReg,
	[AAA_TYPE_AF] = afAlgoLibReg};

// ISP_AA_STAT_INFO_S aaStatInfoBuf[VI_MAX_PIPE_NUM];
ISP_AWB_INFO_S awbAlgoInfo[VI_MAX_PIPE_NUM];
ISP_AE_INFO_S aeAlgoInfo[VI_MAX_PIPE_NUM];
ISP_AF_INFO_S afAlgoInfo[VI_MAX_PIPE_NUM];

ISP_SMART_INFO_S smartInfo[VI_MAX_PIPE_NUM] = {0};
#define DIV_0_TO_1(a)           ((0 == (a)) ? 1 : (a))

static CVI_U8 gSmartAeTimeOut[VI_MAX_PIPE_NUM];
static CVI_U32 gSmartAeFrameCnt[VI_MAX_PIPE_NUM] = {0};
struct timeval t2, t1;

void isp_reg_lib_dump(void)
{
	CVI_U32 i, j, k;
	ISP_LIB_INFO_S *pAlgo;

	for (i = 0; i < VI_MAX_PIPE_NUM; i++) {
		for (j = 0; j < MAX_REGISTER_ALG_LIB_NUM; j++) {
			for (k = 0; k < AAA_TYPE_MAX; k++) {
				pAlgo = pAlgoLibReg[k];
				if (pAlgo != NULL) {
					ISP_LOG_DEBUG("pAlgo 0x%p used %d LibName : %s\n", (void *)pAlgo,
						pAlgo[i * MAX_REGISTER_ALG_LIB_NUM + j].used,
						pAlgo[i * MAX_REGISTER_ALG_LIB_NUM + j].libInfo.acLibName);
				}
			}
		}
	}
}

CVI_S32 isp_3aLib_find(VI_PIPE ViPipe, const ALG_LIB_S *pstAlgoLib, AAA_LIB_TYPE_E type)
{
	CVI_S32 ret = ISP_3ALIB_FIND_FAIL, i;
	ISP_LIB_INFO_S *pAlgo = pAlgoLibReg[type];

	for (i = 0; i < MAX_REGISTER_ALG_LIB_NUM; i++) {
		if (strcmp((const char *)(pstAlgoLib->acLibName),
				(const char *)(pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + i].libInfo.acLibName)) == 0) {
			ret = i;
			break;
		}
	}
	return ret;
}

CVI_S32 isp_3aLib_reg(VI_PIPE ViPipe, ALG_LIB_S *pstLib, CVI_VOID *pstRegister, AAA_LIB_TYPE_E type)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstRegister == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (pstLib == CVI_NULL) {
		return CVI_FAILURE;
	}

	ISP_LIB_INFO_S *pAlgo = pAlgoLibReg[type];
	CVI_U32 i;

	for (i = 0; i < MAX_REGISTER_ALG_LIB_NUM; i++) {
		if (pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + i].used == 0) {
			memcpy(&(pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + i].libInfo), pstLib, sizeof(ALG_LIB_S));

			if (type == AAA_TYPE_AE) {
				memcpy(&(pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + i].algoFunc.aeFunc), pstRegister,
					sizeof(ISP_AE_EXP_FUNC_S));
			} else if (type == AAA_TYPE_AWB) {
				memcpy(&(pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + i].algoFunc.awbFunc), pstRegister,
					sizeof(ISP_AWB_EXP_FUNC_S));
			} else if (type == AAA_TYPE_AF) {
				memcpy(&(pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + i].algoFunc.afFunc), pstRegister,
					sizeof(ISP_AF_EXP_FUNC_S));
			}

			pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + i].used = 1;
			break;
		}
	}

	if (i == MAX_REGISTER_ALG_LIB_NUM) {
		ISP_LOG_ERR("ALG Lib reg is already full\n");
		return CVI_FAILURE;
	}
	return CVI_SUCCESS;
}

CVI_S32 isp_3aLib_unreg(VI_PIPE ViPipe, ALG_LIB_S *pstLib, AAA_LIB_TYPE_E type)
{
	ISP_LIB_INFO_S *pAlgo = pAlgoLibReg[type];
	CVI_U32 i;

	for (i = 0; i < MAX_REGISTER_ALG_LIB_NUM; i++) {
		if (pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + i].used == 1) {
			if (strcmp((const CVI_CHAR *)(pstLib->acLibName),
				(const CVI_CHAR *)(pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + i].libInfo.acLibName))
				== 0) {
				memset(&(pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + i].libInfo), 0, sizeof(ALG_LIB_S));

				if (type == AAA_TYPE_AE) {
					memset(&(pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + i].algoFunc.aeFunc), 0,
						sizeof(ISP_AE_EXP_FUNC_S));
				} else if (type == AAA_TYPE_AWB) {
					memset(&(pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + i].algoFunc.awbFunc), 0,
						sizeof(ISP_AWB_EXP_FUNC_S));
				} else if (type == AAA_TYPE_AF) {
					memset(&(pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + i].algoFunc.afFunc), 0,
						sizeof(ISP_AF_EXP_FUNC_S));
				}

				pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + i].used = 0;
				break;
			}
		}
	}

	if (i == MAX_REGISTER_ALG_LIB_NUM) {
		ISP_LOG_WARNING("type %d can't find compatible lib\n", type);
		return CVI_FAILURE;
	}
	return CVI_SUCCESS;
}

CVI_S32 isp_3aLib_get(VI_PIPE ViPipe, ALG_LIB_S *pstAlgoLib, AAA_LIB_TYPE_E type)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstAlgoLib == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	CVI_S32 activeIdx = 0;
	ISP_CTX_S *pstIspCtx = NULL;
	ISP_LIB_INFO_S *pAlgo = pAlgoLibReg[type];

	ISP_GET_CTX(ViPipe, pstIspCtx);

	activeIdx = pstIspCtx->activeLibIdx[type];

	// When not find active index. Show warning message but return OK.
	if (activeIdx == -1) {
		ISP_LOG_WARNING("type %d can't get compatible index\n", type);
	} else {
		memcpy(pstAlgoLib, &(pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].libInfo), sizeof(ALG_LIB_S));
	}
	return ret;
}

CVI_S32 isp_3aLib_init(VI_PIPE ViPipe, AAA_LIB_TYPE_E type)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	ISP_LIB_INFO_S *pAlgo;
	ISP_CTX_S *pstIspCtx = NULL;
	CVI_S32 activeIdx = 0;
	ISP_AWB_PARAM_S awbInitParam;
	ISP_AE_PARAM_S aeInitParam;
	ISP_AF_PARAM_S afInitParam;

	ISP_GET_CTX(ViPipe, pstIspCtx);
	aeInitParam.enBayer = pstIspCtx->enBayer;
	aeInitParam.f32Fps = pstIspCtx->stSnsImageMode.f32Fps;
	afInitParam.u8WDRMode = awbInitParam.u8WDRMode = aeInitParam.u8WDRMode = pstIspCtx->u8SnsWDRMode;
	aeInitParam.aeSEWinConfig.winXNum = aeInitParam.aeLEWinConfig[0].winXNum = AE_ZONE_COLUMN;
	aeInitParam.aeSEWinConfig.winYNum = aeInitParam.aeLEWinConfig[0].winYNum = AE_ZONE_ROW;
	memcpy(&aeInitParam.stStitchAttr, &pstIspCtx->stStitchAttr, sizeof(ISP_STITCH_ATTR_S));
	if (pstIspCtx->stStitchAttr.enStitchAeAwbMode != ISP_STITCH_SYNC_AE_AWB &&
		pstIspCtx->stStitchAttr.enStitchAeAwbMode != ISP_STITCH_SYNC_AE) {
		aeInitParam.stStitchAttr.enable = CVI_FALSE;
	}
	awbInitParam.u16AWBWidth = pstIspCtx->stSysRect.u32Width;
	awbInitParam.u16AWBHeight = pstIspCtx->stSysRect.u32Height;

	awbInitParam.u8AWBZoneRow = pstIspCtx->stsCfgInfo.stWBCfg.u16ZoneRow;
	awbInitParam.u8AWBZoneCol = pstIspCtx->stsCfgInfo.stWBCfg.u16ZoneCol;
	awbInitParam.u8AWBZoneBin = 1;
	awbInitParam.SensorId = ViPipe;
	memcpy(&awbInitParam.stStitchAttr, &pstIspCtx->stStitchAttr, sizeof(ISP_STITCH_ATTR_S));
	if (pstIspCtx->stStitchAttr.enStitchAeAwbMode != ISP_STITCH_SYNC_AE_AWB &&
		pstIspCtx->stStitchAttr.enStitchAeAwbMode != ISP_STITCH_SYNC_AWB) {
		awbInitParam.stStitchAttr.enable = CVI_FALSE;
	}
	afInitParam.SensorId = ViPipe;
	afInitParam.u8AWBZoneRow = pstIspCtx->stsCfgInfo.stWBCfg.u16ZoneRow;
	afInitParam.u8AWBZoneCol = pstIspCtx->stsCfgInfo.stWBCfg.u16ZoneCol;

	activeIdx = pstIspCtx->activeLibIdx[type];
	pAlgo = pAlgoLibReg[type];
	if (activeIdx == -1) {
		// AF not registered now. Don't print error message now.
		if (type != AAA_TYPE_AF) {
			ISP_LOG_WARNING("type %d not registered\n", type);
		}
		return CVI_FAILURE;
	}
	if (pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].used != 1) {
		if (type != AAA_TYPE_AF) {
			ISP_LOG_ERR("type %d activeIdx is not used\n", type);
		}
		return CVI_FAILURE;
	}

	if (type == AAA_TYPE_AE) {
		if (pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.aeFunc.pfn_ae_init != NULL) {
			pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.aeFunc.pfn_ae_init(
				ViPipe, &aeInitParam);
		} else {
			ISP_LOG_ERR("Active AE lib didn't initial\n");
			return CVI_FAILURE;
		}
	} else if (type == AAA_TYPE_AWB) {
		if (pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.awbFunc.pfn_awb_init != NULL) {
			pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.awbFunc.pfn_awb_init(
				ViPipe, &awbInitParam);
		} else {
			ISP_LOG_ERR("Active AWB lib didn't initial\n");
			return CVI_FAILURE;
		}
	} else if (type == AAA_TYPE_AF) {
		if (pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.afFunc.pfn_af_init != NULL) {
			pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.afFunc.pfn_af_init(
				ViPipe, &afInitParam);
		} else {
			ISP_LOG_ERR("Active AF lib didn't initial\n");
			return CVI_FAILURE;
		}
	}

	return CVI_SUCCESS;
}

CVI_S32 isp_3aLib_Ctrl(VI_PIPE ViPipe, AAA_LIB_TYPE_E type)
{
	ISP_LIB_INFO_S *pAlgo;
	ISP_CTX_S *pstIspCtx = NULL;
	CVI_S32 activeIdx = 0;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	activeIdx = pstIspCtx->activeLibIdx[type];
	pAlgo = pAlgoLibReg[type];
	if (activeIdx == -1) {
		if (type != AAA_TYPE_AF) {
			ISP_LOG_WARNING("type %d not registered\n", type);
		}
		return CVI_FAILURE;
	}
	if (pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].used != 1) {
		if (type != AAA_TYPE_AF) {
			ISP_LOG_ERR("type %d activeIdx is not used\n", type);
		}
		return CVI_FAILURE;
	}

	if (type == AAA_TYPE_AE) {
		if (pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.aeFunc.pfn_ae_ctrl != NULL) {
			pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.aeFunc.pfn_ae_ctrl(
				ViPipe, ISP_WDR_MODE_SET, (CVI_VOID *)(&pstIspCtx->wdrLinearMode));
		} else {
			ISP_LOG_ERR("Active AE lib didn't initial or support ctrl func\n");
			return CVI_FAILURE;
		}
	} else if (type == AAA_TYPE_AWB) {
		if (pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.awbFunc.pfn_awb_ctrl != NULL) {
			pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.awbFunc.pfn_awb_ctrl(
				ViPipe, ISP_WDR_MODE_SET, (CVI_VOID *)(&pstIspCtx->wdrLinearMode));
		} else {
			ISP_LOG_ERR("Active AWB lib didn't initial or support ctrl func\n");
			return CVI_FAILURE;
		}
	} else if (type == AAA_TYPE_AF) {
		if (pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.afFunc.pfn_af_ctrl != NULL) {
			pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.afFunc.pfn_af_ctrl(
				ViPipe, ISP_WDR_MODE_SET, (CVI_VOID *)(&pstIspCtx->wdrLinearMode));
		} else {
			ISP_LOG_ERR("Active AF lib didn't initial or support ctrl func\n");
			return CVI_FAILURE;
		}
	}

	return CVI_SUCCESS;
}

static CVI_S32 isp_3aLib_updateAEAlgoInfo(VI_PIPE ViPipe)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	CVI_S32 ret = CVI_SUCCESS;

	ISP_CTX_S *pstIspCtx = NULL;
	ISP_AE_INFO_S *pstAEAlgoInfo = NULL;
	ISP_AE_STATISTICS_COMPAT_S *ae_sts;

	ISP_GET_CTX(ViPipe, pstIspCtx);
	pstAEAlgoInfo = &(aeAlgoInfo[ViPipe]);
	isp_sts_ctrl_get_ae_sts(ViPipe, &ae_sts);

	for (CVI_U32 j = 0; j < AE_MAX_NUM; j++) {
		pstAEAlgoInfo->pstFEAeStat1[j] = &(ae_sts->aeStat1[j]);
		pstAEAlgoInfo->pstFEAeStat2[j] = &(ae_sts->aeStat2[j]);
		pstAEAlgoInfo->pstFEAeStat3[j] = &(ae_sts->aeStat3[j]);
	}

	pstAEAlgoInfo->u32WBGainR = pstIspCtx->stAwbResult.au32WhiteBalanceGain[ISP_BAYER_CHN_R];
	pstAEAlgoInfo->u32WBGainB = pstIspCtx->stAwbResult.au32WhiteBalanceGain[ISP_BAYER_CHN_B];

	return ret;
}

static CVI_S32 isp_3aLib_updateAWBAlgoInfo(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	ISP_CTX_S *pstIspCtx = NULL;
	ISP_AWB_INFO_S *pstAWBAlgoInfo = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);
	pstAWBAlgoInfo = &(awbAlgoInfo[ViPipe]);

	pstAWBAlgoInfo->u32IsoNum = pstIspCtx->stAeResult.u32Iso;
	pstAWBAlgoInfo->s16LVx100 = pstIspCtx->stAeResult.s16CurrentLV;
	pstAWBAlgoInfo->fBVstep = pstIspCtx->stAeResult.fBvStep;

	ISP_WB_STATISTICS_S *awb_sts;

	ret = isp_sts_ctrl_get_awb_sts(ViPipe, &awb_sts);
	if (ret != CVI_SUCCESS) {
		ISP_LOG_ERR("awb le sts not ready\n");
		ret = CVI_FAILURE;
	}
	pstAWBAlgoInfo->stAwbStat2[ISP_CHANNEL_LE].pau16ZoneAvgR = awb_sts->au16ZoneAvgR[ISP_CHANNEL_LE];
	pstAWBAlgoInfo->stAwbStat2[ISP_CHANNEL_LE].pau16ZoneAvgG = awb_sts->au16ZoneAvgG[ISP_CHANNEL_LE];
	pstAWBAlgoInfo->stAwbStat2[ISP_CHANNEL_LE].pau16ZoneAvgB = awb_sts->au16ZoneAvgB[ISP_CHANNEL_LE];
	pstAWBAlgoInfo->stAwbStat2[ISP_CHANNEL_LE].pau16ZoneCount = awb_sts->au16ZoneCountAll[ISP_CHANNEL_LE];

	pstAWBAlgoInfo->stAwbStat2[ISP_CHANNEL_SE].pau16ZoneAvgR = awb_sts->au16ZoneAvgR[ISP_CHANNEL_SE];
	pstAWBAlgoInfo->stAwbStat2[ISP_CHANNEL_SE].pau16ZoneAvgG = awb_sts->au16ZoneAvgG[ISP_CHANNEL_SE];
	pstAWBAlgoInfo->stAwbStat2[ISP_CHANNEL_SE].pau16ZoneAvgB = awb_sts->au16ZoneAvgB[ISP_CHANNEL_SE];
	pstAWBAlgoInfo->stAwbStat2[ISP_CHANNEL_SE].pau16ZoneCount = awb_sts->au16ZoneCountAll[ISP_CHANNEL_SE];

	return ret;
}

static CVI_S32 isp_3aLib_updateAFAlgoInfo(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	ISP_AF_INFO_S *pstAFAlgoInfo = NULL;
	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);
	pstAFAlgoInfo = &(afAlgoInfo[ViPipe]);

	pstAFAlgoInfo->u32ExpTime = pstIspCtx->stAeResult.u32IntTime[0];//AE_LE
	pstAFAlgoInfo->u32ISO = pstIspCtx->stAeResult.u32Iso;
	pstAFAlgoInfo->u32IspDgain = pstIspCtx->stAeResult.u32IspDgain;
	pstAFAlgoInfo->u32Again = pstIspCtx->stAeResult.u32Again;
	pstAFAlgoInfo->u32Dgain = pstIspCtx->stAeResult.u32Dgain;
	pstAFAlgoInfo->u8AvgLum = pstIspCtx->stAeResult.u32AvgLuma;
	pstAFAlgoInfo->s16CurrentLV = pstIspCtx->stAeResult.s16CurrentLV;
	pstAFAlgoInfo->bAEStable = pstIspCtx->stAeResult.bStable;
	pstAFAlgoInfo->u32WDRExpRatio = pstIspCtx->stAeResult.u32ExpRatio;
	ret = isp_sts_ctrl_get_af_sts(ViPipe, &(pstAFAlgoInfo->pstAfStat));
	if (ret != CVI_SUCCESS) {
		ISP_LOG_ERR("af le sts not ready\n");
		ret = CVI_FAILURE;
	}

	ISP_WB_STATISTICS_S *awb_sts;

	ret = isp_sts_ctrl_get_awb_sts(ViPipe, &awb_sts);
	if (ret != CVI_SUCCESS) {
		ISP_LOG_ERR("awb le sts not ready\n");
		ret = CVI_FAILURE;
	}
	pstAFAlgoInfo->stAfLumaSts[ISP_CHANNEL_LE].pau16ZoneAvgR = awb_sts->au16ZoneAvgR[ISP_CHANNEL_LE];
	pstAFAlgoInfo->stAfLumaSts[ISP_CHANNEL_LE].pau16ZoneAvgG = awb_sts->au16ZoneAvgG[ISP_CHANNEL_LE];
	pstAFAlgoInfo->stAfLumaSts[ISP_CHANNEL_LE].pau16ZoneAvgB = awb_sts->au16ZoneAvgB[ISP_CHANNEL_LE];
	pstAFAlgoInfo->stAfLumaSts[ISP_CHANNEL_LE].pau16ZoneCount = awb_sts->au16ZoneCountAll[ISP_CHANNEL_LE];

	pstAFAlgoInfo->stAfLumaSts[ISP_CHANNEL_SE].pau16ZoneAvgR = awb_sts->au16ZoneAvgR[ISP_CHANNEL_SE];
	pstAFAlgoInfo->stAfLumaSts[ISP_CHANNEL_SE].pau16ZoneAvgG = awb_sts->au16ZoneAvgG[ISP_CHANNEL_SE];
	pstAFAlgoInfo->stAfLumaSts[ISP_CHANNEL_SE].pau16ZoneAvgB = awb_sts->au16ZoneAvgB[ISP_CHANNEL_SE];
	pstAFAlgoInfo->stAfLumaSts[ISP_CHANNEL_SE].pau16ZoneCount = awb_sts->au16ZoneCountAll[ISP_CHANNEL_SE];

	return ret;
}

CVI_S32 isp_3aLib_smart_info_set(VI_PIPE ViPipe, const ISP_SMART_INFO_S *pstSmartInfo, CVI_U8 TimeOut)
{
	ISP_CTX_S *pstIspCtx = NULL;
	int index = 0;

	if (pstSmartInfo == CVI_NULL) {
		return CVI_FAILURE;
	}

	ISP_GET_CTX(ViPipe, pstIspCtx);
	gSmartAeTimeOut[ViPipe] =  0;
	gSmartAeTimeOut[ViPipe] += TimeOut;
	gSmartAeFrameCnt[ViPipe] = pstIspCtx->frameCnt;
	if (pstSmartInfo->stROI[0].u8Num == 0 && pstSmartInfo->stROI[1].u8Num != 0) {
		index = 1;
	}
	memcpy(&smartInfo[ViPipe], pstSmartInfo, sizeof(ISP_SMART_INFO_S));
	memcpy(&aeAlgoInfo[ViPipe].stSmartInfo, &pstSmartInfo->stROI[index], sizeof(ISP_SMART_ROI_S));
	memcpy(&awbAlgoInfo[ViPipe].stSmartInfo, &pstSmartInfo->stROI[index], sizeof(ISP_SMART_ROI_S));
	return CVI_SUCCESS;
}

CVI_VOID isp_smartROI_info_update(VI_PIPE ViPipe)
{
	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);
	if (aeAlgoInfo[ViPipe].stSmartInfo.bEnable) {
		if (gSmartAeTimeOut[ViPipe] != 0 &&
				pstIspCtx->frameCnt - gSmartAeFrameCnt[ViPipe] > gSmartAeTimeOut[ViPipe]) {
			aeAlgoInfo[ViPipe].stSmartInfo.u8Num = 0;
			awbAlgoInfo[ViPipe].stSmartInfo.u8Num = 0;
			gSmartAeTimeOut[ViPipe] = 0;
		}
	}
}

CVI_S32 isp_3aLib_smart_info_get(VI_PIPE ViPipe, ISP_SMART_INFO_S *pstSmartInfo)
{
	if (pstSmartInfo == CVI_NULL) {
		return CVI_FAILURE;
	}

	memcpy(pstSmartInfo, &smartInfo[ViPipe], sizeof(ISP_SMART_INFO_S));
	return CVI_SUCCESS;
}

CVI_S32 isp_3aLib_stitch_ctrl(VI_PIPE ViPipe, AAA_LIB_TYPE_E type)
{
	ISP_CTX_S *pstIspCtx = NULL;
	static struct STITCH_STATISTICS_S stStats[MAX_STITCH_GROUP];
	static CVI_U8 preAeSave[VI_MAX_PIPE_NUM][2];
	static CVI_U8 preAwbSave[VI_MAX_PIPE_NUM][2];
	ISP_FE_AE_STAT_3_S *preAeStats;
	CVI_U16 *preStatsR, *preStatsG, *preStatsB, *tmpVal;
	ISP_FE_AE_STAT_3_S *tmpFEAeStat;
	ISP_AWB_STAT_RESULT_S *tmpFEAwbStat;
	CVI_U8 row, column, columnR, i, columnStart;
	CVI_U8 remainder, baseNum, num;
	CVI_U16 columnIdx = 0, saveCnt = 0;
	CVI_U32 ValueR = 0, ValueGr = 0, ValueGb = 0, ValueB = 0;

	ISP_GET_CTX(ViPipe, pstIspCtx);
	CVI_U8 ispChnMax = (pstIspCtx->u8SnsWDRMode) ? 2 : 1;
	CVI_U8 stitchGrp = pstIspCtx->stStitchAttr.u8Group;
	CVI_U8 combNum = pstIspCtx->stStitchAttr.u8CombChnSum;

	if (!pstIspCtx->stStitchAttr.enable || !pstIspCtx->stStitchAttr.bCombineSts)
		return CVI_SUCCESS;

	preAeStats = &stStats[stitchGrp].AeStats;
	baseNum = pstIspCtx->stStitchAttr.u8CombChn;
	if (type == AAA_TYPE_AE && (pstIspCtx->stStitchAttr.enStitchAeAwbMode == ISP_STITCH_SYNC_AE_AWB ||
		pstIspCtx->stStitchAttr.enStitchAeAwbMode == ISP_STITCH_SYNC_AE)) {
		preAeSave[ViPipe][0] = stitchGrp;
		preAeSave[ViPipe][1] = 1;
		columnStart = (AE_ZONE_COLUMN / combNum) * pstIspCtx->stStitchAttr.u8CombChn;
		remainder = AE_ZONE_COLUMN % combNum;

		tmpFEAeStat = aeAlgoInfo[ViPipe].pstFEAeStat3[0];
		for (i = 0; i < ispChnMax; ++i) {
			for (row = 0; row < AE_ZONE_ROW; row++) {
				for (column = 0; column < AE_ZONE_COLUMN / combNum; column++) {
					ValueR = ValueGr = ValueGb = ValueB = 0;
					for (num = 0; num < combNum; num++) {
						tmpVal = tmpFEAeStat[0].au16ZoneAvg[i][row][combNum * column + num];
						ValueR += tmpVal[0];
						ValueGr += tmpVal[1];
						ValueGb += tmpVal[2];
						ValueB += tmpVal[3];
					}
					tmpVal = preAeStats->au16ZoneAvg[i][row][column + columnStart];
					tmpVal[0] = ValueR / combNum;
					tmpVal[1] = ValueGr / combNum;
					tmpVal[2] = ValueGb / combNum;
					tmpVal[3] = ValueB / combNum;
				}
				if (pstIspCtx->stStitchAttr.bMainPipe && remainder != 0) {
					for (columnR = AE_ZONE_COLUMN - remainder;
								columnR < AE_ZONE_COLUMN; columnR++) {
						memcpy(preAeStats->au16ZoneAvg[i][row][columnR],
						tmpFEAeStat[0].au16ZoneAvg[i][row][columnR], sizeof(CVI_U16) * 4);
					}
				}
			}
		}

		for (i = 0; i < VI_MAX_PIPE_NUM; i++) {
			if (preAeSave[i][0] == stitchGrp && preAeSave[i][1] == 1)
				saveCnt++;
		}
		if (saveCnt == combNum)
			memcpy(aeAlgoInfo[ViPipe].pstFEAeStat3[0], preAeStats, sizeof(ISP_FE_AE_STAT_3_S));
	} else if (type == AAA_TYPE_AWB && (pstIspCtx->stStitchAttr.enStitchAeAwbMode == ISP_STITCH_SYNC_AE_AWB ||
		pstIspCtx->stStitchAttr.enStitchAeAwbMode == ISP_STITCH_SYNC_AWB)) {
		preAwbSave[ViPipe][0] = stitchGrp;
		preAwbSave[ViPipe][1] = 1;
		remainder = AWB_ZONE_ORIG_COLUMN % combNum;

		for (i = 0; i < ispChnMax; ++i) {
			tmpFEAwbStat = &awbAlgoInfo[ViPipe].stAwbStat2[i];
			preStatsR = stStats[stitchGrp].statsR[i];
			preStatsG = stStats[stitchGrp].statsG[i];
			preStatsB = stStats[stitchGrp].statsB[i];
			for (row = 0; row < AWB_ZONE_ORIG_ROW; row++) {
				for (column = 0; column < AWB_ZONE_ORIG_COLUMN / combNum; column++) {
					columnIdx = row * AWB_ZONE_ORIG_COLUMN +  combNum * column + baseNum;
					preStatsR[columnIdx] = tmpFEAwbStat->pau16ZoneAvgR[columnIdx];
					preStatsG[columnIdx] = tmpFEAwbStat->pau16ZoneAvgG[columnIdx];
					preStatsB[columnIdx] = tmpFEAwbStat->pau16ZoneAvgB[columnIdx];
				}
				if (pstIspCtx->stStitchAttr.bMainPipe && remainder != 0) {
					for (columnR = AWB_ZONE_ORIG_COLUMN - remainder;
								columnR < AWB_ZONE_ORIG_COLUMN; columnR++) {
						columnIdx = row * AWB_ZONE_ORIG_COLUMN +  columnR;
						preStatsR[columnIdx] = tmpFEAwbStat->pau16ZoneAvgR[columnIdx];
						preStatsG[columnIdx] = tmpFEAwbStat->pau16ZoneAvgG[columnIdx];
						preStatsB[columnIdx] = tmpFEAwbStat->pau16ZoneAvgB[columnIdx];
					}
				}
			}
			for (i = 0; i < VI_MAX_PIPE_NUM; i++) {
				if (preAwbSave[i][0] == stitchGrp && preAwbSave[i][1] == 1)
					saveCnt++;
			}
			if (saveCnt == combNum) {
				memcpy(tmpFEAwbStat->pau16ZoneAvgR, preStatsR, AWB_ZONE_NUM * sizeof(CVI_U16));
				memcpy(tmpFEAwbStat->pau16ZoneAvgG, preStatsG, AWB_ZONE_NUM * sizeof(CVI_U16));
				memcpy(tmpFEAwbStat->pau16ZoneAvgB, preStatsB, AWB_ZONE_NUM * sizeof(CVI_U16));
			}
		}
	}
	return CVI_SUCCESS;
}

CVI_S32 isp_3aLib_run(VI_PIPE ViPipe, AAA_LIB_TYPE_E type)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	ISP_LIB_INFO_S *pAlgo;
	ISP_CTX_S *pstIspCtx = NULL;
	CVI_S32 activeIdx = 0;
	CVI_S32 rsv = 0;
	ISP_AE_RESULT_S stAeResult;
	ISP_AWB_RESULT_S stAwbResult;
	ISP_AF_RESULT_S stAfResult;
	CVI_U8 bMainPipeOk = 0;
	VI_PIPE mainPipe = VI_MAX_PIPE_NUM, i;
	CVI_U32 tmpRatio, lumaRatio;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	activeIdx = pstIspCtx->activeLibIdx[type];
	pAlgo = pAlgoLibReg[type];

	if (activeIdx == -1) {
		// AF not registered now. Don't print error message now.
		if (type != AAA_TYPE_AF) {
			ISP_LOG_WARNING("type %d not registered\n", type);
		}
		return CVI_FAILURE;
	}
	if (pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].used != 1) {
		// AF not registered now. Don't print error message now.
		if (type != AAA_TYPE_AF) {
			ISP_LOG_ERR("type %d activeIdx is not used\n", type);
		}
		return CVI_FAILURE;
	}
	if (type == AAA_TYPE_AE) {
		isp_3aLib_updateAEAlgoInfo(ViPipe);
	} else if (type == AAA_TYPE_AWB) {
		isp_3aLib_updateAWBAlgoInfo(ViPipe);
	}

	isp_3aLib_Ctrl(ViPipe, type);
	isp_smartROI_info_update(ViPipe);
	isp_3aLib_stitch_ctrl(ViPipe, type);

	if (pstIspCtx->stStitchAttr.enable && !pstIspCtx->stStitchAttr.bMainPipe) {
		for (i = 0; i < VI_MAX_PIPE_NUM; i++) {
			if (g_astIspCtx[i]->stStitchAttr.bMainPipe &&
				g_astIspCtx[i]->stStitchAttr.u8Group == pstIspCtx->stStitchAttr.u8Group) {
				mainPipe = i;
				break;
			}
		}
		if (mainPipe != VI_MAX_PIPE_NUM) {
			bMainPipeOk = 1;
		}
	}

	if (type == AAA_TYPE_AE) {
		// isp_3aLib_updateAEAlgoInfo(ViPipe);

		if (pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.aeFunc.pfn_ae_run != NULL) {
			//struct timeval tv1, tv2;

			//gettimeofday(&tv1, NULL);

			pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.aeFunc.pfn_ae_run(
				ViPipe, &aeAlgoInfo[ViPipe], &stAeResult, rsv);

			//gettimeofday(&tv2, NULL);

			//ISP_LOG_ERR("ae run time: %d\n",
			//	((tv2.tv_sec - tv1.tv_sec) * 1000000 + (tv2.tv_usec - tv1.tv_usec)));

			//isp_snsSync_cfg_set(ViPipe);
			if (pstIspCtx->stStitchAttr.enable &&
				(pstIspCtx->stStitchAttr.enStitchAeAwbMode == ISP_STITCH_SYNC_AE_AWB ||
				pstIspCtx->stStitchAttr.enStitchAeAwbMode == ISP_STITCH_SYNC_AE) &&
				!pstIspCtx->stStitchAttr.bMainPipe && bMainPipeOk) {
				memcpy(&(pstIspCtx->stAeResult), &(g_astIspCtx[mainPipe]->stAeResult),
							sizeof(ISP_AE_RESULT_S));
			} else {
				memcpy(&(pstIspCtx->stAeResult), &stAeResult, sizeof(ISP_AE_RESULT_S));
			}
		} else {
			ISP_LOG_ERR("Active AE lib didn't initial or support run func\n");

			return CVI_FAILURE;
		}

		/*TODO@CF. Open BLC here first for AE updaet dgain. Maybe check BLC at param_flush.*/
	} else if (type == AAA_TYPE_AWB) {

		if (pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.awbFunc.pfn_awb_run != NULL) {
			// gettimeofday(&t1, NULL);
			// if (isp_3aLib_updateAWBAlgoInfo(ViPipe) == CVI_SUCCESS)
			pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.awbFunc.pfn_awb_run(
					ViPipe, &awbAlgoInfo[ViPipe], &stAwbResult, rsv);
			if (pstIspCtx->stStitchAttr.enable &&
				(pstIspCtx->stStitchAttr.enStitchAeAwbMode == ISP_STITCH_SYNC_AE_AWB ||
				pstIspCtx->stStitchAttr.enStitchAeAwbMode == ISP_STITCH_SYNC_AWB) &&
				!pstIspCtx->stStitchAttr.bMainPipe && bMainPipeOk) {
				memcpy(&(pstIspCtx->stAwbResult), &(g_astIspCtx[mainPipe]->stAwbResult),
						sizeof(ISP_AWB_RESULT_S));
			} else {
				memcpy(&(pstIspCtx->stAwbResult), &stAwbResult, sizeof(ISP_AWB_RESULT_S));
			}
			if (pstIspCtx->stStitchAttr.enable && pstIspCtx->stStitchAttr.bCalibEnable) {
				ISP_AWB_RESULT_S *tmp = &pstIspCtx->stAwbResult;

				lumaRatio = pstIspCtx->stStitchAttr.u32CalibLumaRatio;
				lumaRatio = (lumaRatio == 0 ? 1024 : lumaRatio);
				tmpRatio = pstIspCtx->stStitchAttr.u32CalibRGainRatio;
				tmpRatio = (tmpRatio == 0 ? 1024 : tmpRatio);
				tmpRatio = tmpRatio * lumaRatio / 1024;
				tmp->au32WhiteBalanceGain[0] = stAwbResult.au32WhiteBalanceGain[0] *
					tmpRatio / 1024;
				tmp->au32WhiteBalanceGain[1] = stAwbResult.au32WhiteBalanceGain[1] *
					lumaRatio / 1024;
				tmp->au32WhiteBalanceGain[2] = stAwbResult.au32WhiteBalanceGain[2] *
					lumaRatio / 1024;
				tmpRatio = pstIspCtx->stStitchAttr.u32CalibBGainRatio;
				tmpRatio = (tmpRatio == 0 ? 1024 : tmpRatio);
				tmpRatio = tmpRatio * lumaRatio / 1024;
				tmp->au32WhiteBalanceGain[3] = stAwbResult.au32WhiteBalanceGain[3] *
					tmpRatio / 1024;
			}
		} else {
			ISP_LOG_ERR("Active AWB lib didn't initial or support run func\n");

			return CVI_FAILURE;
		}
	} else if (type == AAA_TYPE_AF) {
		isp_3aLib_updateAFAlgoInfo(ViPipe);

		if (pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.afFunc.pfn_af_run != NULL) {
			pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.afFunc.pfn_af_run(
				ViPipe, &afAlgoInfo[ViPipe], &stAfResult, rsv);

		} else {
			ISP_LOG_ERR("Active AF lib didn't initial or support run func\n");

			return CVI_FAILURE;
		}
	}

	return CVI_SUCCESS;
}

CVI_S32 isp_3aLib_exit(VI_PIPE ViPipe, AAA_LIB_TYPE_E type)
{
	ISP_LIB_INFO_S *pAlgo;
	ISP_CTX_S *pstIspCtx = NULL;
	CVI_S32 activeIdx = 0;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	activeIdx = pstIspCtx->activeLibIdx[type];
	pAlgo = pAlgoLibReg[type];

	if (activeIdx == -1) {
		if (type != AAA_TYPE_AF) {
			ISP_LOG_WARNING("type %d not registered\n", type);
		}
		return CVI_FAILURE;
	}

	if (type == AAA_TYPE_AE) {
		if (pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.aeFunc.pfn_ae_exit != NULL)
			pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.aeFunc.pfn_ae_exit(ViPipe);
		else {
			ISP_LOG_ERR("type %d registered ae lib can't exit\n", type);
			return -EPERM;
		}
	} else if (type == AAA_TYPE_AWB) {
		if (pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.awbFunc.pfn_awb_exit != NULL)
			pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.awbFunc.pfn_awb_exit(ViPipe);
		else {
			ISP_LOG_ERR("type %d registered awb lib can't exit\n", type);
			return -EPERM;
		}
	} else if (type == AAA_TYPE_AF) {
		if (pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.afFunc.pfn_af_exit != NULL)
			pAlgo[ViPipe * MAX_REGISTER_ALG_LIB_NUM + activeIdx].algoFunc.afFunc.pfn_af_exit(ViPipe);
		else {
			ISP_LOG_WARNING("type %d registered af lib can't exit\n", type);
		}
	}

	return CVI_SUCCESS;
}

CVI_S32 isp_3a_frameCnt_set(VI_PIPE ViPipe, CVI_U32 frameCnt)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	awbAlgoInfo[ViPipe].u32FrameCnt = frameCnt;
	aeAlgoInfo[ViPipe].u32FrameCnt = frameCnt;
	afAlgoInfo[ViPipe].u32FrameCnt = frameCnt;
	return CVI_SUCCESS;
}

