/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_demosaic_ctrl.h
 * Description:
 *
 */

#ifndef _ISP_DEMOSAIC_CTRL_H_
#define _ISP_DEMOSAIC_CTRL_H_

#include "cvi_comm_isp.h"
#include "isp_feature_ctrl.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

struct isp_demosaic_ctrl_runtime {
	CVI_BOOL preprocess_updated;
	CVI_BOOL process_updated;
	CVI_BOOL postprocess_updated;
	CVI_BOOL is_module_bypass;
};

struct isp_demosaic_ctrl_runtime  *_get_demosaic_ctrl_runtime(VI_PIPE ViPipe);
CVI_S32 isp_demosaic_ctrl_get_demosaic_attr(VI_PIPE ViPipe,
	const ISP_DEMOSAIC_ATTR_S **pstDemosaicAttr);
CVI_S32 isp_demosaic_ctrl_set_demosaic_attr(VI_PIPE ViPipe,
	const ISP_DEMOSAIC_ATTR_S *pstDemosaicAttr);

extern const struct isp_module_ctrl demosaic_mod;

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_DEMOSAIC_CTRL_H_
