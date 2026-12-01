/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_ioctl.h
 * Description:
 *
 */

#ifndef _ISP_IOCTL_H_
#define _ISP_IOCTL_H_

#include "isp_defines.h"
#include "isp_main_local.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

int isp_ioctl_set_ptr(int pipe, uint32_t id, void *ptr, uint32_t size);
int isp_ioctl_set_value(int pipe, uint32_t id, uint32_t val, uint32_t *out_val);

int isp_ioctl_get_ptr(int pipe, uint32_t id, void *ptr, uint32_t size);
int isp_ioctl_get_value(int pipe, uint32_t id, uint32_t val, uint32_t *out_val);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_IOCTL_H_
