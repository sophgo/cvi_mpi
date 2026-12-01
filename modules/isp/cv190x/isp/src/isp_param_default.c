/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_param_default.c
 * Description:
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <errno.h>
#include <unistd.h>
#include <sys/stat.h>

#include "isp_main_local.h"
#include "isp_debug.h"
#include "isp_defines.h"
#include "cvi_isp.h"
#include "cvi_ae.h"
#include "isp_feature.h"

#define INIT_V(attr, param, value) {(attr).param = (value); }
#define INIT_V_ARRAY(attr, param, ...) do {\
	typeof((attr).param[0]) arr[] = { __VA_ARGS__ };\
	for (CVI_U32 x = 0; x < ARRAY_SIZE(arr); x++) {\
		(attr).param[x] = arr[x];\
	} \
} while (0)
#define INIT_A(attr, param, manual, ...) do {\
	typeof((attr).stManual.param) arr[] = { __VA_ARGS__ };\
	(attr).stManual.param = manual;\
	for (CVI_U32 x = 0; x < ISP_AUTO_ISO_STRENGTH_NUM; x++) {\
		(attr).stAuto.param[x] = arr[x];\
	} \
} while (0)
#define INIT_A_LUT_T(attr, param, len, ...) do {\
	typeof((attr).stManual.param[0]) flat[] = { __VA_ARGS__ };\
	_Static_assert(ARRAY_SIZE(flat) == (len) * (ISP_AUTO_ISO_STRENGTH_NUM + 1),\
		       #param " INIT_A_LUT_T value count mismatch");\
	for (CVI_U32 i = 0; i < (len); i++) {\
		(attr).stManual.param[i] = flat[i * (ISP_AUTO_ISO_STRENGTH_NUM + 1)];\
		for (CVI_U32 x = 0; x < ISP_AUTO_ISO_STRENGTH_NUM; x++) {\
			(attr).stAuto.param[x][i] =\
				flat[i * (ISP_AUTO_ISO_STRENGTH_NUM + 1) + 1 + x];\
		} \
	} \
} while (0)
#define INIT_LV_A_LUT_T(attr, param, len, ...) do {\
	typeof((attr).stManual.param[0]) flat[] = { __VA_ARGS__ };\
	_Static_assert(ARRAY_SIZE(flat) == (len) * (ISP_AUTO_LV_NUM + 1),\
		       #param " INIT_LV_A_LUT_T value count mismatch");\
	for (CVI_U32 i = 0; i < (len); i++) {\
		(attr).stManual.param[i] = flat[i * (ISP_AUTO_LV_NUM + 1)];\
		for (CVI_U32 x = 0; x < ISP_AUTO_LV_NUM; x++) {\
			(attr).stAuto.param[x][i] =\
				flat[i * (ISP_AUTO_LV_NUM + 1) + 1 + x];\
		} \
	} \
} while (0)
#define INIT_LV_A(attr, param, manual, ...) do {\
	typeof((attr).stManual.param) arr[] = { __VA_ARGS__ };\
	(attr).stManual.param = manual;\
	for (CVI_U32 x = 0; x < ISP_AUTO_LV_NUM; x++) {\
		(attr).stAuto.param[x] = arr[x];\
	} \
} while (0)

