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
#include "isp_debug.h"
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
#include "isp_ipc_common.h"
#include "isp_ipc_server_cmd.h"
#include "3A_internal.h"

static CVI_BOOL g_isp_thread_run[VI_MAX_PIPE_NUM] = {CVI_FALSE};
static pthread_mutex_t g_isp_run_mutex = PTHREAD_MUTEX_INITIALIZER;
static CVI_S32 g_isp_thread_ref_count = 0;
static CVI_BOOL g_isp_thread_running = CVI_FALSE;

// AE/AWB Debug callback function
extern ISP_AE_DEBUG_FUNC_S aeAlgoInternalLibReg[VI_MAX_PIPE_NUM];
static ISP_AWB_DEBUG_FUNC_S awbAlgoInternalLibReg[VI_MAX_PIPE_NUM];

#ifdef ISP_RECEIVE_IPC_CMD
static CVI_S32 parse_isp_fifo_path_from_environment(char *fifo_path, CVI_U32 path_length)
{
	char *env = getenv(ENV_ISP_FIFO_IPC_NAME);

	if (env == NULL) {
		snprintf(fifo_path, path_length, DEFAULT_ISP_FIFO_IPC_FILENAME);
		return CVI_FAILURE;
	}

	snprintf(fifo_path, path_length, "%s", env);
	return CVI_SUCCESS;
}

static CVI_S32 initial_ipc_fifo(int *fifoFd, const char *fifo_path)
{
	if (access(fifo_path, F_OK) != 0)
		if (mkfifo(fifo_path, 0777) != 0) {
			ISP_LOG_ERR("Create ISP FIFO file fail\n");
			return CVI_FAILURE;
		}

	*fifoFd = open(fifo_path, O_RDWR);
	if (*fifoFd == -1) {
		ISP_LOG_ERR("Open ISP FIFO file fail\n");
		return CVI_FAILURE;
	}

	return CVI_SUCCESS;
}

static CVI_S32 release_ipc_fifo(const char *fifo_path)
{
	if (access(fifo_path, F_OK) == 0)
		if (unlink(fifo_path) != 0) {
			ISP_LOG_ERR("Remove ISP FIFO file fail\n");
			return CVI_FAILURE;
		}

	return CVI_SUCCESS;
}

static CVI_S32 handle_fifo_command(const char *command)
{
	size_t ae_log_location_len = strlen(SET_AE_LOG_LOCATION_CMD);
	size_t awb_log_location_len = strlen(SET_AWB_LOG_LOCATION_CMD);

	if (strcmp(TRIGGER_AE_LOG_CMD, command) == 0) {
		for (int pipeId = 0; pipeId < VI_MAX_PIPE_NUM; ++pipeId) {
			if (aeAlgoInternalLibReg[pipeId].pfn_ae_dumplog != NULL) {
				aeAlgoInternalLibReg[pipeId].pfn_ae_dumplog();
			}
		}
	} else if (strcmp(TRIGGER_AWB_LOG_CMD, command) == 0) {
		for (int pipeId = 0; pipeId < VI_MAX_PIPE_NUM; ++pipeId) {
			if (awbAlgoInternalLibReg[pipeId].pfn_awb_dumplog != NULL) {
				awbAlgoInternalLibReg[pipeId].pfn_awb_dumplog(pipeId);
			}
		}
	} else if (strncmp(SET_AE_LOG_LOCATION_CMD, command, ae_log_location_len) == 0) {
		for (CVI_U32 u32PipeID = 0; u32PipeID < VI_MAX_PIPE_NUM; ++u32PipeID) {
			if (aeAlgoInternalLibReg[u32PipeID].pfn_ae_dumplog != NULL) {
				aeAlgoInternalLibReg[u32PipeID].pfn_ae_setdumplogpath(command + ae_log_location_len);
			}
		}
	} else if (strncmp(SET_AWB_LOG_LOCATION_CMD, command, awb_log_location_len) == 0) {
		for (CVI_U32 u32PipeID = 0; u32PipeID < VI_MAX_PIPE_NUM; ++u32PipeID) {
			if (awbAlgoInternalLibReg[u32PipeID].pfn_awb_dumplog != NULL) {
				awbAlgoInternalLibReg[u32PipeID].pfn_awb_setdumplogpath(command + awb_log_location_len);
			}
		}
	}

	return CVI_SUCCESS;
}
#endif // ISP_RECEIVE_IPC_CMD

