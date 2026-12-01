/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_algo_dci.h
 * Description:
 *
 */

#ifndef _ISP_ALGO_DCI_H_
#define _ISP_ALGO_DCI_H_

#include "cvi_comm_isp.h"
#include "isp_defines.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */


struct dci_param_in {
	ISP_U32_PTR pHist;
	ISP_U8_PTR curLut;
	ISP_U16_PTR preLut;
	ISP_DCI_CURVE_MODE_E mode;
	CVI_U16 speed;	/* 0 = switch immediately; 1..500 = IIR prev weight, larger = slower */
	CVI_U16 strength;
	CVI_U8 dehazeLight;
	CVI_U8 dehazeStrength;
	CVI_U8 dehazeLut[DCI_DEHAZE_LUT_NUM];
	CVI_BOOL bUpdateCurve;
};

struct dci_param_out {
	ISP_U8_PTR outLut;
};

CVI_S32 isp_algo_dci_init(void);
CVI_S32 isp_algo_dci_uninit(void);

CVI_S32 isp_algo_dci_main(
	struct dci_param_in *in, struct dci_param_out *out);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_ALGO_DCI_H_
