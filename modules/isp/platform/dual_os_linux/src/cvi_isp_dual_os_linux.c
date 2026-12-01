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
#include "cvi_af.h"
#include "cvi_comm_isp.h"
#include "isp_debug.h"
#include "isp_main_local.h"
#include "isp_defines.h"
#include "isp_3a.h"
#include "isp_tun_buf_ctrl.h"
#include "isp_ioctl.h"
#include "isp_ipc_local.h"
#include "peri.h"
#include "isp_sts_ctrl.h"
#include "isp_freeze.h"
#include "isp_feature.h"
#include "isp_mgr_buf.h"
#include "3A_internal.h"
#include "isp_interpolate.h"
#ifndef ISP_IPC_CLIENT
#include "isp_feature_ctrl.h"

extern const struct isp_module_ctrl *g_isp_dual_os_mods[];

static CVI_BOOL g_isp_thread_run[VI_MAX_PIPE_NUM];
static pthread_mutex_t g_isp_run_mutex = PTHREAD_MUTEX_INITIALIZER;
#endif /* ISP_IPC_CLIENT */

#if ENABLE_ISP_IPC
#else
#include "msg_isp.h"
#include "cvi_msg_client.h"
#endif

#if ENABLE_ISP_IPC
// TODO
#else
#define NAME_SIZE 20
#define ENV_SIZE 20
static CVI_S32 set_sensorname_to_environment(VI_PIPE ViPipe)
{
	CVI_CHAR sensorNameEnv[NAME_SIZE] = {0}, chEnvValue[ENV_SIZE] = {0};
	SENSOR_ID sensorId = 0;
	CVI_S32 ret = 0;

	//isp_sensor_getId(ViPipe, &sensorId); // TODO
	snprintf(chEnvValue, ENV_SIZE, "%d", sensorId);
	snprintf(sensorNameEnv, NAME_SIZE, "SENSORNAME%d", ViPipe);
	ret = setenv(sensorNameEnv, chEnvValue, 1);
	if (ret != 0) {
		ISP_LOG_DEBUG("set env value:%s fail.\n", chEnvValue);
	}

	return 0;
}

static CVI_S32 unset_sensorname_to_environment(VI_PIPE ViPipe)
{
	CVI_S32 ret = 0;
	CVI_CHAR sensorNameEnv[NAME_SIZE] = {0};

	snprintf(sensorNameEnv, NAME_SIZE, "SENSORNAME%d", ViPipe);
	ret = unsetenv(sensorNameEnv);
	if (ret != 0) {
		ISP_LOG_WARNING("unset env: %s fail.\n", sensorNameEnv);
	}

	return 0;
}

CVI_S32 CVI_ISP_Init(VI_PIPE ViPipe)
{
	ISP_LOG_INFO("+\n");
	CVI_S32 s32Ret = CVI_SUCCESS;

	CVI_U32 u32ModFd = MODFD(CVI_ID_ISP, ViPipe, 0);

	s32Ret = CVI_MSG_SendSync(u32ModFd, MSG_CMD_ISP_INIT, NULL, 0, NULL);

	if (s32Ret != CVI_SUCCESS) {
		ISP_LOG_ERR("%d\n", s32Ret);
	}

	/*set env variable to make libbin be able to get sensor name.*/
	set_sensorname_to_environment(ViPipe);

	isp_dbg_init();

	return s32Ret;
}

