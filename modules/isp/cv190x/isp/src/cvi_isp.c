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

// AE/AWB Debug callback function
ISP_AE_DEBUG_FUNC_S aeAlgoInternalLibReg[VI_MAX_PIPE_NUM] = {
	[0 ... VI_MAX_PIPE_NUM - 1].pfn_ae_dumplog = NULL,
	[0 ... VI_MAX_PIPE_NUM - 1].pfn_ae_setdumplogpath = NULL
};

ISP_AWB_DEBUG_FUNC_S awbAlgoInternalLibReg[VI_MAX_PIPE_NUM] = {
	[0 ... VI_MAX_PIPE_NUM - 1].pfn_awb_dumplog = NULL,
	[0 ... VI_MAX_PIPE_NUM - 1].pfn_awb_setdumplogpath = NULL
};

CVI_S32 CVI_ISP_AELibRegInternalCallBack(VI_PIPE ViPipe, ISP_AE_DEBUG_FUNC_S *pstRegister)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstRegister == CVI_NULL) {
		return CVI_FAILURE;
	}

	aeAlgoInternalLibReg[ViPipe].pfn_ae_dumplog = pstRegister->pfn_ae_dumplog;
	aeAlgoInternalLibReg[ViPipe].pfn_ae_setdumplogpath = pstRegister->pfn_ae_setdumplogpath;

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_AELibUnRegInternalCallBack(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	aeAlgoInternalLibReg[ViPipe].pfn_ae_dumplog = NULL;
	aeAlgoInternalLibReg[ViPipe].pfn_ae_setdumplogpath = NULL;

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_AWBLibRegInternalCallBack(VI_PIPE ViPipe, ISP_AWB_DEBUG_FUNC_S *pstRegister)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstRegister == CVI_NULL) {
		return CVI_FAILURE;
	}

	awbAlgoInternalLibReg[ViPipe].pfn_awb_dumplog = pstRegister->pfn_awb_dumplog;
	awbAlgoInternalLibReg[ViPipe].pfn_awb_setdumplogpath = pstRegister->pfn_awb_setdumplogpath;

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_AWBLibUnRegInternalCallBack(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	awbAlgoInternalLibReg[ViPipe].pfn_awb_dumplog = NULL;
	awbAlgoInternalLibReg[ViPipe].pfn_awb_setdumplogpath = NULL;

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_RunOnce(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CHECK_DEV_VALUE(ViPipe);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_MemInit(VI_PIPE ViPipe)
{
	CHECK_DEV_VALUE(ViPipe);
	isp_mgr_buf_init(ViPipe, 0);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_SetFMWState(VI_PIPE ViPipe, const ISP_FMW_STATE_E enState)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}
	isp_freeze_set_fw_state(ViPipe, enState);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetFMWState(VI_PIPE ViPipe, ISP_FMW_STATE_E *penState)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (penState == CVI_NULL) {
		return CVI_FAILURE;
	}
	isp_freeze_get_fw_state(ViPipe, penState);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_SetModuleControl(VI_PIPE ViPipe, const ISP_MODULE_CTRL_U *punModCtrl)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (punModCtrl == CVI_NULL) {
		return CVI_FAILURE;
	}

	ISP_MODULE_CTRL_U tmpModCtrl = *punModCtrl;

	isp_feature_ctrl_set_module_ctrl(ViPipe, &tmpModCtrl);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetModuleControl(VI_PIPE ViPipe, ISP_MODULE_CTRL_U *punModCtrl)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (punModCtrl == CVI_NULL) {
		return CVI_FAILURE;
	}

	isp_feature_ctrl_get_module_ctrl(ViPipe, punModCtrl);

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetVDTimeOut(VI_PIPE ViPipe, ISP_VD_TYPE_E enIspVDType, CVI_U32 u32MilliSec)
{
#define SEC_TO_USEC 1000000
#define MSEC_TO_USEC 1000
#define USEC_TO_NSEC 1000
	ISP_CTX_S *pstIspCtx = NULL;
	CVI_S32 s32Ret;
	CVI_U32 timeoutSec;
	CVI_U32 timeoutUSec;
	struct timeval currentTime;
	struct timespec outtime;

	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	ISP_GET_CTX(ViPipe, pstIspCtx);

	pthread_mutex_lock(&pstIspCtx->ispEventLock);
	// wait event timeout.
	// When time out set to 0. Wait forever.
	if (u32MilliSec == 0) {
		s32Ret = pthread_cond_wait(&pstIspCtx->ispEventCond[enIspVDType], &pstIspCtx->ispEventLock);
	} else {
		gettimeofday(&currentTime, NULL);
		// calculate timeout system time.
		timeoutSec = (currentTime.tv_usec + u32MilliSec * MSEC_TO_USEC) / SEC_TO_USEC;
		timeoutUSec = (currentTime.tv_usec + u32MilliSec * MSEC_TO_USEC) - (timeoutSec * SEC_TO_USEC);

		outtime.tv_sec = currentTime.tv_sec + timeoutSec;
		outtime.tv_nsec = timeoutUSec * USEC_TO_NSEC;

		s32Ret = pthread_cond_timedwait(&pstIspCtx->ispEventCond[enIspVDType],
			&pstIspCtx->ispEventLock, &outtime);
	}
	if (s32Ret != 0) {
		ISP_LOG_ERR("ViPipe %d Type %d wait time out with %#x\n", ViPipe, enIspVDType, s32Ret);
		pthread_mutex_unlock(&pstIspCtx->ispEventLock);
		return s32Ret;
	}
	pthread_mutex_unlock(&pstIspCtx->ispEventLock);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_SetSmartInfo(VI_PIPE ViPipe, const ISP_SMART_INFO_S *pstSmartInfo, CVI_U8 TimeOut)
{
	return isp_3aLib_smart_info_set(ViPipe, pstSmartInfo, TimeOut);
}

CVI_S32 CVI_ISP_GetSmartInfo(VI_PIPE ViPipe, ISP_SMART_INFO_S *pstSmartInfo)
{
	return isp_3aLib_smart_info_get(ViPipe, pstSmartInfo);
}

CVI_S32 CVI_ISP_SetBypassFrm(VI_PIPE ViPipe, CVI_U8 bypassNum)
{
	ISP_LOG_INFO("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	return isp_freeze_set_bypass_frame_num(ViPipe, bypassNum);
}

CVI_S32 CVI_ISP_GetBypassFrm(VI_PIPE ViPipe, CVI_U8 *pbypassNum)
{
	ISP_LOG_INFO("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	*pbypassNum = isp_freeze_get_bypass_frame_num(ViPipe);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_SetBindAttr(VI_PIPE ViPipe, const ISP_BIND_ATTR_S *pstBindAttr)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstBindAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret;
	CVI_U32 i;
	ISP_CTX_S *pstIspCtx = NULL;
	ALG_LIB_S bindInfo[AAA_TYPE_MAX] = {
		pstBindAttr->stAeLib,
		pstBindAttr->stAwbLib,
		pstBindAttr->stAfLib};

	ISP_GET_CTX(ViPipe, pstIspCtx);
	for (i = 0; i < AAA_TYPE_MAX; i++) {

		if ((bindInfo[i].s32Id != -1) && (strlen(bindInfo[i].acLibName) != 0)) {
			ret = isp_3aLib_find(ViPipe, &(bindInfo[i]), i);
			// When can't find 3a register lib. Only show message for remind.
			if (ret != ISP_3ALIB_FIND_FAIL) {
				pstIspCtx->activeLibIdx[i] = ret;
			} else {
				ISP_LOG_DEBUG("Find type %u Lib fail. Bind Lib NG %d\n", i, ret);
			}
		}
	}

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetBindAttr(VI_PIPE ViPipe, ISP_BIND_ATTR_S *pstBindAttr)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstBindAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	isp_3aLib_get(ViPipe, &(pstBindAttr->stAeLib), AAA_TYPE_AE);
	isp_3aLib_get(ViPipe, &(pstBindAttr->stAwbLib), AAA_TYPE_AWB);
	isp_3aLib_get(ViPipe, &(pstBindAttr->stAfLib), AAA_TYPE_AF);

	ISP_LOG_DEBUG("pstBindAttr->stAeLib %s %d\n"
		, pstBindAttr->stAeLib.acLibName,  pstBindAttr->stAeLib.s32Id);
	ISP_LOG_DEBUG("pstBindAttr->stAwbLib %s %d\n"
		, pstBindAttr->stAwbLib.acLibName,  pstBindAttr->stAwbLib.s32Id);
	ISP_LOG_DEBUG("pstBindAttr->stAfLib %s %d\n"
		, pstBindAttr->stAfLib.acLibName,  pstBindAttr->stAfLib.s32Id);

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_SensorRegCallBack(VI_PIPE ViPipe, ISP_SNS_ATTR_INFO_S *pstSnsAttrInfo,
						ISP_SENSOR_REGISTER_S *pstRegister)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstSnsAttrInfo == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (pstRegister == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 s32Ret;
	ISP_CTX_S *pstIspCtx = CVI_NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);
	if (pstIspCtx == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (pstIspCtx->bSnsReg == CVI_TRUE)
		return CVI_FAILURE;
	s32Ret = isp_sensor_register(ViPipe, pstSnsAttrInfo, pstRegister);
	if (s32Ret != CVI_SUCCESS)
		return s32Ret;
	pstIspCtx->stBindAttr.sensorId = pstSnsAttrInfo->eSensorId;
	pstIspCtx->bSnsReg = CVI_TRUE;

	return s32Ret;
}

CVI_S32 CVI_ISP_SensorUnRegCallBack(VI_PIPE ViPipe, SENSOR_ID SensorId)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	SENSOR_ID sensorId = 0;
	CVI_S32 s32Ret;
	ISP_CTX_S *pstIspCtx = CVI_NULL;

	if (g_astIspCtx[ViPipe] != CVI_NULL) {
		ISP_GET_CTX(ViPipe, pstIspCtx);
	}

	isp_sensor_getId(ViPipe, &sensorId);

	if (pstIspCtx != CVI_NULL) {
		if (pstIspCtx->stBindAttr.sensorId != sensorId) {
			ISP_LOG_ERR("ViPipe %d current sensor is %d, unregister sensor is %d\n",
				ViPipe, pstIspCtx->stBindAttr.sensorId, sensorId);
			return -EINVAL;
		}
	}
	s32Ret = isp_sensor_unRegister(ViPipe);
	if (pstIspCtx != CVI_NULL) {
		pstIspCtx->bSnsReg = CVI_FALSE;
	}

	UNUSED(SensorId);

	return s32Ret;
}

CVI_S32 CVI_ISP_SyncSensorCfg(VI_PIPE ViPipe)
{
	UNUSED(ViPipe); // TODO
	return CVI_SUCCESS;
	//return isp_snsSync_cfg_set(ViPipe);
}

CVI_S32 CVI_ISP_AELibRegCallBack(VI_PIPE ViPipe, ALG_LIB_S *pstAeLib, ISP_AE_REGISTER_S *pstRegister)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstAeLib == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (pstRegister == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 aelib_index;
	CVI_S32 ret = CVI_SUCCESS;

	aelib_index = isp_3aLib_find(ViPipe, pstAeLib, AAA_TYPE_AE);
	if (aelib_index != ISP_3ALIB_FIND_FAIL) {
		ISP_LOG_ERR("AE Lib already be registered\n");
		return -EINVAL;
	}

	ret = isp_3aLib_reg(ViPipe, pstAeLib, &(pstRegister->stAeExpFunc), AAA_TYPE_AE);
	if (ret != CVI_SUCCESS) {
		ISP_LOG_ERR("AE Lib register fail\n");
		isp_reg_lib_dump();
	}

	return ret;
}

CVI_S32 CVI_ISP_AWBLibRegCallBack(VI_PIPE ViPipe, ALG_LIB_S *pstAwbLib, ISP_AWB_REGISTER_S *pstRegister)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstAwbLib == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (pstRegister == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 awblib_index;
	CVI_S32 ret = CVI_SUCCESS;

	awblib_index = isp_3aLib_find(ViPipe, pstAwbLib, AAA_TYPE_AWB);
	if (awblib_index != ISP_3ALIB_FIND_FAIL) {
		ISP_LOG_ERR("AWB Lib already be registered\n");
		return -EINVAL;
	}

	ret = isp_3aLib_reg(ViPipe, pstAwbLib, &(pstRegister->stAwbExpFunc), AAA_TYPE_AWB);
	if (ret != CVI_SUCCESS) {
		ISP_LOG_ERR("AWB Lib register fail\n");
		isp_reg_lib_dump();
	}

	return ret;
}

CVI_S32 CVI_ISP_AFLibRegCallBack(VI_PIPE ViPipe, ALG_LIB_S *pstAfLib, ISP_AF_REGISTER_S *pstRegister)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstAfLib == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (pstRegister == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 aflib_index;
	CVI_S32 ret = CVI_SUCCESS;

	aflib_index = isp_3aLib_find(ViPipe, pstAfLib, AAA_TYPE_AF);
	if (aflib_index != ISP_3ALIB_FIND_FAIL) {
		ISP_LOG_ERR("AF Lib already be registered\n");
		return -EINVAL;
	}

	ret = isp_3aLib_reg(ViPipe, pstAfLib, &(pstRegister->stAfExpFunc), AAA_TYPE_AF);
	if (ret != CVI_SUCCESS) {
		ISP_LOG_ERR("AF Lib register fail\n");
		isp_reg_lib_dump();
	}

	return ret;
}

CVI_S32 CVI_ISP_AELibUnRegCallBack(VI_PIPE ViPipe, ALG_LIB_S *pstAeLib)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstAeLib == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (isp_3aLib_unreg(ViPipe, pstAeLib, AAA_TYPE_AE) != CVI_SUCCESS) {
		ISP_LOG_ERR("AE Lib unregister fail\n");
		isp_reg_lib_dump();
		return -EINVAL;
	}

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_AWBLibUnRegCallBack(VI_PIPE ViPipe, ALG_LIB_S *pstAwbLib)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstAwbLib == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (isp_3aLib_unreg(ViPipe, pstAwbLib, AAA_TYPE_AWB) != CVI_SUCCESS) {
		ISP_LOG_ERR("AWB Lib unregister fail\n");
		isp_reg_lib_dump();
		return -EINVAL;
	}

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_AFLibUnRegCallBack(VI_PIPE ViPipe, ALG_LIB_S *pstAfLib)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	if (pstAfLib == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (isp_3aLib_unreg(ViPipe, pstAfLib, AAA_TYPE_AF) != CVI_SUCCESS) {
		ISP_LOG_ERR("AF Lib unregister fail\n");
		isp_reg_lib_dump();
		return -EINVAL;
	}

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetIspRunState(VI_PIPE ViPipe, CVI_BOOL *bIspRun)
{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);
	*bIspRun = pstIspCtx->bIspRun;

	return CVI_SUCCESS;
}