typedef union {
	ISP_EXPOSURE_ATTR_S isp_exposure_attr;
	ISP_WDR_EXPOSURE_ATTR_S isp_wdr_exposure_attr;
	ISP_IRIS_ATTR_S isp_iris_attr;
	ISP_DCIRIS_ATTR_S isp_dciris_attr;
	ISP_MESH_SHADING_ATTR_S isp_mesh_shading_attr;
	ISP_MESH_SHADING_GAIN_LUT_ATTR_S isp_mesh_shading_gain_lut_attr;
	ISP_DP_DYNAMIC_ATTR_S isp_dp_dynamic_attr;
	ISP_CROSSTALK_ATTR_S isp_crosstalk_attr;
	ISP_BNR_ATTR_S isp_bnr_attr;
	ISP_BNR_FILTER_ATTR_S isp_bnr_filter_attr;
	ISP_RADIAL_SHADING_ATTR_S isp_radial_shading_attr;
	ISP_RADIAL_SHADING_GAIN_LUT_ATTR_S isp_radial_shading_gain_lut_attr;
	ISP_DRC_ATTR_S isp_drc_attr;
	ISP_DEMOSAIC_ATTR_S isp_demosaic_attr;
	ISP_PRESHARPEN_ATTR_S isp_presharpen_attr;
	ISP_PRESHARPEN_REFINE_ATTR_S isp_presharpen_refine_attr;
	ISP_PRESHARPEN_EDGE_EXT_ATTR_S isp_presharpen_edge_ext_attr;
	ISP_CCM_ATTR_S isp_ccm_attr;
	ISP_CCM_SATURATION_ATTR_S isp_ccm_saturation_attr;
	ISP_SATURATION_ATTR_S isp_saturation_attr;
	ISP_GAMMA_ATTR_S isp_gamma_attr;
	ISP_CSC_ATTR_S isp_csc_attr;
	ISP_DCI_ATTR_S isp_dci_attr;
	ISP_DCI_AUTO_GAMMA_ATTR_S isp_dci_auto_gamma_attr;
	ISP_LDCI_ATTR_S isp_ldci_attr;
	ISP_TNR_ATTR_S isp_tnr_attr;
	ISP_TNR_MD_ATTR_S isp_tnr_md_attr;
	ISP_TNR_NR_ATTR_S isp_tnr_nr_attr;
	ISP_CNR_ATTR_S isp_cnr_attr;
	ISP_CNR_FILTER_ATTR_S isp_cnr_filter_attr;
	ISP_SHARPEN_ATTR_S isp_sharpen_attr;
	ISP_CA_ATTR_S isp_ca_attr;
	ISP_CA2_ATTR_S isp_ca2_attr;
	ISP_YCONTRAST_ATTR_S isp_ycontrast_attr;
	ISP_MONO_ATTR_S isp_mono_attr;
	ISP_CCTRL_ATTR_S isp_cctrl_attr;
	ISP_CADJ_ATTR_S isp_cadj_attr;
} U_ISP_PARAM_DEFAULT;

static void setExposureAttrDefault(VI_PIPE ViPipe, U_ISP_PARAM_DEFAULT *param);
static void setWdrExposureAttrDefault(VI_PIPE ViPipe, U_ISP_PARAM_DEFAULT *param);
static void setAERouteDefault(VI_PIPE ViPipe);
static void setIrisAttrDefault(VI_PIPE ViPipe, U_ISP_PARAM_DEFAULT *param);
static void setDcirisAttrDefault(VI_PIPE ViPipe, U_ISP_PARAM_DEFAULT *param);
static void setIspIqParamDefault(VI_PIPE ViPipe, CVI_U32 wdrEn, U_ISP_PARAM_DEFAULT *param);

#include "isp_param_default_module.h"

CVI_S32 isp_iqParam_addr_initDefault(VI_PIPE ViPipe)
{
	ISP_CTX_S *pstIspCtx = NULL;
	CVI_U32 wdrEn = 0;

	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return CVI_FAILURE;
	}

	ISP_GET_CTX(ViPipe, pstIspCtx);
	wdrEn = IS_2to1_WDR_MODE(pstIspCtx->u8SnsWDRMode);

	U_ISP_PARAM_DEFAULT *param = calloc(1, sizeof(U_ISP_PARAM_DEFAULT));
	if (param == NULL) {
		ISP_LOG_ERR("isp param default allocate the U_ISP_PARAM_DEFAULT fail!\n");
		return -1;
	}

	setIspIqParamDefault(ViPipe, wdrEn, param);
	setIspIqParamModuleDefault(ViPipe, wdrEn, param);

	free(param);

	return CVI_SUCCESS;
}

