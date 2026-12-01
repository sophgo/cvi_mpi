/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_main_local.h
 * Description:
 */

#ifndef _ISP_MAIN_LOCAL_H_
#define _ISP_MAIN_LOCAL_H_

#include <pthread.h>
#include "cvi_comm_isp.h"
#include "isp_main.h"
#include "isp_comm_inc.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define MAX_TUNING_BUF_NUM      (2)
#define ISP_TUNING_BUF_NULL		(-2)

// TODO@CF remove this if marco for wdr ready
#define IS_2to1_WDR_MODE(mode)	(\
		(WDR_MODE_2To1_FRAME == (mode))\
		|| (WDR_MODE_2To1_FRAME_FULL_RATE == (mode))\
		|| (WDR_MODE_2To1_LINE == (mode))\
		|| (WDR_MODE_QUDRA == (mode))\
		)

typedef enum _WDR_TYPE_E {
	WDR_TYPE_NONE = 0x0,
	WDR_TYPE_TWO_2_ONE = 0x1,
	WDR_TYPE_MAX,
} WDR_TYPE_E;

typedef struct _ISP_LIB_INFO_S {
	CVI_U32 used;
	ALG_LIB_S libInfo;
	union {
		ISP_AE_EXP_FUNC_S aeFunc;
		ISP_AWB_EXP_FUNC_S awbFunc;
		ISP_AF_EXP_FUNC_S afFunc;
	} algoFunc;
} ISP_LIB_INFO_S;

typedef struct _ISP_SENSOR_IMAGE_MODE_S {
	CVI_U16 u16Width;
	CVI_U16 u16Height;
	CVI_FLOAT f32Fps;
	CVI_U8 u8SnsMode;
} ISP_SENSOR_IMAGE_MODE_S;

typedef struct _ISP_CTX_S {
	/* 1. ctrl param */
	CVI_BOOL bSnsReg;
	CVI_U32 ispDevFd;
	RECT_S stSysRect;
	CVI_BOOL bIspRun;
	CVI_BOOL bWDRSwitchFinish;
	ISP_CTRL_PARAM_S ispProcCtrl;
	enum ISP_SCENE_INFO scene;
	enum VI_EVENT enPreViEvent;

	/* 2. algorithm ctrl param */
	CVI_U32 frameCnt;
	CVI_BOOL wdrLinearMode;
	WDR_MODE_E u8SnsWDRMode;
	ISP_BAYER_FORMAT_E enBayer;

	ISP_AE_RESULT_S stAeResult;
	ISP_AWB_RESULT_S stAwbResult;

	/* 3. 3a register info */
	ISP_BIND_ATTR_S stBindAttr;
	int activeLibIdx[AAA_TYPE_MAX];

	ISP_SENSOR_IMAGE_MODE_S stSnsImageMode;

	ISP_FRAME_INFO_S frameInfo;
	ISP_STATISTICS_CFG_S stsCfgInfo;
	ISP_STITCH_ATTR_S stStitchAttr;

	pthread_mutex_t ispEventLock;
	pthread_cond_t ispEventCond[ISP_VD_MAX];

} ISP_CTX_S;

extern ISP_CTX_S *g_astIspCtx[VI_MAX_PIPE_NUM];
extern CVI_S32 isp_mgr_buf_init(VI_PIPE ViPipe, CVI_U64 u64PhyAddr);

#define ISP_GET_CTX(dev, pstIspCtx) ({    \
	if (g_astIspCtx[dev] == CVI_NULL) {   \
		isp_mgr_buf_init(dev, 0);         \
	}                                     \
	pstIspCtx = g_astIspCtx[dev];         \
})

#define IS_MULTI_CAM() ((g_astIspCtx[0] != CVI_NULL) && (g_astIspCtx[1] != CVI_NULL))

typedef enum _ISP_BLC_EXP_TYPE_E {
	ISP_BLC_EXP_LE,
	ISP_BLC_EXP_SE,
	ISP_BLC_EXP_MAX
} ISP_BLC_EXP_TYPE_E;

// isp digital gain: 32bit (1024=1X)
// blc gain: 16 bit (1024=1X)
#define ISP_DGAIN_UNIT	(1024)
#define APPLY_ISP_DGAIN(gain, dgain) ({\
	CVI_U32 total_gain = ((CVI_U32) gain * (CVI_U32) dgain) / ISP_DGAIN_UNIT;\
	total_gain = MIN(total_gain, 32767);\
})

/*isp_3a.c*/
CVI_S32 isp_3aLib_find(VI_PIPE ViPipe, const ALG_LIB_S *pstAeLib, AAA_LIB_TYPE_E type);
CVI_S32 isp_3aLib_reg(VI_PIPE ViPipe, ALG_LIB_S *pstAeLib, void *pstRegister, AAA_LIB_TYPE_E type);
CVI_S32 isp_3aLib_unreg(VI_PIPE ViPipe, ALG_LIB_S *pstLib, AAA_LIB_TYPE_E type);
CVI_S32 isp_3aLib_get(VI_PIPE ViPipe, ALG_LIB_S *pstAlgoLib, AAA_LIB_TYPE_E type);
CVI_S32 isp_3aLib_init(VI_PIPE ViPipe, AAA_LIB_TYPE_E type);
CVI_S32 isp_3aLib_run(VI_PIPE ViPipe, AAA_LIB_TYPE_E type);
CVI_S32 isp_3aLib_exit(VI_PIPE ViPipe, AAA_LIB_TYPE_E type);
CVI_S32 isp_3a_frameCnt_set(VI_PIPE ViPipe, CVI_U32 frameCnt);

CVI_S32 isp_run(VI_PIPE ViPipe);

/*isp_sensor.c*/
CVI_S32 isp_sensor_register(CVI_S32 ViPipe, ISP_SNS_ATTR_INFO_S *pstSnsAttrInfo, ISP_SENSOR_REGISTER_S *pstRegister);
CVI_S32 isp_sensor_unRegister(CVI_S32 ViPipe);
CVI_S32 isp_sensor_init(CVI_S32 ViPipe);
CVI_S32 isp_sensor_exit(CVI_S32 ViPipe);
CVI_S32 isp_sensor_setWdrMode(CVI_S32 ViPipe, WDR_MODE_E wdrMode);
CVI_S32 isp_sensor_switchMode(CVI_S32 ViPipe);
CVI_S32 isp_sns_info_init(VI_PIPE ViPipe);
CVI_S32 isp_sensor_default_get(VI_PIPE ViPipe, ISP_CMOS_DEFAULT_S **ppstSnsDft);
CVI_S32 isp_sensor_get_crop_info(CVI_S32 ViPipe, ISP_SNS_SYNC_INFO_S *snsCropInfo);

/*isp_flow_ctrl.c*/
CVI_S32 isp_flow_event_siganl(VI_PIPE ViPipe, ISP_VD_TYPE_E eventType);

// implement in sys/src/cvi_base.c
extern int open_device(const char *dev_name, CVI_S32 *fd);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_MAIN_LOCAL_H_
