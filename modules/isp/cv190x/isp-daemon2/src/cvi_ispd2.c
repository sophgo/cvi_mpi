/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2022. All rights reserved.
 *
 * File Name: cvi_ispd2.c
 * Description:
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

#include "cvi_ispd2_local.h"
#include "cvi_ispd2_log.h"
#include "cvi_ispd2_telemetry.h"

#include "cvi_ispd2_event_server.h"
#include "cvi_ispd2_callback_funcs_apps.h"
#include "cvi_ispd2_callback_funcs_dump.h"

// -----------------------------------------------------------------------------
#define ENV_CONFIG_DEBUG_LEVEL				"ISPD2_CONFIG_LOG_LEVEL"

uint8_t				gu8ISPD2_LogExportLevel = LOG_NOTICE;
TISPDaemon2Info		gtObject = {0};

// -----------------------------------------------------------------------------
void CVI_ISPD2_InitialDaemonInfo(TISPDaemon2Info *ptObject)
{
	TISPDeviceInfo *ptDeviceInfo = &(ptObject->tDeviceInfo);
	TISPD2Session *ptDefaultSession = &(ptObject->stDefaultSession);

	ptObject->iListenFd = -1;
	ptObject->thDaemonThreadId = 0;
	ptObject->thDumpThreadId = 0;
	ptObject->bServiceThreadRunning = CVI_FALSE;
	ptObject->bDumpThreadRunning = CVI_FALSE;
	ptObject->u8ClientCount = 0;
	ptObject->uart_fd = -1;

	memset(ptObject->aptConnections, 0, sizeof(ptObject->aptConnections));
	pthread_mutex_init(&(ptObject->stDefaultLock), NULL);
	pthread_mutex_init(&(ptObject->stDumpLock), NULL);
	pthread_mutex_init(&(ptObject->stConnLock), NULL);

	CVI_ISPD2_Message_InitialHandler(&(ptObject->tHandlerInfo));

	ptDeviceInfo->s32VoDev = 0;
	ptDeviceInfo->bVPSSBindCtrl = CVI_FALSE;

	CVI_ISPD2_InitialSession(ptDefaultSession, CVI_NULL);
	ptDefaultSession->ptDaemonInfo = ptObject;
}

// -----------------------------------------------------------------------------
void CVI_ISPD2_ReleaseDaemonInfo(TISPDaemon2Info *ptObject)
{

	CVI_ISPD2_ReleaseSession(&(ptObject->stDefaultSession));

	CVI_ISPD2_Message_ReleaseHandler(&(ptObject->tHandlerInfo));

	pthread_mutex_destroy(&(ptObject->stConnLock));
	pthread_mutex_destroy(&(ptObject->stDumpLock));
	pthread_mutex_destroy(&(ptObject->stDefaultLock));
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_SetDefaultLogLevel(void)
{
	char *pszEnv = getenv(ENV_CONFIG_DEBUG_LEVEL);
	char *pszEnd = NULL;

	if (pszEnv == NULL) {
		return CVI_FAILURE;
	}

	long lLevel = strtol(pszEnv, &pszEnd, 10);

	if ((lLevel < LOG_EMERG) || (lLevel > LOG_DEBUG) || (pszEnv == pszEnd)) {
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Invalid log level");
		return CVI_FAILURE;
	}

	gu8ISPD2_LogExportLevel = (uint8_t)lLevel;

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
void isp_daemon2_init(unsigned int port)
{
	// process-wide SIGPIPE guard: a client vanishing mid-write must not take
	// down the whole daemon (socket write points additionally use
	// MSG_NOSIGNAL); runs before any socket write in every host entry
	signal(SIGPIPE, SIG_IGN);

	CVI_ISPD2_SetDefaultLogLevel();
	CVI_ISPD2_InitialDaemonInfo(&gtObject);
	if (CVI_ISPD2_ES_CreateService(&gtObject, port) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Create service fail, daemon2 not started");
		return;
	}

	CVI_ISPD2_ConfigMessageHandler(&(gtObject.tHandlerInfo));
	CVI_ISPD2_Dump_Init(&gtObject);
	CVI_ISPD2_ES_RunService(&gtObject);
}

// -----------------------------------------------------------------------------
void isp_daemon2_uninit(void)
{
	// Stop the uv/uart RPC dispatch thread before uninit telemetry: otherwise
	// an in-flight CVI_SetTelemetryAttr could race the main thread into a
	// concurrent stop/start (double join/close).
	CVI_ISPD2_ES_DestoryService(&gtObject);

	CVI_ISPD2_Telemetry_Uninit();

	CVI_ISPD2_ReleaseDaemonInfo(&gtObject);
}

// -----------------------------------------------------------------------------
void isp_daemon2_enable_device_bind_control(int enable)
{
	TISPDeviceInfo	*ptDeviceInfo = &(gtObject.tDeviceInfo);

	ptDeviceInfo->bVPSSBindCtrl = (enable) ? CVI_TRUE : CVI_FALSE;
}

// -----------------------------------------------------------------------------