CVI_VOID setExposureAttrDefault(VI_PIPE ViPipe, U_ISP_PARAM_DEFAULT *param)
{
	ISP_LOG_DEBUG("(%d)\n", ViPipe);

	ISP_EXPOSURE_ATTR_S *attr = &param->isp_exposure_attr;

	memset(attr, 0, sizeof(ISP_EXPOSURE_ATTR_S));

	CVI_ISP_GetExposureAttr(ViPipe, attr);

	INIT_V((*attr), bByPass, 0);
	INIT_V((*attr), enOpType, 0);
	INIT_V((*attr), u8AERunInterval, 1);
	INIT_V((*attr), bAERouteExValid, 0);
	INIT_V((*attr), u8DebugMode, 0);
	INIT_V((*attr), bAEGainSepCfg, 1);
	INIT_V((*attr), s8SensorSensitivity, 0);

	INIT_V((*attr).stManual, enExpTimeOpType, 0);
	INIT_V((*attr).stManual, enAGainOpType, 0);
	INIT_V((*attr).stManual, enDGainOpType, 0);
	INIT_V((*attr).stManual, enISPDGainOpType, 0);
	INIT_V((*attr).stManual, enISONumOpType, 0);
	INIT_V((*attr).stManual, u32ExpTime, 16384);
	INIT_V((*attr).stManual, u32AGain, 1024);
	INIT_V((*attr).stManual, u32DGain, 1024);
	INIT_V((*attr).stManual, u32ISPDGain, 1024);
	INIT_V((*attr).stManual, enGainType, 0);
	INIT_V((*attr).stManual, u32ISONum, 100);

	INIT_V((*attr).stAuto, stExpTimeRange.u32Min, 10);
	INIT_V((*attr).stAuto, stExpTimeRange.u32Max, 100000);
	INIT_V((*attr).stAuto, stAGainRange.u32Max, 204800);
	INIT_V((*attr).stAuto, stDGainRange.u32Max, 204800);
	INIT_V((*attr).stAuto, stISONumRange.u32Max, 128000000);
	INIT_V((*attr).stAuto, stSysGainRange.u32Max, 1310720000);

	INIT_V((*attr).stAuto, enGainType, 0);
	INIT_V((*attr).stAuto, stISONumRange.u32Min, 100);
	INIT_V((*attr).stAuto, stAGainRange.u32Min, 1024);
	INIT_V((*attr).stAuto, stDGainRange.u32Min, 1024);
	INIT_V((*attr).stAuto, stISPDGainRange.u32Max, 32767);
	INIT_V((*attr).stAuto, stISPDGainRange.u32Min, 1024);
	INIT_V((*attr).stAuto, stSysGainRange.u32Min, 1024);
	INIT_V((*attr).stAuto, u8Speed, 64);
	INIT_V((*attr).stAuto, u16BlackSpeedBias, 144);
	INIT_V((*attr).stAuto, u8Tolerance, 10);
	INIT_V((*attr).stAuto, u8Compensation, 56);
	INIT_V((*attr).stAuto, u16EVBias, 1024);
	INIT_V((*attr).stAuto, enAEStrategyMode, 0);
	INIT_V((*attr).stAuto, u16HistRatioSlope, 128);
	INIT_V((*attr).stAuto, u8MaxHistOffset, 0);
	INIT_V((*attr).stAuto, enAEMode, 1);
	INIT_V((*attr).stAuto, stAntiflicker.bEnable, 0);
	INIT_V((*attr).stAuto, stAntiflicker.enMode, 1);
	INIT_V((*attr).stAuto, stAntiflicker.enFrequency, 0);
	INIT_V((*attr).stAuto, stSubflicker.bEnable, 0);
	INIT_V((*attr).stAuto, stSubflicker.u8LumaDiff, 50);
	INIT_V((*attr).stAuto, bManualExpValue, 0);
	INIT_V((*attr).stAuto, u32ExpValue, 0);
	INIT_V_ARRAY((*attr).stAuto, au8AdjustTargetMin, 40, 40, 40, 40,
	40, 40,	40, 40, 40, 40, 40, 45, 50, 50, 50, 50, 50, 50, 60,
	60, 60
	);
	INIT_V_ARRAY((*attr).stAuto, au8AdjustTargetMax, 50, 50, 50, 50,
	50, 50, 50, 50, 50, 50, 50, 60, 60, 60, 60, 60, 60, 60, 70,
	70, 70
	);

	INIT_V((*attr).stAuto, bEnableFaceAE, 0);
	INIT_V((*attr).stAuto, u8FaceTargetLuma, 46);
	INIT_V((*attr).stAuto, u8FaceWeight, 80);

	INIT_V_ARRAY((*attr).stAuto, u8HighLightLumaThr,
	224, 224, 224, 224, 224, 224, 224, 224, 224, 224, 224, 224, 224, 224,
	224, 224, 224, 224, 224, 224, 224
	);
	INIT_V_ARRAY((*attr).stAuto, u8HighLightBufLumaThr,
	176, 176, 176, 176, 176, 176, 176, 176, 176, 176, 176, 176, 176, 176,
	176, 176, 176, 176, 176, 176, 176
	);
	INIT_V_ARRAY((*attr).stAuto, u8LowLightLumaThr,
	16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
	16, 16, 16, 16, 16, 16, 16
	);
	INIT_V_ARRAY((*attr).stAuto, u8LowLightBufLumaThr,
	48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48, 48,
	48, 48, 48, 48, 48, 48, 48
	);
	INIT_V((*attr).stAuto, bHistogramAssist, 0);
	INIT_V_ARRAY((*attr).stAuto, u16AEStrategyThr,
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	2, 2, 2, 2, 2, 2, 2
	);
	INIT_V((*attr).stAuto, u16StsWithWBGainStr, 0);

	CVI_ISP_SetExposureAttr(ViPipe, attr);
}

