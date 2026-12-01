/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_algo_rlsc.h
 * Description:
 *
 */

#ifndef _ISP_ALGO_RLSC_H_
#define _ISP_ALGO_RLSC_H_

#include "cvi_type.h"
#include "cvi_comm_isp.h"
#include "isp_defines.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

struct rlsc_param_in {
	CVI_U16 radius_str;
	CVI_U16 window_size;

	ISP_U16_PTR rlsc_lut_g;
};

struct rlsc_param_out {
	ISP_U16_PTR rlsc_lut_g;
};

CVI_S32 isp_algo_rlsc_main(struct rlsc_param_in *rlsc_param_in, struct rlsc_param_out *rlsc_param_out);
CVI_S32 isp_algo_rlsc_init(void);
CVI_S32 isp_algo_rlsc_uninit(void);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_ALGO_RLSC_H_
