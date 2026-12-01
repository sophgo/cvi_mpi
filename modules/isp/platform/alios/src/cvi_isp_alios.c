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
#include <stdarg.h>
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

#include <sys/prctl.h>
#include "driver_vi.h"
#include <aos/kernel.h>

#define CVI_MW_TASK_PRIO (34)
#define SEM_WAIT_TIMEOUT_MS 100
#define CVI_EVENT_TIMEOUT_MS 10

static CVI_BOOL g_isp_thread_run[VI_MAX_PIPE_NUM] = {CVI_FALSE};
static pthread_mutex_t g_isp_run_mutex = PTHREAD_MUTEX_INITIALIZER;
static CVI_S32 g_isp_thread_ref_count = 0;
static CVI_BOOL g_isp_thread_running = CVI_FALSE;

static CVI_S32 get_isp_check_event(void)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = driver_vi_poll(POLL_TYPE_EVENT);
	if (ret < 0) {
		ISP_LOG_ERR("driver_vi_poll failed\n");
		return CVI_FAILURE;
	}

	return ret;
}

static CVI_S32 get_isp_de_event(struct vi_event *ev)
{
	struct vi_ext_control ec1;
	CVI_S32 ret = 0;

	memset(&ec1, 0, sizeof(ec1));
	ec1.id = VI_IOCTL_DQEVENT;
	ec1.ptr = ev;
	ec1.size = sizeof(struct vi_event);

	ret = driver_vi_ioctl(VI_IOC_G_CTRL, (unsigned long)&ec1);
	if (ret < 0) {
		ISP_LOG_ERR("VI_IOC_G_CTRL - %s NG, %s\n", __func__, strerror(errno));
	}

	return ret;
}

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

