/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_tun_buf_ctrl.h
 * Description:
 *
 */

#ifndef _ISP_TUN_BUF_CTRL_H_
#define _ISP_TUN_BUF_CTRL_H_

#include "isp_comm_inc.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

struct isp_tun_buf_ctrl_runtime {
	CVI_U32 widx;
	CVI_U32 ridx;

	CVI_U64 post_addr;

	CVI_BOOL is_init;
};

#define GET_PRE_TUN_ADDR(ViPipe, module) \
	isp_tun_get_pre_##module##_tun(ViPipe, struct sop_vip_##module##config **)

#define GET_POST_TUN_ADDR(ViPipe, module) \
	isp_tun_get_post_##module##_tun(ViPipe, struct sop_vip_##module##config **)

CVI_S32 isp_tun_buf_ctrl_init(VI_PIPE ViPipe);
CVI_S32 isp_tun_buf_ctrl_uninit(VI_PIPE ViPipe);
CVI_S32 isp_tun_buf_ctrl_frame_done(VI_PIPE ViPipe);

struct sop_vip_isp_post_cfg *get_post_tuning_buf_addr(VI_PIPE ViPipe);
CVI_U32 get_tuning_buf_idx(VI_PIPE ViPipe);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_TUN_BUF_CTRL_H_