CVI_S32 CVI_ISP_Run(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

#ifndef ISP_IPC_CLIENT
	pthread_mutex_lock(&g_isp_run_mutex);
	if (g_isp_thread_run[ViPipe]) {
		ISP_LOG_WARNING("ISP pipe %d already running\n", ViPipe);
		pthread_mutex_unlock(&g_isp_run_mutex);
		return CVI_SUCCESS;
	}
	g_isp_thread_run[ViPipe] = CVI_TRUE;
	pthread_mutex_unlock(&g_isp_run_mutex);

	while (g_isp_thread_run[ViPipe]) {
		ISP_CTX_S *pstIspCtx = NULL;
		ISP_ALGO_RESULT_S algoResult;
		CVI_S32 ret;

		ret = CVI_ISP_GetVDTimeOut(ViPipe, ISP_VD_BE_END, 500);
		if (ret != CVI_SUCCESS) {
			/* timeout or error, loop and retry */
			continue;
		}

		ISP_GET_CTX(ViPipe, pstIspCtx);
		memset(&algoResult, 0, sizeof(algoResult));
		algoResult.u32FrameIdx  = pstIspCtx->frameCnt;
		algoResult.u32PreBlcIso = pstIspCtx->stAeResult.u32BlcIso;
		algoResult.u32PostBlcIso = pstIspCtx->stAeResult.u32BlcIso;
		algoResult.afAEEVRatio[ISP_CHANNEL_LE] =
			pstIspCtx->stAeResult.fEvRatio[ISP_CHANNEL_LE];

		isp_interpolate_update(ViPipe,
			pstIspCtx->stAeResult.u32Iso,
			pstIspCtx->stAeResult.u32Iso,
			pstIspCtx->stAeResult.u32BlcIso,
			pstIspCtx->stAeResult.u32BlcIso,
			pstIspCtx->stAeResult.u32ExpRatio,
			pstIspCtx->stAeResult.s16CurrentLV);

		for (int i = 0; g_isp_dual_os_mods[i]; i++)
			if (g_isp_dual_os_mods[i]->ctrl)
				g_isp_dual_os_mods[i]->ctrl(ViPipe, MOD_CMD_POST_EOF, &algoResult);
	}
#endif /* ISP_IPC_CLIENT */

	ISP_LOG_DEBUG("ISP pipe %d run exit\n", ViPipe);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_Exit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

#ifndef ISP_IPC_CLIENT
	pthread_mutex_lock(&g_isp_run_mutex);
	g_isp_thread_run[ViPipe] = CVI_FALSE;
	pthread_mutex_unlock(&g_isp_run_mutex);

	for (int i = 0; g_isp_dual_os_mods[i]; i++)
		if (g_isp_dual_os_mods[i]->uninit)
			g_isp_dual_os_mods[i]->uninit(ViPipe);
#endif /* ISP_IPC_CLIENT */

	isp_mgr_buf_uninit(ViPipe);

	if (!CVI_MSG_IsInited()) {
		return CVI_SUCCESS;
	}
	CVI_U32 u32ModFd = MODFD(CVI_ID_ISP, ViPipe, 0);

	ret = CVI_MSG_SendSync(u32ModFd, MSG_CMD_ISP_EXIT, NULL, 0, NULL);

	//if (ret != CVI_SUCCESS) {
	//	ISP_LOG_ERR("%d\n", ret);
	//}

	unset_sensorname_to_environment(ViPipe);

	isp_dbg_deinit();

	return ret;
}

CVI_S32 CVI_ISP_MemInit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 s32ret = CVI_SUCCESS;
	CVI_U64 u64PhyAddr = 0x00;

	CVI_U32 u32ModFd = MODFD(CVI_ID_ISP, ViPipe, 0);

	s32ret = CVI_MSG_SendSync(u32ModFd, MSG_CMD_ISP_MEM_INIT, &u64PhyAddr, sizeof(CVI_U64), NULL);

	if (s32ret != CVI_SUCCESS) {
		ISP_LOG_ERR("%d\n", s32ret);
	}

	isp_mgr_buf_init(ViPipe, u64PhyAddr);
#ifndef ISP_IPC_CLIENT
	for (int i = 0; g_isp_dual_os_mods[i]; i++)
		if (g_isp_dual_os_mods[i]->init)
			g_isp_dual_os_mods[i]->init(ViPipe);
#endif

	return s32ret;
}