static VI_PIPE get_pipe_by_event_type(CVI_U32 event_type)
{
	VI_PIPE pipe = -1;

	switch (event_type) {
	case VI_EVENT_PRE0_SOF:
	case VI_EVENT_PRE1_SOF:
	case VI_EVENT_PRE2_SOF:
		pipe = event_type - VI_EVENT_PRE0_SOF;
		break;
	case VI_EVENT_PRE0_EOF:
	case VI_EVENT_PRE1_EOF:
	case VI_EVENT_PRE2_EOF:
		pipe = event_type - VI_EVENT_PRE0_EOF;
		break;
	case VI_EVENT_POST0_EOF:
	case VI_EVENT_POST1_EOF:
	case VI_EVENT_POST2_EOF:
		pipe = event_type - VI_EVENT_POST0_EOF;
		break;
	default:
		ISP_LOG_ERR("Unknown event type: %d\n", event_type);
		break;
	}
	return pipe;
}

CVI_S32 CVI_ISP_Run(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CHECK_DEV_VALUE(ViPipe);
	CVI_S32 ret = CVI_SUCCESS;
	CVI_S32 fd = -1;
	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);
	fd = pstIspCtx->ispDevFd;
	ISP_LOG_ASSERT(fd > 0);

	pthread_mutex_lock(&g_isp_run_mutex);
	if (g_isp_thread_run[ViPipe]) {
		ISP_LOG_WARNING("ISP pipe %d already running\n", ViPipe);
		pthread_mutex_unlock(&g_isp_run_mutex);
		return CVI_SUCCESS;
	}

	g_isp_thread_run[ViPipe] = CVI_TRUE;
	if (g_isp_thread_ref_count == 0) {
		g_isp_thread_running = CVI_TRUE;
	}

	g_isp_thread_ref_count++;
	ISP_LOG_DEBUG("ISP pipe %d start, ref_count=%d\n", ViPipe, g_isp_thread_ref_count);

	if (g_isp_thread_ref_count > 1) {
		ISP_LOG_DEBUG("ISP pipe %d joined\n", ViPipe);
		pthread_mutex_unlock(&g_isp_run_mutex);
		return CVI_SUCCESS;
	}
	pthread_mutex_unlock(&g_isp_run_mutex);

	fd_set efds, readfds;
	struct timeval tv;
	VI_PIPE tmpPipe = 0;

#ifdef ISP_RECEIVE_IPC_CMD
	int ipc_fifo_fd = 0;
	char fifo_path[128] = {'\0'};
	FILE *fFifo = NULL;

	parse_isp_fifo_path_from_environment(fifo_path, 128);

	if (initial_ipc_fifo(&ipc_fifo_fd, fifo_path) != CVI_SUCCESS)
		ISP_LOG_ERR("Enable ISP ipc fail\n");

	if (ipc_fifo_fd)
		fFifo = fdopen(ipc_fifo_fd, "r");
