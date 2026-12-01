/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_blc_ctrl.h
 * Description:
 *
 */

#ifndef _ISP_BLC_CTRL_H_
#define _ISP_BLC_CTRL_H_

#include "cvi_comm_isp.h"
#include "isp_feature_ctrl.h"
//#include "isp_algo_blc.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

struct blc_info {
	CVI_U16 OffsetR;
	CVI_U16 OffsetGr;
	CVI_U16 OffsetGb;
	CVI_U16 OffsetB;
	CVI_U16 OffsetR2;
	CVI_U16 OffsetGr2;
	CVI_U16 OffsetGb2;
	CVI_U16 OffsetB2;
	CVI_U16 DgainR;
	CVI_U16 DgainGr;
	CVI_U16 DgainGb;
	CVI_U16 DgainB;
	CVI_U16 NgainR;
	CVI_U16 NgainGr;
	CVI_U16 NgainGb;
	CVI_U16 NgainB;
};

struct isp_blc_attr {
	CVI_U16 OffsetR;
	CVI_U16 OffsetGr;
	CVI_U16 OffsetGb;
	CVI_U16 OffsetB;
	CVI_U16 OffsetR2;
	CVI_U16 OffsetGr2;
	CVI_U16 OffsetGb2;
	CVI_U16 OffsetB2;
	CVI_U16 DgainR;
	CVI_U16 DgainGr;
	CVI_U16 DgainGb;
	CVI_U16 DgainB;
	CVI_U16 NgainR;
	CVI_U16 NgainGr;
	CVI_U16 NgainGb;
	CVI_U16 NgainB;
};

struct isp_blc_ctrl_runtime {
	struct isp_blc_attr post_blc_attr[ISP_BLC_EXP_MAX];

	CVI_U8 lblc_comp_level;

	CVI_BOOL preprocess_updated;
	CVI_BOOL process_updated;
	CVI_BOOL postprocess_updated;
	CVI_BOOL is_module_bypass;
};

struct isp_blc_ctrl_runtime *_get_blc_ctrl_runtime(VI_PIPE ViPipe);
CVI_S32 isp_blc_ctrl_set_black_level_attr(VI_PIPE ViPipe, const ISP_BLACK_LEVEL_ATTR_S *pstBlackLevelAttr);
CVI_S32 isp_blc_ctrl_get_black_level_attr(VI_PIPE ViPipe, const ISP_BLACK_LEVEL_ATTR_S **pstBlackLevelAttr);
CVI_S32 isp_blc_ctrl_set_local_black_level_attr(VI_PIPE ViPipe, const ISP_LOCAL_BLACK_LEVEL_ATTR_S *pstLocalBlackLevelAttr);
CVI_S32 isp_blc_ctrl_get_local_black_level_attr(VI_PIPE ViPipe, const ISP_LOCAL_BLACK_LEVEL_ATTR_S **pstLocalBlackLevelAttr);
CVI_S32 isp_blc_ctrl_get_blc_info(VI_PIPE ViPipe, struct blc_info *info);

extern const struct isp_module_ctrl blc_mod;

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_BLC_CTRL_H_
