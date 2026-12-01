/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_mgr_buf.h
 * Description:
 *
 */

#ifndef _ISP_MGR_BUF_H_
#define _ISP_MGR_BUF_H_

#include "isp_defines.h"
#include "cvi_comm_isp.h"

#include "isp_mlsc_ctrl.h"
#include "isp_rlsc_ctrl.h"
#include "isp_dpc_ctrl.h"
#include "isp_demosaic_ctrl.h"
#include "isp_drc_ctrl.h"
#include "isp_rgbgamma_ctrl.h"
#include "isp_ldci_ctrl.h"
#include "isp_dci_ctrl.h"
#include "isp_tnr_ctrl.h"
#include "isp_bnr_ctrl.h"
#include "isp_presharpen_ctrl.h"
#include "isp_sharpen_ctrl.h"
#include "isp_blc_ctrl.h"
#include "isp_ca_ctrl.h"
#include "isp_csc_ctrl.h"
#include "isp_crosstalk_ctrl.h"
#include "isp_ca2_ctrl.h"
#include "isp_wb_ctrl.h"
#include "isp_mono_ctrl.h"
#include "isp_ccm_ctrl.h"
#include "isp_cnr_ctrl.h"
#include "isp_ycontrast_ctrl.h"
#include "isp_cctrl_ctrl.h"
#include "isp_cadj_ctrl.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

struct isp_mlsc_shared_buffer {
	ISP_MESH_SHADING_ATTR_S mlsc;
	ISP_MESH_SHADING_GAIN_LUT_ATTR_S mlscLUT;
};

struct isp_rlsc_shared_buffer {
	ISP_RADIAL_SHADING_ATTR_S rlsc;
	ISP_RADIAL_SHADING_GAIN_LUT_ATTR_S rlscLUT;
};

struct isp_dpc_shared_buffer {
	ISP_DP_DYNAMIC_ATTR_S stDPCDynamicAttr;
};

struct isp_demosaic_shared_buffer {
	ISP_DEMOSAIC_ATTR_S stDemosaicAttr;
};

struct isp_drc_shared_buffer {
	ISP_DRC_ATTR_S stDRCAttr;
};

struct isp_rgbgamma_shared_buffer {
	ISP_GAMMA_ATTR_S stGammaAttr;
};

struct isp_ldci_shared_buffer {
	ISP_LDCI_ATTR_S stLdciAttr;
};

struct isp_dci_shared_buffer {
	ISP_DCI_ATTR_S stDciAttr;
	ISP_DCI_AUTO_GAMMA_ATTR_S stAutoGammaAttr;
};

struct isp_bnr_shared_buffer {
	ISP_BNR_ATTR_S stBNRAttr;
	ISP_BNR_FILTER_ATTR_S stBNRFilterAttr;
};

struct isp_presharpen_shared_buffer {
	ISP_PRESHARPEN_ATTR_S stPreSharpenAttr;
	ISP_PRESHARPEN_EDGE_EXT_ATTR_S stEdgeExtAttr;
	ISP_PRESHARPEN_REFINE_ATTR_S stRefineAttr;
};

struct isp_sharpen_shared_buffer {
	ISP_SHARPEN_ATTR_S stSharpenAttr;
};

struct isp_blc_shared_buffer {
	ISP_BLACK_LEVEL_ATTR_S stBlackLevelAttr;
	ISP_LOCAL_BLACK_LEVEL_ATTR_S stLOCALBLACKLEVELAttr;
};

struct isp_ca_shared_buffer {
	ISP_CA_ATTR_S stCAAttr;
};

typedef enum _ISP_3A_SHARED_ATTR_LIST_E {
	AE_EXP_ATTR,
	AE_EXP_INFO_ATTR,
	AE_WDR_EXP_ATTR,
	AE_ROUTE_ATTR,
	AE_ROUTE_EX_ATTR,
	AE_SMART_EXP_ATTR,
	AE_STATISTICS_CFG_ATTR,
	AE_ROUTE_SF_ATTR,
	AE_ROUTE_SF_EX_ATTR,
	AE_IRIS_ATTR,
	AE_DCIRIS_ATTR,
	AE_FLICKER_DETECT_ATTR,
	AE_PARAM_UPDATE_FLAG,

	AWB_INFO_ATTR,
	AWB_ATTR,
	AWB_EX_ATTR,
	AWB_CALIB_ATTR,
	AWB_CALIB_EX_ATTR,
	AWB_PARAM_UPDATE_FLAG,

	AF_INFO_ATTR,
	AF_FOCUS_ATTR,
	AF_STATISTICS_CFG_ATTR,
	AF_VCM_ATTR,
	AF_ZONE_FOCUS_ATTR,
	AF_PARAM_UPDATE_FLAG,

	ISP_3A_SHARED_ATTR_MAX
} ISP_3A_SHARED_ATTR_LIST_E;

