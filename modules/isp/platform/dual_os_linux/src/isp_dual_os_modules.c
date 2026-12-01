/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_dual_os_modules.c
 * Description: List of ISP modules that run on the big core (CA53 Linux) in
 *              dual-OS mode. Add new entries here when offloading additional
 *              modules from the small core.
 *
 */

#include "isp_feature_ctrl.h"

/* NULL-terminated list of modules to be init/ctrl/uninit'd on the big core. */
const struct isp_module_ctrl *g_isp_dual_os_mods[] = {
	NULL,
};
