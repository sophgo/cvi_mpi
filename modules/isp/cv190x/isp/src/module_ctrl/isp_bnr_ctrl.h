/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_bnr_ctrl.h
 * Description:
 *
 */

#ifndef _ISP_BNR_CTRL_H_
#define _ISP_BNR_CTRL_H_

#include "cvi_comm_isp.h"
#include "isp_feature_ctrl.h"
#include "isp_algo_bnr.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

struct isp_bnr_ctrl_runtime {
	struct bnr_param_in bnr_param_in;
	struct bnr_param_out bnr_param_out;

	ISP_BNR_MANUAL_ATTR_S bnr_attr;
	ISP_BNR_FILTER_MANUAL_ATTR_S bnr_filter_attr;

	CVI_BOOL preprocess_updated;
	CVI_BOOL process_updated;
	CVI_BOOL postprocess_updated;
	CVI_BOOL is_module_bypass;
};

struct isp_bnr_ctrl_runtime *_get_bnr_ctrl_runtime(VI_PIPE ViPipe);
CVI_S32 isp_bnr_ctrl_get_bnr_attr(VI_PIPE ViPipe, const ISP_BNR_ATTR_S **pstBNRAttr);
CVI_S32 isp_bnr_ctrl_set_bnr_attr(VI_PIPE ViPipe, const ISP_BNR_ATTR_S *pstBNRAttr);
CVI_S32 isp_bnr_ctrl_get_bnr_filter_attr(VI_PIPE ViPipe, const ISP_BNR_FILTER_ATTR_S **pstBNRFilterAttr);
CVI_S32 isp_bnr_ctrl_set_bnr_filter_attr(VI_PIPE ViPipe, const ISP_BNR_FILTER_ATTR_S *pstBNRFilterAttr);

extern const struct isp_module_ctrl bnr_mod;

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_BNR_CTRL_H_
