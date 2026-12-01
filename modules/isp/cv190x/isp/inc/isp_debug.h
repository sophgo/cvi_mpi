/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_debug.h
 * Description:
 *
 */

#ifndef _ISP_DEBUG_H_
#define _ISP_DEBUG_H_

#include <stdio.h>
#include "isp_comm_inc.h"

extern int g_isp_debug_level;
#define CLOG_TAG "isp"
#define CLOG_TAG_LEVEL g_isp_debug_level
#include "clog.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

typedef enum _ISP_DBG_MODE_E {
	ISP_DBG_MODE_OFF = 0,
	ISP_DBG_SET_LOG_TO_FILE = 0x01,
	ISP_DBG_SET_LOG_TO_TCP = 0x02,
	// ISP MW log debug = 0x040003 = 262147, error = 0x010003 = 65539
	ISP_DBG_SET_ISP_MW_LOG_LEVEL = 0x03,
	ISP_DBG_SET_AE_LOG_LEVEL = 0x04,
	ISP_DBG_SET_AWB_LOG_LEVEL = 0x05,
	ISP_DBG_SET_AF_LOG_LEVEL = 0x06,
	ISP_DBG_MODE_MAX,
} ISP_DBG_MODE_E;

void CVI_DEBUG_SetDebugLevel(int level);
CVI_S32 isp_dbg_dumpFrameRawInfoToFile(VI_PIPE ViPipe, FILE *fp);

void isp_dbg_init(void);
void isp_dbg_deinit(void);

void run_isp_dbg_mode(VI_PIPE ViPipe, CVI_U32 *debug_mode);
CVI_U32 isp_dbg_get_time_diff_us(const struct timeval *pre, const struct timeval *cur);

#define IGNORE_LOG_DEBUG
//#define IGNORE_LOG_INFO
//#define IGNORE_LOG_NOTICE
//#define IGNORE_LOG_WARNING
//#define IGNORE_LOG_ERR
//#define IGNORE_LOG_RAW

#define ISP_LOG_ASSERT(EXPR) CLOG_ASSERT(EXPR)

#ifndef IGNORE_LOG_ERR
#define ISP_LOG_ERR(...) clog_e(__VA_ARGS__)
#else
#define ISP_LOG_ERR(...)
#endif // IGNORE_LOG_ERR

#ifndef IGNORE_LOG_WARNING
#define ISP_LOG_WARNING(...) clog_w(__VA_ARGS__)
#else
#define ISP_LOG_WARNING(...)
#endif // IGNORE_LOG_WARNING

#ifndef IGNORE_LOG_NOTICE
#define ISP_LOG_NOTICE(...) clog_w(__VA_ARGS__)
#else
#define ISP_LOG_NOTICE(...)
#endif // IGNORE_LOG_NOTICE

#ifndef IGNORE_LOG_INFO
#define ISP_LOG_INFO(...) clog_i(__VA_ARGS__)
#else
#define ISP_LOG_INFO(...)
#endif // IGNORE_LOG_INFO

#ifndef IGNORE_LOG_DEBUG
#define ISP_LOG_DEBUG(...) clog_d(__VA_ARGS__)
#else
#define ISP_LOG_DEBUG(...)
#endif // IGNORE_LOG_DEBUG

#ifndef IGNORE_LOG_RAW
#define ISP_LOG_RAW(raw_level, ...) clog_raw(raw_level, __VA_ARGS__)
#else
#define ISP_LOG_RAW(raw_level, ...)
#endif // IGNORE_LOG_RAW

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif //_ISP_DEBUG_H_