CVI_VOID setWdrExposureAttrDefault(VI_PIPE ViPipe, U_ISP_PARAM_DEFAULT *param)
{
	ISP_LOG_DEBUG("(%d)\n", ViPipe);

	ISP_WDR_EXPOSURE_ATTR_S *attr = &param->isp_wdr_exposure_attr;

	memset(attr, 0, sizeof(ISP_WDR_EXPOSURE_ATTR_S));

	INIT_V((*attr), enExpRatioType, 0);	// TODO@Kidd check "Op" with lenny, vincent
	INIT_V_ARRAY((*attr), au32ExpRatio, 256, 256, 256);
	INIT_V((*attr), u32ExpRatioMax, 1024);
	INIT_V((*attr), u32ExpRatioMin, 256);
	INIT_V((*attr), u16Tolerance, 2);
	INIT_V((*attr), u16Speed, 32);
	INIT_V((*attr), u16RatioBias, 1024);
	INIT_V((*attr), u8SECompensation, 56);
	INIT_V((*attr), enExpMainChn, 0);
	INIT_V_ARRAY((*attr), au8LEAdjustTargetMin,
	20, 20, 20, 25, 35, 40, 40, 40, 40, 40, 40, 45, 50, 70, 80, 90, 100, 110, 120, 135, 150
	);
	INIT_V_ARRAY((*attr), au8LEAdjustTargetMax,
	20, 20, 20, 25, 35, 40, 40, 40, 40, 40, 40, 45, 50, 70, 80, 90, 100, 110, 120, 135, 150
	);
	INIT_V_ARRAY((*attr), au8SEAdjustTargetMin,
	10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 15, 15, 20, 20, 20, 20, 20, 20, 25, 30
	);
	INIT_V_ARRAY((*attr), au8SEAdjustTargetMax,
	10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 15, 15, 20, 20, 20, 20, 20, 20, 25, 30
	);

	CVI_ISP_SetWDRExposureAttr(ViPipe, attr);
}

/* Set valid default AE route attributes to avoid "has same node" validation errors.
 * When AeInfo is uninitialized (all zeros), AE_Route_Init creates route nodes
 * with identical IntTime/SysGain values, which fails AE_CheckRouteAttrValid.
 * These defaults ensure each adjacent node differs in exactly ONE parameter.
 */