struct isp_3a_shared_buffer {
	// AE
	ISP_EXPOSURE_ATTR_S stExpAttr ISP_CACHE_ALIGNED;
	ISP_EXP_INFO_S stExpInfo ISP_CACHE_ALIGNED;
	ISP_WDR_EXPOSURE_ATTR_S stWDRExpAttr ISP_CACHE_ALIGNED;
	ISP_AE_ROUTE_S stAERouteAttr ISP_CACHE_ALIGNED;
	ISP_AE_ROUTE_EX_S stAERouteAttrEx ISP_CACHE_ALIGNED;
	ISP_SMART_EXPOSURE_ATTR_S stSmartExpAttr ISP_CACHE_ALIGNED;
	ISP_AE_STATISTICS_CFG_S stAeStatCfg ISP_CACHE_ALIGNED;
	ISP_AE_ROUTE_S stAERouteSFAttr ISP_CACHE_ALIGNED;
	ISP_AE_ROUTE_EX_S stAERouteSFAttrEx ISP_CACHE_ALIGNED;
	ISP_IRIS_ATTR_S stIrisAttr ISP_CACHE_ALIGNED;
	ISP_DCIRIS_ATTR_S stDcirisAttr ISP_CACHE_ALIGNED;
	ISP_FLICKER_DETECT_S stFlickerDetectAttr ISP_CACHE_ALIGNED;
	CVI_U32 u32AEParamUpdateFlag ISP_CACHE_ALIGNED;

	// AWB
	ISP_WB_Q_INFO_S stWB_Q_Info ISP_CACHE_ALIGNED;
	ISP_WB_ATTR_S stWBAttr ISP_CACHE_ALIGNED;
	ISP_AWB_ATTR_EX_S stAWBAttrEx ISP_CACHE_ALIGNED;
	ISP_AWB_Calibration_Gain_S stWBCalib ISP_CACHE_ALIGNED;
	ISP_AWB_Calibration_Gain_S_EX stWBCalibEx ISP_CACHE_ALIGNED;
	CVI_U32 u32AWBParamUpdateFlag ISP_CACHE_ALIGNED;

	// AF
	ISP_FOCUS_Q_INFO_S stFocusQInfo ISP_CACHE_ALIGNED;
	ISP_FOCUS_ATTR_S stFocusAttr ISP_CACHE_ALIGNED;
	ISP_FOCUS_STATISTICS_CFG_S stAfStatCfg ISP_CACHE_ALIGNED;
	ISP_AF_VCM_ATTR_S stAfVcmAttr ISP_CACHE_ALIGNED;
	ISP_AF_ZONE_FOCUS_ATTR_S stAfZoneFocusAttr ISP_CACHE_ALIGNED;
	CVI_U32 u32AFParamUpdateFlag ISP_CACHE_ALIGNED;
} ISP_CACHE_ALIGNED;

struct isp_csc_shared_buffer {
	ISP_CSC_ATTR_S stCSCAttr;
};

struct isp_crosstalk_shared_buffer {
	ISP_CROSSTALK_ATTR_S stCrosstalkAttr;
};

struct isp_ca2_shared_buffer {
	ISP_CA2_ATTR_S stCA2Attr;
};

struct isp_wb_shared_buffer {
	ISP_COLOR_TONE_ATTR_S stColorToneAttr;
};

struct isp_ccm_shared_buffer {
	ISP_CCM_ATTR_S stCCMAttr;
	ISP_CCM_SATURATION_ATTR_S stCCMSaturationAttr;
	ISP_SATURATION_ATTR_S stSaturationAttr;
};

struct isp_cnr_shared_buffer {
	ISP_CNR_ATTR_S stCNRAttr;
	ISP_CNR_FILTER_ATTR_S stCNRFilterAttr;
};

struct isp_tnr_shared_buffer {
	ISP_TNR_ATTR_S stTNRAttr;
	ISP_TNR_MD_ATTR_S stTNRMDAttr;
	ISP_TNR_NR_ATTR_S stNRAttr;
};

struct isp_ycontrast_shared_buffer {
	ISP_YCONTRAST_ATTR_S stYContrastAttr;
};

