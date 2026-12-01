/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_feature_ctrl_platform.c
 * Description: AliOS platform - no TPU-based modules to register.
 *
 */

#include "isp_feature_ctrl.h"

void isp_feature_ctrl_platform_init(const struct isp_module_ctrl **mods)
{
	(void)mods;
}