static void setAERouteDefault(VI_PIPE ViPipe)
{
	ISP_AE_ROUTE_S stRoute;
	ISP_AE_ROUTE_EX_S stRouteEx;

	/* Route (3 nodes): min_time → max_time → max_gain
	 * Node 0→1: only IntTime changes
	 * Node 1→2: only SysGain changes
	 */
	memset(&stRoute, 0, sizeof(ISP_AE_ROUTE_S));
	stRoute.u32TotalNum = 3;

	/* Node 0: min exposure time, min gain */
	stRoute.astRouteNode[0].u32IntTime = 10;
	stRoute.astRouteNode[0].u32SysGain = 1024;
	stRoute.astRouteNode[0].enIrisFNO = ISP_IRIS_F_NO_1_0;
	stRoute.astRouteNode[0].u32IrisFNOLin = 1 << ISP_IRIS_F_NO_1_0;

	/* Node 1: max exposure time, min gain (only IntTime changed) */
	stRoute.astRouteNode[1].u32IntTime = 100000;
	stRoute.astRouteNode[1].u32SysGain = 1024;
	stRoute.astRouteNode[1].enIrisFNO = ISP_IRIS_F_NO_1_0;
	stRoute.astRouteNode[1].u32IrisFNOLin = 1 << ISP_IRIS_F_NO_1_0;

	/* Node 2: max exposure time, max gain (only SysGain changed) */
	stRoute.astRouteNode[2].u32IntTime = 100000;
	stRoute.astRouteNode[2].u32SysGain = 1310720000;
	stRoute.astRouteNode[2].enIrisFNO = ISP_IRIS_F_NO_1_0;
	stRoute.astRouteNode[2].u32IrisFNOLin = 1 << ISP_IRIS_F_NO_1_0;

	CVI_ISP_SetAERouteAttr(ViPipe, &stRoute);
	CVI_ISP_SetAERouteSFAttr(ViPipe, &stRoute);

	/* RouteEx (5 nodes): min_time → max_time → max_again → max_dgain → max_ispdgain
	 * Each adjacent pair differs in exactly ONE parameter.
	 */
	memset(&stRouteEx, 0, sizeof(ISP_AE_ROUTE_EX_S));
	stRouteEx.u32TotalNum = 5;

	/* Node 0: min time, min gains */
	stRouteEx.astRouteExNode[0].u32IntTime = 10;
	stRouteEx.astRouteExNode[0].u32Again = 1024;
	stRouteEx.astRouteExNode[0].u32Dgain = 1024;
	stRouteEx.astRouteExNode[0].u32IspDgain = 1024;
	stRouteEx.astRouteExNode[0].enIrisFNO = ISP_IRIS_F_NO_1_0;
	stRouteEx.astRouteExNode[0].u32IrisFNOLin = 1 << ISP_IRIS_F_NO_1_0;

	/* Node 1: max time, min gains (only IntTime changed) */
	stRouteEx.astRouteExNode[1].u32IntTime = 100000;
	stRouteEx.astRouteExNode[1].u32Again = 1024;
	stRouteEx.astRouteExNode[1].u32Dgain = 1024;
	stRouteEx.astRouteExNode[1].u32IspDgain = 1024;
	stRouteEx.astRouteExNode[1].enIrisFNO = ISP_IRIS_F_NO_1_0;
	stRouteEx.astRouteExNode[1].u32IrisFNOLin = 1 << ISP_IRIS_F_NO_1_0;

	/* Node 2: max time, max again, min dgain/ispgain (only Again changed) */
	stRouteEx.astRouteExNode[2].u32IntTime = 100000;
	stRouteEx.astRouteExNode[2].u32Again = 204800;
	stRouteEx.astRouteExNode[2].u32Dgain = 1024;
	stRouteEx.astRouteExNode[2].u32IspDgain = 1024;
	stRouteEx.astRouteExNode[2].enIrisFNO = ISP_IRIS_F_NO_1_0;
	stRouteEx.astRouteExNode[2].u32IrisFNOLin = 1 << ISP_IRIS_F_NO_1_0;

	/* Node 3: max time, max again, max dgain, min ispgain (only Dgain changed) */
	stRouteEx.astRouteExNode[3].u32IntTime = 100000;
	stRouteEx.astRouteExNode[3].u32Again = 204800;
	stRouteEx.astRouteExNode[3].u32Dgain = 32767;
	stRouteEx.astRouteExNode[3].u32IspDgain = 1024;
	stRouteEx.astRouteExNode[3].enIrisFNO = ISP_IRIS_F_NO_1_0;
	stRouteEx.astRouteExNode[3].u32IrisFNOLin = 1 << ISP_IRIS_F_NO_1_0;

	/* Node 4: max time, max again, max dgain, max ispgain (only IspDgain changed) */
	stRouteEx.astRouteExNode[4].u32IntTime = 100000;
	stRouteEx.astRouteExNode[4].u32Again = 204800;
	stRouteEx.astRouteExNode[4].u32Dgain = 32767;
	stRouteEx.astRouteExNode[4].u32IspDgain = 32767;
	stRouteEx.astRouteExNode[4].enIrisFNO = ISP_IRIS_F_NO_1_0;
	stRouteEx.astRouteExNode[4].u32IrisFNOLin = 1 << ISP_IRIS_F_NO_1_0;

	CVI_ISP_SetAERouteAttrEx(ViPipe, &stRouteEx);
	CVI_ISP_SetAERouteSFAttrEx(ViPipe, &stRouteEx);
}

