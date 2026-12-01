/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_sts_ref.h
 * Description:
 *
 */

#ifndef _ISP_STS_REF_H_
#define _ISP_STS_REF_H_

#include "cvi_comm_isp.h"
#include "isp_defines.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

typedef struct _ISP_DCI_STATISTICS_S {
	CVI_U32 hist[DCI_HIST_BINS_NUM];
} ISP_DCI_STATISTICS_S;

typedef struct _ISP_DRC_STATISTICS_S {
	CVI_U32 hist[DRC_HIST_BINS_NUM];
} ISP_DRC_STATISTICS_S;

typedef struct _ISP_RLSC_STATISTICS_S {
	CVI_U32 hist_r[RLSC_HIST_BINS_NUM];
	CVI_U32 hist_g[RLSC_HIST_BINS_NUM];
	CVI_U32 hist_b[RLSC_HIST_BINS_NUM];
} ISP_RLSC_STATISTICS_S;

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_STS_REF_H_
