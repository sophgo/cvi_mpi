/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_algo_ldci.h
 * Description:
 *
 */

#ifndef _ISP_ALGO_LDCI_H_
#define _ISP_ALGO_LDCI_H_

#include "cvi_comm_isp.h"
#include "isp_defines.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define LDCI_LUMA_PROT_LUT_NUM (17)
#define LDCI_DIFF_GAIN_LUT_L_NUM (5)
#define LDCI_DIFF_GAIN_LUT_R_NUM (5)
#define LDCI_LUMA_GAIN_LUT_NUM (9)
#define FRAME_OUT_DEPTH (8)
#define FRAME_IN_MAXVAL ((1 << FRAME_OUT_DEPTH) - 1)

struct ldci_param_in {
	//ldci algo param
	CVI_BOOL LDCIEN;
	CVI_U16 ImgHSize;
	CVI_U16 ImgVSize;
	CVI_U8 BlockNumV;
	CVI_U8 BlockNumH;
	CVI_U8 AdaptiveGainMax;
	CVI_U8 AdaptiveGainMin;
	CVI_U8 FBCStr;
};

struct ldci_param_out {
	CVI_BOOL ldci_luma_prot_en;
	CVI_U8 ldci_luma_prot_lut[LDCI_LUMA_PROT_LUT_NUM];
	CVI_U8 ldci_diff_gain_lut_l[LDCI_DIFF_GAIN_LUT_L_NUM];
	CVI_U8 ldci_diff_gain_lut_r[LDCI_DIFF_GAIN_LUT_R_NUM];
	CVI_U8 ldci_luma_gain_lut[LDCI_LUMA_GAIN_LUT_NUM];
};

CVI_S32 isp_algo_ldci_init(void);
CVI_S32 isp_algo_ldci_uninit(void);

CVI_S32 isp_algo_ldci_main(
	struct ldci_param_in *in, struct ldci_param_out *out);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_ALGO_LDCI_H_