#endif // ISP_RECEIVE_IPC_CMD

	/* Timeout. */
	while (g_isp_thread_running) {
		int max_fd = fd;

		FD_ZERO(&efds);
		FD_ZERO(&readfds);
		FD_SET(fd, &efds);

#ifdef ISP_RECEIVE_IPC_CMD
		if (ipc_fifo_fd > 0) {
			FD_SET(ipc_fifo_fd, &readfds);
			max_fd = MAX(max_fd, ipc_fifo_fd);
		}
#endif // ISP_RECEIVE_IPC_CMD

		tv.tv_sec = 0;
		tv.tv_usec = 500 * 1000;
		ret = select(max_fd + 1, &readfds, NULL, &efds, &tv);
		if (ret == -1) {
			if (errno == EINTR)
				continue;
			continue;
		}
		if (ret == 0) {
			ISP_LOG_INFO("select timeout\n");
			continue;
		}

		if (FD_ISSET(fd, &efds)) {
			struct vi_ext_control ec1;
			struct vi_event ev;

			memset(&ec1, 0, sizeof(ec1));
			memset(&ev, 0, sizeof(ev));

			ec1.id = VI_IOCTL_DQEVENT;
			ec1.ptr = (void *)&ev;
			ec1.size = sizeof(struct vi_event);
			if (ioctl(fd, VI_IOC_G_CTRL, &ec1) < 0) {
				ISP_LOG_ERR("VI_IOC_G_CTRL NG, %s\n", strerror(errno));
				continue;
			}

			tmpPipe = get_pipe_by_event_type(ev.type);
			if (tmpPipe < 0 || tmpPipe >= VI_MAX_PIPE_NUM) {
				ISP_LOG_ERR("Invalid pipe from event type: %d\n", ev.type);
				continue;
			}

			pthread_mutex_lock(&g_isp_run_mutex);
			if (g_isp_thread_run[tmpPipe] == CVI_FALSE) {
				ISP_LOG_DEBUG("ISP pipe %d exit, skip event type: %d\n", tmpPipe, ev.type);
				pthread_mutex_unlock(&g_isp_run_mutex);
				continue;
			}

			switch (ev.type) {
			case VI_EVENT_PRE0_SOF:
			case VI_EVENT_PRE1_SOF:
			case VI_EVENT_PRE2_SOF:
				ISP_LOG_DEBUG("pipe %d sof+++,%d\n", tmpPipe, ev.frame_sequence);
				isp_mgr_pre_sof(tmpPipe, ev.frame_sequence);
				ISP_LOG_DEBUG("pipe %d sof---\n", tmpPipe);
				break;
			case VI_EVENT_PRE0_EOF:
			case VI_EVENT_PRE1_EOF:
			case VI_EVENT_PRE2_EOF:
				ISP_LOG_DEBUG("pipe %d eof+++,%d\n", tmpPipe, ev.frame_sequence);
				isp_mgr_pre_eof(tmpPipe, ev.frame_sequence);
				ISP_LOG_DEBUG("pipe %d be eof---\n", tmpPipe);
				break;
			case VI_EVENT_POST0_EOF:
			case VI_EVENT_POST1_EOF:
			case VI_EVENT_POST2_EOF:
				ISP_LOG_DEBUG("pipe %d post eof+++,%d\n", tmpPipe, ev.frame_sequence);
				isp_mgr_post_eof(tmpPipe, ev.frame_sequence);
				ISP_LOG_DEBUG("pipe %d post eof---\n", tmpPipe);
				break;
			default:
				ISP_LOG_ERR("Unknown event type: %d\n", ev.type);
				break;
			}
			pthread_mutex_unlock(&g_isp_run_mutex);
		}

#ifdef ISP_RECEIVE_IPC_CMD
		if (ipc_fifo_fd > 0)
			if (FD_ISSET(ipc_fifo_fd, &readfds)) {
				char szCmdCommand[128] = {'\0'};

				fscanf(fFifo, "%s", szCmdCommand);
				// printf("fifo ipc command : %s\n", szCmdCommand);

				handle_fifo_command(szCmdCommand);
			}
#endif // ISP_RECEIVE_IPC_CMD
	}
#ifdef ISP_RECEIVE_IPC_CMD
	if (fFifo)
		fclose(fFifo);

	release_ipc_fifo(fifo_path);
#endif // ISP_RECEIVE_IPC_CMD
	ISP_LOG_DEBUG("ISP thread exited by pipe %d\n", ViPipe);
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_Init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

#if ENABLE_ISP_IPC
	isp_ipc_server_cmd_init();
	isp_ipc_server_init();
#endif
	ret = isp_mgr_init(ViPipe);
	return ret;
}

CVI_S32 CVI_ISP_Exit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	pthread_mutex_lock(&g_isp_run_mutex);
	if (!g_isp_thread_run[ViPipe]) {
		ISP_LOG_WARNING("ISP pipe %d not running, skip exit\n", ViPipe);
		pthread_mutex_unlock(&g_isp_run_mutex);
		return CVI_SUCCESS;
	}
	g_isp_thread_run[ViPipe] = CVI_FALSE;
	g_isp_thread_ref_count--;
	ISP_LOG_DEBUG("ISP pipe %d exit, ref_count=%d\n", ViPipe, g_isp_thread_ref_count);
	if (g_isp_thread_ref_count <= 0) {
		g_isp_thread_running = CVI_FALSE;
		g_isp_thread_ref_count = 0;
		ISP_LOG_DEBUG("ISP pipe %d is last one, set thread exit flag\n", ViPipe);
	}
	pthread_mutex_unlock(&g_isp_run_mutex);
#if ENABLE_ISP_IPC
	isp_ipc_server_deinit();
#endif
	ret = isp_mgr_uninit(ViPipe);
	isp_mgr_buf_uninit(ViPipe);
	return ret;
}

extern CVI_S32 get_vi_fd(void);
extern CVI_S32 vi_is_closed(void);

CVI_S32 isp_control_set_fd_info(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	ISP_CTX_S *pstIspCtx = NULL;

	CVI_S32	fd = get_vi_fd();

	ISP_GET_CTX(ViPipe, pstIspCtx);

	pstIspCtx->ispDevFd = fd;

	if (vi_is_closed()) {
		ISP_LOG_ERR("Pipe(%d) state(0) incorrect\n", ViPipe);
		return -1;
	}

	return ret;
}
