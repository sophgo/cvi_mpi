/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_algo_presharpen.h
 * Description:
 *
 */

#ifndef _ISP_ALGO_PRESHARPEN_H_
#define _ISP_ALGO_PRESHARPEN_H_

#include "cvi_comm_isp.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

struct presharpen_param_in {
	CVI_U8 BlendThrLow;
	CVI_U8 BlendThrHigh;
	CVI_U8 BlendWgtLow;
	CVI_U8 BlendWgtHigh;
	CVI_U16 FlatThr;
	CVI_U16 EdgeThr;
	CVI_U8 ThinWgtFlat;
	CVI_U8 ThinWgtEdge;
	CVI_U16 FlatThrHLD;
	CVI_U16 EdgeThrHLD;
	CVI_U8 ThinWgtFlatHLD;
	CVI_U8 ThinWgtEdgeHLD;
	CVI_U8 FlatStr;
	CVI_U8 EdgeStr;
	CVI_U8 UshootLumThrLow;
	CVI_U8 UshootLumThrHigh;
	CVI_U8 UshootLumClampWgt;
	CVI_U8 UshootEngThrLow;
	CVI_U8 UshootEngThrHigh;
	CVI_U8 UshootEngClampWgt;
	CVI_U8 SatShtGainIn[EE_LUT_NODE];
	CVI_U8 SatShtGainOut[EE_LUT_NODE];
};

struct presharpen_param_out {
	CVI_S16 ConEngSlope;
	CVI_S16 ConEngSlopeHLD;
	CVI_S16 ExtBlendSlope;
	CVI_S16 FlatRegionSlope;
	CVI_S16 EdgeRegionSlope;
	CVI_S16 UshootLumSlope;
	CVI_S16 UshootEngSlope;
	CVI_S16 SatShtGainSlope[EE_LUT_NODE-1];
};

CVI_S32 isp_algo_presharpen_main(
	struct presharpen_param_in *presharpen_param_in, struct presharpen_param_out *presharpen_param_out);
CVI_S32 isp_algo_presharpen_init(void);
CVI_S32 isp_algo_presharpen_uninit(void);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_ALGO_PRESHARPEN_H_