struct isp_mono_shared_buffer {
	ISP_MONO_ATTR_S stMonoAttr;
};

struct isp_cctrl_shared_buffer {
	ISP_CCTRL_ATTR_S stCCTRLAttr;
};

struct isp_cadj_shared_buffer {
	ISP_CADJ_ATTR_S stCADJAttr;
};

struct isp_module_ctrl_runtime {
	struct isp_mlsc_ctrl_runtime mlsc_rt;
	struct isp_rlsc_ctrl_runtime rlsc_rt;
	struct isp_dpc_ctrl_runtime dpc_rt;
	struct isp_demosaic_ctrl_runtime demosaic_rt;
	struct isp_drc_ctrl_runtime drc_rt;
	struct isp_rgbgamma_ctrl_runtime rgbgamma_rt;
	struct isp_ldci_ctrl_runtime ldci_rt;
	struct isp_dci_ctrl_runtime dci_rt;
	struct isp_bnr_ctrl_runtime bnr_rt;
	struct isp_presharpen_ctrl_runtime presharpen_rt;
	struct isp_sharpen_ctrl_runtime sharpen_rt;
	struct isp_blc_ctrl_runtime blc_rt;
	struct isp_ca_ctrl_runtime ca_rt;
	struct isp_csc_ctrl_runtime csc_rt;
	struct isp_crosstalk_ctrl_runtime crosstalk_rt;
	struct isp_ca2_ctrl_runtime ca2_rt;
	struct isp_wb_ctrl_runtime wb_rt;
	struct isp_ccm_ctrl_runtime ccm_rt;
	struct isp_cnr_ctrl_runtime cnr_rt;
	struct isp_tnr_ctrl_runtime tnr_rt;
	struct isp_ycontrast_ctrl_runtime ycontrast_rt;
	struct isp_mono_ctrl_runtime mono_rt;
	struct isp_cctrl_ctrl_runtime cctrl_rt;
	struct isp_cadj_ctrl_runtime cadj_rt;
};

CVI_S32 isp_mgr_buf_init(VI_PIPE ViPipe, CVI_U64 u64PhyAddr);
CVI_S32 isp_mgr_buf_uninit(VI_PIPE ViPipe);

CVI_BOOL isp_mgr_buf_is_client(VI_PIPE ViPipe);
CVI_S32 isp_mgr_buf_get_shared_buf_paddr(VI_PIPE ViPipe, CVI_U64 *paddr);

CVI_S32 isp_mgr_buf_get_attr_addr(VI_PIPE ViPipe, ISP_IQ_BLOCK_LIST_E block, CVI_VOID **addr);
CVI_S32 isp_mgr_buf_get_runtime_addr(VI_PIPE ViPipe, ISP_IQ_BLOCK_LIST_E block, CVI_VOID **addr);

CVI_S32 isp_mgr_buf_get_ctx_addr(VI_PIPE ViPipe, CVI_VOID **addr);
CVI_S32 isp_mgr_buf_get_tun_buf_ctrl_runtime_addr(VI_PIPE ViPipe, CVI_VOID **addr);
CVI_S32 isp_mgr_buf_get_sts_ctrl_runtime_addr(VI_PIPE ViPipe, CVI_VOID **addr);

CVI_S32 isp_mgr_buf_get_clog_shared_phy_addr(VI_PIPE ViPipe, uint64_t *phy_addr);
CVI_S32 isp_mgr_buf_get_np_addr(VI_PIPE ViPipe, CVI_VOID **addr);
CVI_S32 isp_mgr_buf_get_3a_attr_addr(VI_PIPE ViPipe, ISP_3A_SHARED_ATTR_LIST_E block, CVI_VOID **addr);
CVI_S32 isp_mgr_buf_flush_3a_attr_cache(VI_PIPE ViPipe, ISP_3A_SHARED_ATTR_LIST_E attr);
CVI_S32 isp_mgr_buf_invalid_3a_attr_cache(VI_PIPE ViPipe, ISP_3A_SHARED_ATTR_LIST_E attr);

CVI_S32 isp_mgr_buf_flush_cache(VI_PIPE ViPipe);
CVI_S32 isp_mgr_buf_invalid_cache(VI_PIPE ViPipe);

CVI_S32 isp_mgr_buf_flush_module_attr_cache(VI_PIPE ViPipe, ISP_IQ_BLOCK_LIST_E block);
CVI_S32 isp_mgr_buf_invalid_module_attr_cache(VI_PIPE ViPipe, ISP_IQ_BLOCK_LIST_E block);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_MGR_BUF_H_
