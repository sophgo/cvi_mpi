/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_algo_drc.h
 * Description:
 *
 */

#ifndef _ISP_ALGO_DRC_H_
#define _ISP_ALGO_DRC_H_

#include "cvi_comm_isp.h"
#include "cvi_comm_sns.h"
#include "isp_defines.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

/*--- DRC LUT depth/cost flags (DRC_lite for phobos3) ---*/
#define DRC_YVBLD_DEPTH              4
#define DRC_SRCBLD_DEPTH             6
#define DRC_SRCBLD_LENGTHCOST_FLAG   1
#define DRC_TONECURVE_DEPTH          10
#define DRC_TONECURVE_LENGTHCOST_FLAG 1
#define DRC_OUTBLD_DEPTH             8
#define DRC_OUTBLD_LENGTHCOST_FLAG   1

/* Derived LUT max values */
#define DRC_YV_BLD_LUT_MIN           (0)
#define DRC_YV_BLD_LUT_MAX           ((1 << DRC_YVBLD_DEPTH) - 1)
#define DRC_INPUT_BLD_LUT_MIN        (0)
#define DRC_INPUT_BLD_LUT_MAX        ((1 << DRC_SRCBLD_DEPTH) - 1)
#define DRC_TONECURVE_LUT_MIN        (0)
#define DRC_TONECURVE_LUT_MAX        ((1 << DRC_TONECURVE_DEPTH) - 1)
#define DRC_OUTBLD_LUT_MIN           (0)
#define DRC_OUTBLD_LUT_MAX           ((1 << DRC_OUTBLD_DEPTH) - 1)

/* LUT num — DRC_CURVE_L/R_LUT_NUM and DRC_MAX_TMP_LUT_NUM are defined in cvi_comm_isp.h */
#define DRC_YV_BLD_LUT_NUM           (9)
#define DRC_INPUT_BLD_LUT_NUM        ((16 >> DRC_SRCBLD_LENGTHCOST_FLAG) + 1)

#define DRC_LUMA_PROT_LUT_NUM        (17)


struct drc_param_in {
	CVI_U8 UpdateLut;
	CVI_U16 SaturationLow;
	CVI_U16 SaturationHigh;
	CVI_U16 ContrastLow;
	CVI_U16 ContrastHigh;
	CVI_U16 AdaptiveRatio;
	CVI_U16 AdaptiveLowStr;
	CVI_U16 AdaptiveHighStr;
	CVI_U8 ColorSuppStr;
	CVI_BOOL AutoMode;
	CVI_U32 frame_idx;
	CVI_U8 Strength;
	CVI_U8 StrengthMin;
	CVI_U8 StrengthMax;
	ISP_VOID_PTR rlsc_g_hist;
};

struct drc_param_out {
	CVI_U8 reg_drc_sat_delta; // 0-255
	CVI_U8 reg_drc_yv_bld_lut[DRC_YV_BLD_LUT_NUM]; // 0-15 (4bit)
	CVI_U8 reg_drc_input_bld_lut[DRC_INPUT_BLD_LUT_NUM]; // 0-63 (6bit)
	CVI_U16 reg_drc_outbld_curve_l_lut[DRC_CURVE_L_LUT_NUM]; // 0-255 (8bit)
	CVI_U16 reg_drc_outbld_curve_r_lut[DRC_CURVE_R_LUT_NUM]; // 0-255 (8bit)
	CVI_U8 reg_drc_strength; // 0-255
};

CVI_S32 isp_algo_drc_main(
	struct drc_param_in *drc_param_in, struct drc_param_out *drc_param_out);
CVI_S32 isp_algo_drc_init(void);
CVI_S32 isp_algo_drc_uninit(void);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_ALGO_DRC_H_
