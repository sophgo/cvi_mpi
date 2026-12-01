/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_algo_bnr.h
 * Description:
 *
 */

#ifndef _ISP_ALGO_BNR_H_
#define _ISP_ALGO_BNR_H_

#include "cvi_comm_isp.h"
#include "isp_defines.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

struct bnr_param_in {
	ISP_VOID_PTR attr;
};

struct bnr_param_out {
	ISP_BNR_FILTER_MANUAL_ATTR_S attr;
};

CVI_S32 isp_algo_bnr_main(struct bnr_param_in *bnr_param_in, struct bnr_param_out *bnr_param_out);
CVI_S32 isp_algo_bnr_init(void);
CVI_S32 isp_algo_bnr_uninit(void);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_ALGO_BNR_H_
