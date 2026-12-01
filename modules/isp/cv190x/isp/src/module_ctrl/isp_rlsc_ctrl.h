/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_rlsc_ctrl.h
 * Description:
 *
 */

#ifndef _ISP_RLSC_CTRL_H_
#define _ISP_RLSC_CTRL_H_

#include "cvi_comm_isp.h"
#include "isp_feature_ctrl.h"
#include "isp_algo_rlsc.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

//enum RLSC_ID {
//	RLSC_ID_PRE0_FE_LE,
//	RLSC_ID_PRE0_FE_SE,
//	RLSC_ID_PRE1_FE_LE,
//	RLSC_ID_PRE1_FE_SE,
//	RLSC_ID_PRE_BE_LE,
//	RLSC_ID_PRE_BE_SE,
//	RSLC_ID_MAX
//};

struct isp_rlsc_ctrl_runtime {

	ISP_RADIAL_SHADING_MANUAL_ATTR_S rlsc_attr;
	ISP_RADIAL_SHADING_GAIN_LUT_ATTR_S rlsc_gain_attr;
	//struct cvi_vip_isp_lscr_config	rlsc_cfg;
	struct rlsc_param_in rlsc_param_in;
	struct rlsc_param_out rlsc_param_out;

	CVI_BOOL preprocess_updated;
	CVI_BOOL process_updated;
	CVI_BOOL postprocess_updated;
	CVI_BOOL is_module_bypass;
};

struct isp_rlsc_ctrl_runtime  *_get_rlsc_ctrl_runtime(VI_PIPE ViPipe);
CVI_S32 isp_rlsc_ctrl_get_radial_shading_attr(VI_PIPE ViPipe, const ISP_RADIAL_SHADING_ATTR_S **pstRLSCAttr);
CVI_S32 isp_rlsc_ctrl_set_radial_shading_attr(VI_PIPE ViPipe, const ISP_RADIAL_SHADING_ATTR_S *pstRLSCAttr);
CVI_S32 isp_rlsc_ctrl_get_radial_shading_gain_lut_attr(VI_PIPE ViPipe,
	const ISP_RADIAL_SHADING_GAIN_LUT_ATTR_S **pstRadialShadingGainLutAttr);
CVI_S32 isp_rlsc_ctrl_set_radial_shading_gain_lut_attr(VI_PIPE ViPipe,
	const ISP_RADIAL_SHADING_GAIN_LUT_ATTR_S *pstRadialShadingGainLutAttr);

extern const struct isp_module_ctrl rlsc_mod;

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_RLSC_CTRL_H_
