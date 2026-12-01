/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_rgbgamma_ctrl.h
 * Description:
 *
 */

#ifndef _ISP_GAMMA_CTRL_H_
#define _ISP_GAMMA_CTRL_H_

#include "cvi_comm_isp.h"
#include "isp_feature_ctrl.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define MAX_GAMMA_LUT_VALUE			(1023)

/* Hardware LUT has 82 entries, piecewise mapping from the 256-point source:
 * Segment 1: lut[0..64]  covers input 0..2048 (step 32)
 * Segment 2: lut[65..80] covers input 2176..4096 (step 128)
 * Node 81 would be input 4224 and is unreachable.
 */
#define GAMMA_HW_LUT_NUM			(82)
#define GAMMA_SEG1_END_IDX			(64)

enum GAMMMA_ID {
	GAMMA_ID_MIN = 0,
	GAMMA_ID_DEFAULT_SDR = GAMMA_ID_MIN,
	GAMMA_ID_DEFAULT_WDR,
	GAMMA_ID_SRGB,
	GAMMA_ID_BYPASS,
	GAMMA_ID_MAX
};

struct isp_rgbgamma_ctrl_runtime {
	//struct gamma_param_in gamma_param_in;
	//struct gamma_param_out gamma_param_out;

	CVI_U16 au16RealGamma[GAMMA_NODE_NUM];

	CVI_BOOL preprocess_updated;
	CVI_BOOL process_updated;
	CVI_BOOL postprocess_updated;
	CVI_BOOL is_module_bypass;
};

struct isp_rgbgamma_ctrl_runtime *_get_rgbgamma_ctrl_runtime(VI_PIPE ViPipe);
CVI_S32 isp_rgbgamma_ctrl_get_gamma_attr(VI_PIPE ViPipe, const ISP_GAMMA_ATTR_S **pstGammaAttr);
/* lut must point to GAMMA_HW_LUT_NUM (82) entries; only built-in curve types are
 * supported. The copied values are final 10-bit hardware LUT values (no >> 2 needed).
 */
CVI_S32 isp_rgbgamma_ctrl_get_hw_lut_by_type(const ISP_GAMMA_CURVE_TYPE_E curveType, CVI_U16 *lut);
CVI_S32 isp_rgbgamma_ctrl_set_gamma_attr(VI_PIPE ViPipe, const ISP_GAMMA_ATTR_S *pstGammaAttr);
CVI_S32 isp_rgbgamma_ctrl_get_gamma_curve_by_type(VI_PIPE ViPipe, const ISP_GAMMA_CURVE_TYPE_E curveType,
	CVI_U16 *curve);
CVI_S32 isp_rgbgamma_ctrl_get_real_gamma_lut(VI_PIPE ViPipe, CVI_U16 **pu16GammaLut);

extern const struct isp_module_ctrl gamma_mod;

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_GAMMA_CTRL_H_