static CVI_S32 _ISP_Run(VI_PIPE ViPipe)
{
	ISP_LOG_INFO("+\n");
	CHECK_DEV_VALUE(ViPipe);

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

	VI_PIPE tmpPipe = 0;
	struct vi_event ev;

	while (g_isp_thread_running) {
		memset(&ev, 0, sizeof(ev));

		if (get_isp_check_event() < 0) {//queue empty
			ISP_LOG_INFO("get isp check event fail! usleep 50 ms!\n");
			usleep(50 * 1000);
			continue;
		}

		if (get_isp_de_event(&ev) < 0) {
			ISP_LOG_INFO("get isp de event fail! usleep 50 ms!\n");
			usleep(50 * 1000);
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
			ISP_LOG_DEBUG("pipe %d be eof+++,%d\n", tmpPipe, ev.frame_sequence);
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
	ISP_LOG_DEBUG("ISP thread exited by pipe %d\n", ViPipe);
	return CVI_SUCCESS;
}

static CVI_VOID *ISP_Thread(void *arg)
{
	CVI_S32 s32Ret = 0;
	VI_PIPE IspDev = (VI_PIPE)(uintptr_t)arg;
	char szThreadName[20];

	snprintf(szThreadName, sizeof(szThreadName), "ISP%d_RUN", IspDev);
	prctl(PR_SET_NAME, szThreadName, 0, 0, 0);

	ISP_LOG_DEBUG("ISP Dev %d running!\n", IspDev);
	s32Ret = _ISP_Run(IspDev);
	if (s32Ret != 0) {
		ISP_LOG_ERR("CVI_ISP_Run failed with %#x!\n", s32Ret);
	}

	return NULL;
}

CVI_S32 CVI_ISP_Run(VI_PIPE ViPipe)
{
	CVI_S32 s32Ret = 0;
	pthread_t thread_id;
	struct sched_param param;
	pthread_attr_t attr;

	param.sched_priority = CVI_MW_TASK_PRIO;
	pthread_attr_init(&attr);
	pthread_attr_setschedpolicy(&attr, SCHED_RR);
	pthread_attr_setschedparam(&attr, &param);
	pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
	pthread_attr_setstacksize(&attr, 8192);
	s32Ret = pthread_create(&thread_id, &attr, ISP_Thread, (void *)(uintptr_t)ViPipe);
	if (s32Ret != 0) {
		ISP_LOG_ERR("create isp running thread failed!, error: %d, %s\r\n",
								s32Ret, strerror(s32Ret));
		return CVI_FAILURE;
	}
	pthread_attr_destroy(&attr);
	pthread_detach(thread_id);
	return s32Ret;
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
	ret = isp_mgr_uninit(ViPipe);
	isp_mgr_buf_uninit(ViPipe);
	return ret;
}

CVI_S32 CVI_ISP_GetIonInfo(CVI_S32 *ptotal, CVI_S32 *pused, CVI_S32 *pmfree, CVI_S32 *ppeak)
{
	if (aos_get_mminfo(ptotal, pused, pmfree, ppeak) != 0) {
		return CVI_FAILURE;
	}
	return CVI_SUCCESS;
}

CVI_S32 isp_control_set_fd_info(VI_PIPE ViPipe)
{
	UNUSED(ViPipe);
	return CVI_SUCCESS;
}


/* ---------- DumpFrameRawInfoToBuffer (AliOS only) ---------- */

static CVI_S32 _snprintf_append(CVI_S32 *offset, CVI_U8 *buf, CVI_S32 buf_size,
				const char *fmt, ...)
{
	va_list args;
	CVI_S32 ret;

	va_start(args, fmt);
	ret = vsnprintf((char *)(buf + *offset), buf_size - *offset, fmt, args);
	va_end(args);
	if (ret <= 0) {
		ISP_LOG_ERR("snprintf fail\n");
		return CVI_FAILURE;
	}
	if (ret >= buf_size - *offset) {
		ISP_LOG_ERR("snprintf overflow\n");
		return CVI_FAILURE;
	}
	*offset += ret;
	return CVI_SUCCESS;
}

static CVI_S32 _dump_rawinfo_to_buf(VI_PIPE ViPipe, CVI_U8 *buf, CVI_S32 buf_size)
{
	ISP_EXP_INFO_S stExpInfo = {};
	ISP_WB_INFO_S stWBInfo = {};
	ISP_INNER_STATE_INFO_S stInnerStateInfo = {};
	ISP_MESH_SHADING_GAIN_LUT_ATTR_S stMLSC = {};
	ISP_DRC_ATTR_S stDrc = {};
	CVI_U16 *pu16GammaLut = NULL;
	CVI_S32 offset = 0;

	if (CVI_ISP_QueryExposureInfo(ViPipe, &stExpInfo) != CVI_SUCCESS)
		return CVI_FAILURE;
	if (CVI_ISP_QueryWBInfo(ViPipe, &stWBInfo) != CVI_SUCCESS)
		return CVI_FAILURE;
	if (CVI_ISP_QueryInnerStateInfo(ViPipe, &stInnerStateInfo) != CVI_SUCCESS)
		return CVI_FAILURE;
	if (isp_rgbgamma_ctrl_get_real_gamma_lut(ViPipe, &pu16GammaLut) != CVI_SUCCESS)
		return CVI_FAILURE;
	if (CVI_ISP_GetMeshShadingGainLutAttr(ViPipe, &stMLSC) != CVI_SUCCESS)
		return CVI_FAILURE;
	if (CVI_ISP_GetDRCAttr(ViPipe, &stDrc) != CVI_SUCCESS)
		return CVI_FAILURE;

	_snprintf_append(&offset, buf, buf_size, "ISO = %u\n", stExpInfo.u32ISO);
	_snprintf_append(&offset, buf, buf_size, "Light Value = %.2f\n", stExpInfo.fLightValue);
	_snprintf_append(&offset, buf, buf_size, "Color Temp. = %u\n", stWBInfo.u16ColorTemp);
	_snprintf_append(&offset, buf, buf_size, "ISP DGain = %u\n", stExpInfo.u32ISPDGain);
	_snprintf_append(&offset, buf, buf_size, "Exposure Time = %u\n", stExpInfo.u32ExpTime);
	_snprintf_append(&offset, buf, buf_size, "Long Exposure = %u\n", stExpInfo.u32LongExpTime);
	_snprintf_append(&offset, buf, buf_size, "Short Exposure = %u\n", stExpInfo.u32ShortExpTime);
	_snprintf_append(&offset, buf, buf_size, "Exposure Ratio = %u\n", stExpInfo.u32WDRExpRatio);
	_snprintf_append(&offset, buf, buf_size, "Exposure AGain = %u\n", stExpInfo.u32AGain);
	_snprintf_append(&offset, buf, buf_size, "Exposure DGain = %u\n", stExpInfo.u32DGain);
	_snprintf_append(&offset, buf, buf_size, "Exposure AGainSF = %u\n", stExpInfo.u32AGainSF);
	_snprintf_append(&offset, buf, buf_size, "Exposure DGainSF = %u\n", stExpInfo.u32DGainSF);
	_snprintf_append(&offset, buf, buf_size, "Exposure ISPDGainSF = %u\n", stExpInfo.u32ISPDGainSF);
	_snprintf_append(&offset, buf, buf_size, "Exposure ISOSF = %u\n", stExpInfo.u32ISOSF);
	_snprintf_append(&offset, buf, buf_size, "reg_wbg_rgain = %u\n", stWBInfo.u16Rgain);
	_snprintf_append(&offset, buf, buf_size, "reg_wbg_bgain = %u\n", stWBInfo.u16Bgain);
	_snprintf_append(&offset, buf, buf_size, "reg_wbg_grgain = %u\n", stWBInfo.u16Grgain);
	_snprintf_append(&offset, buf, buf_size, "reg_wbg_gbgain = %u\n", stWBInfo.u16Gbgain);

	_snprintf_append(&offset, buf, buf_size, "reg_ccm_00 = %d\n", (CVI_S16)stInnerStateInfo.ccm[0]);
	_snprintf_append(&offset, buf, buf_size, "reg_ccm_01 = %d\n", (CVI_S16)stInnerStateInfo.ccm[1]);
	_snprintf_append(&offset, buf, buf_size, "reg_ccm_02 = %d\n", (CVI_S16)stInnerStateInfo.ccm[2]);
	_snprintf_append(&offset, buf, buf_size, "reg_ccm_10 = %d\n", (CVI_S16)stInnerStateInfo.ccm[3]);
	_snprintf_append(&offset, buf, buf_size, "reg_ccm_11 = %d\n", (CVI_S16)stInnerStateInfo.ccm[4]);
	_snprintf_append(&offset, buf, buf_size, "reg_ccm_12 = %d\n", (CVI_S16)stInnerStateInfo.ccm[5]);
	_snprintf_append(&offset, buf, buf_size, "reg_ccm_20 = %d\n", (CVI_S16)stInnerStateInfo.ccm[6]);
	_snprintf_append(&offset, buf, buf_size, "reg_ccm_21 = %d\n", (CVI_S16)stInnerStateInfo.ccm[7]);
	_snprintf_append(&offset, buf, buf_size, "reg_ccm_22 = %d\n", (CVI_S16)stInnerStateInfo.ccm[8]);

	_snprintf_append(&offset, buf, buf_size, "reg_blc_offset_r = %u\n", stInnerStateInfo.blcOffsetR);
	_snprintf_append(&offset, buf, buf_size, "reg_blc_offset_gr = %u\n", stInnerStateInfo.blcOffsetGr);
	_snprintf_append(&offset, buf, buf_size, "reg_blc_offset_gb = %u\n", stInnerStateInfo.blcOffsetGb);
	_snprintf_append(&offset, buf, buf_size, "reg_blc_offset_b = %u\n", stInnerStateInfo.blcOffsetB);
	_snprintf_append(&offset, buf, buf_size, "reg_blc_dgain_r = %u\n", stInnerStateInfo.blcDgainR);
	_snprintf_append(&offset, buf, buf_size, "reg_blc_dgain_gr = %u\n", stInnerStateInfo.blcDgainGr);
	_snprintf_append(&offset, buf, buf_size, "reg_blc_dgain_gb = %u\n", stInnerStateInfo.blcDgainGb);
	_snprintf_append(&offset, buf, buf_size, "reg_blc_dgain_b = %u\n", stInnerStateInfo.blcDgainB);

	if (pu16GammaLut) {
		CVI_U32 i;

		_snprintf_append(&offset, buf, buf_size, "gamma =");
		for (i = 0; i < GAMMA_NODE_NUM; ++i) {
			if ((i % 32) == 0) {
				_snprintf_append(&offset, buf, buf_size, "\n");
			}
			_snprintf_append(&offset, buf, buf_size, "%d, ", pu16GammaLut[i]);
		}
		_snprintf_append(&offset, buf, buf_size, "\n");
	}

	if (stMLSC.Size > 0) {
		CVI_U32 idx;
		CVI_U32 i;

		idx = stMLSC.Size - 1;
		_snprintf_append(&offset, buf, buf_size, "lsc_r_gain =");
		for (i = 0; i < CVI_ISP_LSC_GRID_POINTS; ++i) {
			if ((i % 32) == 0) {
				_snprintf_append(&offset, buf, buf_size, "\n");
			}
			_snprintf_append(&offset, buf, buf_size, "%d, ", stMLSC.LscGainLut[idx].RGain[i]);
		}
		_snprintf_append(&offset, buf, buf_size, "\n");
		_snprintf_append(&offset, buf, buf_size, "lsc_g_gain =");
		for (i = 0; i < CVI_ISP_LSC_GRID_POINTS; ++i) {
			if ((i % 32) == 0) {
				_snprintf_append(&offset, buf, buf_size, "\n");
			}
			_snprintf_append(&offset, buf, buf_size, "%d, ", stMLSC.LscGainLut[idx].GGain[i]);
		}
		_snprintf_append(&offset, buf, buf_size, "\n");
		_snprintf_append(&offset, buf, buf_size, "lsc_b_gain =");
		for (i = 0; i < CVI_ISP_LSC_GRID_POINTS; ++i) {
			if ((i % 32) == 0) {
				_snprintf_append(&offset, buf, buf_size, "\n");
			}
			_snprintf_append(&offset, buf, buf_size, "%d, ", stMLSC.LscGainLut[idx].BGain[i]);
		}
		_snprintf_append(&offset, buf, buf_size, "\n");
	}

	return CVI_SUCCESS;
}


CVI_S32 CVI_ISP_DumpFrameRawInfoToBuffer(VI_PIPE ViPipe, CVI_U8 *buf, CVI_S32 buf_size)
{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}
	if (buf == CVI_NULL)
		return CVI_FAILURE;

	return _dump_rawinfo_to_buf(ViPipe, buf, buf_size);
}