CVI_S32 CVI_ISP_SetFMWState(VI_PIPE ViPipe, const ISP_FMW_STATE_E enState)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}
	CVI_S32 s32Ret = CVI_SUCCESS;
	MSG_PRIV_DATA_S stPrivData;
	CVI_U32 u32ModFd = MODFD(CVI_ID_ISP, ViPipe, 0);

	stPrivData.as32PrivData[0] = enState;

	s32Ret = CVI_MSG_SendSync(u32ModFd, MSG_CMD_ISP_SET_FMW_STATE, CVI_NULL,
		0, &stPrivData);

	if (s32Ret != CVI_SUCCESS) {
		ISP_LOG_ERR("%d\n", s32Ret);
	}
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
	CVI_S32 s32Ret = CVI_SUCCESS;
	CVI_U32 u32ModFd = MODFD(CVI_ID_ISP, ViPipe, 0);

	s32Ret = CVI_MSG_SendSync(u32ModFd, MSG_CMD_ISP_GET_FMW_STATE, CVI_NULL,
		0, CVI_NULL);

	*penState = (ISP_FMW_STATE_E) s32Ret;

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_SetModuleControl(VI_PIPE ViPipe, const ISP_MODULE_CTRL_U *punModCtrl)
{
	UNUSED(ViPipe);
	UNUSED(punModCtrl);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetModuleControl(VI_PIPE ViPipe, ISP_MODULE_CTRL_U *punModCtrl)
{
	UNUSED(ViPipe);
	UNUSED(punModCtrl);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetVDTimeOut(VI_PIPE ViPipe, ISP_VD_TYPE_E enIspVDType, CVI_U32 u32MilliSec)
{
	ISP_LOG_ASSERT(ViPipe >= 0 && ViPipe < VI_MAX_PIPE_NUM);

	CVI_S32 s32Ret = CVI_SUCCESS;
	MSG_PRIV_DATA_S stPrivData;
	CVI_U32 u32ModFd = MODFD2(CVI_ID_ISP, ViPipe, 0, 1);

	stPrivData.as32PrivData[0] = (CVI_S32) enIspVDType;
	stPrivData.as32PrivData[1] = u32MilliSec;

	s32Ret = CVI_MSG_SendSync(u32ModFd, MSG_CMD_ISP_GET_VD_TIMEOUT, NULL, 0, &stPrivData);

	if (s32Ret != CVI_SUCCESS) {
		ISP_LOG_ERR("%d\n", s32Ret);
	}

	return s32Ret;
}

CVI_S32 CVI_ISP_SetSmartInfo(VI_PIPE ViPipe, const ISP_SMART_INFO_S *pstSmartInfo, CVI_U8 TimeOut)
{

	ISP_LOG_ASSERT(ViPipe >= 0 && ViPipe < VI_MAX_PIPE_NUM);
	ISP_LOG_ASSERT(pstSmartInfo != CVI_NULL);

	CVI_S32 s32Ret = CVI_SUCCESS;
	MSG_PRIV_DATA_S stPrivData;
	CVI_U32 u32ModFd = MODFD(CVI_ID_ISP, ViPipe, 0);

	stPrivData.as32PrivData[0] = TimeOut;

	s32Ret = CVI_MSG_SendSync(u32ModFd, MSG_CMD_ISP_SET_SMART_INFO, (CVI_VOID *)pstSmartInfo,
		sizeof(ISP_SMART_INFO_S), &stPrivData);

	if (s32Ret != CVI_SUCCESS) {
		ISP_LOG_ERR("%d\n", s32Ret);
	}

	return s32Ret;
}

CVI_S32 CVI_ISP_SetBypassFrm(VI_PIPE ViPipe, CVI_U8 bypassNum)
{
	ISP_LOG_INFO("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}

	CVI_S32 s32Ret = CVI_SUCCESS;
	MSG_PRIV_DATA_S stPrivData;
	CVI_U32 u32ModFd = MODFD(CVI_ID_ISP, ViPipe, 0);

	stPrivData.as32PrivData[0] = bypassNum;

	s32Ret = CVI_MSG_SendSync(u32ModFd, MSG_CMD_ISP_SET_BYPASS_FRM, CVI_NULL,
		0, &stPrivData);

	if (s32Ret != CVI_SUCCESS) {
		ISP_LOG_ERR("%d\n", s32Ret);
	}

	return s32Ret;
}


CVI_S32 CVI_ISP_GetBypassFrm(VI_PIPE ViPipe, CVI_U8 *pbypassNum)
{
	CVI_S32 s32Ret = CVI_SUCCESS;
	MSG_PRIV_DATA_S stPrivData;
	CVI_U32 u32ModFd = MODFD(CVI_ID_ISP, ViPipe, 0);

	s32Ret = CVI_MSG_SendSync(u32ModFd, MSG_CMD_ISP_GET_BYPASS_FRM, NULL, 0, &stPrivData);

	if (s32Ret != CVI_SUCCESS) {
		ISP_LOG_ERR("%d\n", s32Ret);
	}

	*pbypassNum = stPrivData.as32PrivData[0];

	return s32Ret;
}

CVI_S32 CVI_ISP_GetIonInfo(CVI_S32 *ptotal, CVI_S32 *pused, CVI_S32 *pmfree, CVI_S32 *ppeak)
{
	CVI_S32 s32Ret = CVI_SUCCESS;
	MSG_PRIV_DATA_S stPrivData;
	CVI_U32 u32ModFd = MODFD(CVI_ID_ISP, 0, 0);
	CVI_S32 dummy;

	s32Ret = CVI_MSG_SendSync(u32ModFd, MSG_CMD_ISP_GET_ION_INFO, &dummy, sizeof(CVI_S32), &stPrivData);

	if (s32Ret != CVI_SUCCESS) {
		ISP_LOG_ERR("%d\n", s32Ret);
	}
	if (ptotal) {
		*ptotal = stPrivData.as32PrivData[0];
	}
	if (pused) {
		*pused = stPrivData.as32PrivData[1];
	}
	if (pmfree) {
		*pmfree = stPrivData.as32PrivData[2];
	}
	if (ppeak) {
		*ppeak = stPrivData.as32PrivData[3];
	}
	return s32Ret;
}

CVI_S32 CVI_ISP_SetBindAttr(VI_PIPE ViPipe, const ISP_BIND_ATTR_S *pstBindAttr)
{
	UNUSED(ViPipe);
	UNUSED(pstBindAttr);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_GetBindAttr(VI_PIPE ViPipe, ISP_BIND_ATTR_S *pstBindAttr)
{
	UNUSED(ViPipe);
	UNUSED(pstBindAttr);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_SensorRegCallBack(VI_PIPE ViPipe, ISP_SNS_ATTR_INFO_S *pstSnsAttrInfo,
						ISP_SENSOR_REGISTER_S *pstRegister)
{
	UNUSED(ViPipe);
	UNUSED(pstSnsAttrInfo);
	UNUSED(pstRegister);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_SensorUnRegCallBack(VI_PIPE ViPipe, SENSOR_ID SensorId)
{
	UNUSED(ViPipe);
	UNUSED(SensorId);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_SyncSensorCfg(VI_PIPE ViPipe)
{
	UNUSED(ViPipe);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_AELibRegCallBack(VI_PIPE ViPipe, ALG_LIB_S *pstAeLib, ISP_AE_REGISTER_S *pstRegister)
{
	UNUSED(ViPipe);
	UNUSED(pstAeLib);
	UNUSED(pstRegister);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_AWBLibRegCallBack(VI_PIPE ViPipe, ALG_LIB_S *pstAwbLib, ISP_AWB_REGISTER_S *pstRegister)
{
	UNUSED(ViPipe);
	UNUSED(pstAwbLib);
	UNUSED(pstRegister);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_AFLibRegCallBack(VI_PIPE ViPipe, ALG_LIB_S *pstAfLib, ISP_AF_REGISTER_S *pstRegister)
{
	UNUSED(ViPipe);
	UNUSED(pstAfLib);
	UNUSED(pstRegister);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_AELibUnRegCallBack(VI_PIPE ViPipe, ALG_LIB_S *pstAeLib)
{
	UNUSED(ViPipe);
	UNUSED(pstAeLib);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_AWBLibUnRegCallBack(VI_PIPE ViPipe, ALG_LIB_S *pstAwbLib)
{
	UNUSED(ViPipe);
	UNUSED(pstAwbLib);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_AFLibUnRegCallBack(VI_PIPE ViPipe, ALG_LIB_S *pstAfLib)
{
	UNUSED(ViPipe);
	UNUSED(pstAfLib);
	return CVI_SUCCESS;
}
#endif
