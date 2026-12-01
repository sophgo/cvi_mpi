/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_algo_dpc.h
 * Description:
 *
 */

#ifndef _ISP_ALGO_DPC_H_
#define _ISP_ALGO_DPC_H_

#include "cvi_comm_isp.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

struct dpc_param_in {
};

struct dpc_param_out {
};

CVI_S32 isp_algo_dpc_main(struct dpc_param_in *dpc_param_in, struct dpc_param_out *dpc_param_out);
CVI_S32 isp_algo_dpc_init(void);
CVI_S32 isp_algo_dpc_uninit(void);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_ALGO_DPC_H_