static void setIrisAttrDefault(VI_PIPE ViPipe, U_ISP_PARAM_DEFAULT *param)
{
	ISP_LOG_DEBUG("(%d)\n", ViPipe);

	ISP_IRIS_ATTR_S *attr = &param->isp_iris_attr;

	memset(attr, 0, sizeof(ISP_IRIS_ATTR_S));

	INIT_V((*attr), bEnable, 0);
	INIT_V((*attr), enOpType, 0);
	INIT_V((*attr), enIrisType, 0);
	INIT_V((*attr), enIrisStatus, 0);
	INIT_V((*attr).stMIAttr, u32HoldValue, 500);
	INIT_V((*attr).stMIAttr, enIrisFNO, 0);

	CVI_ISP_SetIrisAttr(ViPipe, attr);
}

static void setDcirisAttrDefault(VI_PIPE ViPipe, U_ISP_PARAM_DEFAULT *param)
{
	ISP_LOG_DEBUG("(%d)\n", ViPipe);

	ISP_DCIRIS_ATTR_S *attr = &param->isp_dciris_attr;

	memset(attr, 0, sizeof(ISP_DCIRIS_ATTR_S));

	INIT_V((*attr), s32Kp, 11500);
	INIT_V((*attr), s32Ki, 1500);
	INIT_V((*attr), s32Kd, 5000);
	INIT_V((*attr), u32MinPwmDuty, 200);
	INIT_V((*attr), u32MaxPwmDuty, 800);
	INIT_V((*attr), u32OpenPwmDuty, 700);
	INIT_V((*attr), u32MaxSafeLuma, 512);
	INIT_V((*attr), u32ToSafePwmDuty, 475);
	INIT_V((*attr), enIrisPIDMode, 0);

	CVI_ISP_SetDcirisAttr(ViPipe, attr);
}

static void setIspIqParamDefault(VI_PIPE ViPipe, CVI_U32 wdrEn, U_ISP_PARAM_DEFAULT *param)
{
	UNUSED(wdrEn);
	setExposureAttrDefault(ViPipe, param);
	setWdrExposureAttrDefault(ViPipe, param);
	setAERouteDefault(ViPipe);
	setIrisAttrDefault(ViPipe, param);
	setDcirisAttrDefault(ViPipe, param);
}

