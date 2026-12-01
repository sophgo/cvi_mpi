/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_algo_tnr.h
 * Description:
 *
 */

#ifndef _ISP_ALGO_TNR_H_
#define _ISP_ALGO_TNR_H_

#include "cvi_comm_isp.h"
#include "cvi_comm_sns.h"
#include "isp_defines.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define TNR_MOTION_BLOCK_SIZE_REF_LUMA		(2048)
#define TNR_MOTION_BLOCK_SIZE_MOTION_TH		(128.0)
#define TNR_MOTION_BLOCK_SIZE_TOLERANCE		(2)
#define TNR_PATH_NUM 2
#define TNR_CHAN_NUM 3
#define TNR_DETAIL_RANK 8

struct tnr_param_in {
	//CVI_U32 rsv[32];
	ISP_U8_PTR L1PFTStr;
	ISP_U8_PTR L1PFTDamp;

	ISP_U8_PTR L2YDamp;
	ISP_U8_PTR L2YLut;
	ISP_U8_PTR L2UVDamp;
	ISP_U8_PTR L2UVLut;

};

struct tnr_param_out {
	CVI_U8 L1PFTS[TNR_FREQ_NUM];
	CVI_U8 L1PFTT[TNR_FREQ_NUM];
	CVI_U8 L1PFTM[TNR_FREQ_NUM];
	CVI_U8 L2YLutS[TNR_DETAIL_RANK];
	CVI_U8 L2YLutT[TNR_DETAIL_RANK];
	CVI_U8 L2YLutM[TNR_DETAIL_RANK];
	CVI_U8 L2UVLutS[TNR_DETAIL_RANK];
	CVI_U8 L2UVLutT[TNR_DETAIL_RANK];
	CVI_U8 L2UVLutM[TNR_DETAIL_RANK];
};

CVI_S32 isp_algo_tnr_main(struct tnr_param_in *tnr_param_in, struct tnr_param_out *tnr_param_out);
CVI_S32 isp_algo_tnr_init(void);
CVI_S32 isp_algo_tnr_uninit(void);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_ALGO_TNR_H_
