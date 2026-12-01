/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_tnr_ctrl.h
 * Description:
 *
 */

#ifndef _ISP_TNR_CTRL_H_
#define _ISP_TNR_CTRL_H_

#include "cvi_comm_isp.h"
#include "isp_feature_ctrl.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

struct isp_tnr_ctrl_runtime {
	ISP_TNR_MD_MANUAL_ATTR_S tnr_md_attr;
	ISP_TNR_NR_MANUAL_ATTR_S tnr_nr_attr;

	CVI_BOOL preprocess_updated;
	CVI_BOOL process_updated;
	CVI_BOOL postprocess_updated;
	CVI_BOOL is_module_bypass;
};

struct isp_tnr_ctrl_runtime *_get_tnr_ctrl_runtime(VI_PIPE ViPipe);
CVI_S32 isp_tnr_ctrl_get_tnr_attr(VI_PIPE ViPipe, const ISP_TNR_ATTR_S **pstTNRAttr);
CVI_S32 isp_tnr_ctrl_get_tnr_md_attr(VI_PIPE ViPipe, const ISP_TNR_MD_ATTR_S **pstTNRMDAttr);
CVI_S32 isp_tnr_ctrl_get_tnr_nr_attr(VI_PIPE ViPipe, const ISP_TNR_NR_ATTR_S **pstTNRNRAttr);

CVI_S32 isp_tnr_ctrl_set_tnr_attr(VI_PIPE ViPipe, const ISP_TNR_ATTR_S *pstTNRAttr);
CVI_S32 isp_tnr_ctrl_set_tnr_md_attr(VI_PIPE ViPipe, const ISP_TNR_MD_ATTR_S *pstTNRMDAttr);
CVI_S32 isp_tnr_ctrl_set_tnr_nr_attr(VI_PIPE ViPipe, const ISP_TNR_NR_ATTR_S *pstTNRNRAttr);

extern const struct isp_module_ctrl tnr_mod;

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif	// _ISP_TNR_CTRL_H_
