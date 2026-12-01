/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_cctrl_ctrl.h
 * Description:
 *
 */

#ifndef _ISP_CCTRL_CTRL_H_
#define _ISP_CCTRL_CTRL_H_

#include "cvi_comm_isp.h"
#include "isp_feature_ctrl.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

struct isp_cctrl_ctrl_runtime {
	CVI_BOOL preprocess_updated;
	CVI_BOOL process_updated;
	CVI_BOOL postprocess_updated;
	CVI_BOOL is_module_bypass;
};

struct isp_cctrl_ctrl_runtime  *_get_cctrl_ctrl_runtime(VI_PIPE ViPipe);
CVI_S32 isp_cctrl_ctrl_get_cctrl_attr(VI_PIPE ViPipe, const ISP_CCTRL_ATTR_S **pstCCtrlAttr);
CVI_S32 isp_cctrl_ctrl_set_cctrl_attr(VI_PIPE ViPipe, const ISP_CCTRL_ATTR_S *pstCCtrlAttr);

extern const struct isp_module_ctrl cctrl_mod;

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_CCTRL_CTRL_H_
