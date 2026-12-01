/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2022. All rights reserved.
 *
 * File Name: cvi_ispd2_local.h
 * Description:
 */

#ifndef _CVI_ISPD2_LOCAL_H_
#define _CVI_ISPD2_LOCAL_H_

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#include "cvi_type.h"
#include "cvi_ispd2.h"

#include "cvi_ispd2_define.h"
#include "cvi_ispd2_message.h"

#define MAX_CLIENTS							(10)

typedef struct tagISPDaemon2Info {
	int					iListenFd;
	pthread_t			thDaemonThreadId;
	pthread_t			thDumpThreadId;
	CVI_BOOL			bServiceThreadRunning;
	CVI_BOOL			bDumpThreadRunning;
	CVI_U8				u8ClientCount;
	TISPD2HandlerInfo	tHandlerInfo;
	TISPDeviceInfo		tDeviceInfo;
	TISPD2Session		stDefaultSession;
	CVI_S32				uart_fd;
	// guards stDefaultSession (writer: auto-adopt write-back, reader:
	// NewConnection seeding)
	pthread_mutex_t		stDefaultLock;
	// guards dump thread lifecycle (check-then-act on thDumpThreadId)
	pthread_mutex_t		stDumpLock;
	// guards the connection registry and u8ClientCount
	pthread_mutex_t		stConnLock;
	TISPDaemon2ConnectInfo	*aptConnections[MAX_CLIENTS];
} TISPDaemon2Info;

// -----------------------------------------------------------------------------
void CVI_ISPD2_ConfigMessageHandler(TISPD2HandlerInfo *ptHandlerInfo);

#endif // _CVI_ISPD2_LOCAL_H_
