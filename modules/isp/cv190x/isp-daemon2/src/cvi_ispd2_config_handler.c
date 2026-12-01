/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2022. All rights reserved.
 *
 * File Name: cvi_ispd2_config_handler.c
 * Description:
 */

#include "cvi_ispd2_local.h"
#include "cvi_ispd2_callback_funcs.h"
#include <stdio.h>
#include "cvi_isp.h"

// -----------------------------------------------------------------------------
#define CVI_ISPD2_REGISTER_CB(cb_func, name) \
{ \
	CVI_ISPD2_Message_RegisterHandler(ptHandlerInfo, cb_func, name, NULL); \
}

// -----------------------------------------------------------------------------
void CVI_ISPD2_ConfigMessageHandler(TISPD2HandlerInfo *ptHandlerInfo)
{
	// ISP Pre-RAW
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetBlackLevelAttr, "CVI_ISP_SetBlackLevelAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetBlackLevelAttr, "CVI_ISP_GetBlackLevelAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetLocalBlackLevelAttr, "CVI_ISP_SetLocalBlackLevelAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetLocalBlackLevelAttr, "CVI_ISP_GetLocalBlackLevelAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetDPDynamicAttr, "CVI_ISP_SetDPDynamicAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetDPDynamicAttr, "CVI_ISP_GetDPDynamicAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetCrosstalkAttr, "CVI_ISP_SetCrosstalkAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetCrosstalkAttr, "CVI_ISP_GetCrosstalkAttr");

	// ISP RAW-Top

	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetBNRAttr, "CVI_ISP_SetBNRAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetBNRAttr, "CVI_ISP_GetBNRAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetBNRFilterAttr, "CVI_ISP_SetBNRFilterAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetBNRFilterAttr, "CVI_ISP_GetBNRFilterAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetDemosaicAttr, "CVI_ISP_SetDemosaicAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetDemosaicAttr, "CVI_ISP_GetDemosaicAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetRadialShadingAttr, "CVI_ISP_SetRadialShadingAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetRadialShadingAttr, "CVI_ISP_GetRadialShadingAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetRadialShadingGainLutAttr, "CVI_ISP_SetRadialShadingGainLutAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetRadialShadingGainLutAttr, "CVI_ISP_GetRadialShadingGainLutAttr");

	// ISP RGB-Top
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetMeshShadingAttr, "CVI_ISP_SetMeshShadingAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetMeshShadingAttr, "CVI_ISP_GetMeshShadingAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetMeshShadingGainLutAttr, "CVI_ISP_SetMeshShadingGainLutAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetMeshShadingGainLutAttr, "CVI_ISP_GetMeshShadingGainLutAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetSaturationAttr, "CVI_ISP_SetSaturationAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetSaturationAttr, "CVI_ISP_GetSaturationAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetCCMAttr, "CVI_ISP_SetCCMAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetCCMAttr, "CVI_ISP_GetCCMAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetCCMSaturationAttr, "CVI_ISP_SetCCMSaturationAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetCCMSaturationAttr, "CVI_ISP_GetCCMSaturationAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetColorToneAttr, "CVI_ISP_SetColorToneAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetColorToneAttr, "CVI_ISP_GetColorToneAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetWDRExposureAttr, "CVI_ISP_SetWDRExposureAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetWDRExposureAttr, "CVI_ISP_GetWDRExposureAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetDRCAttr, "CVI_ISP_SetDRCAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetDRCAttr, "CVI_ISP_GetDRCAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetGammaAttr, "CVI_ISP_SetGammaAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetGammaAttr, "CVI_ISP_GetGammaAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetGammaCurveByType, "CVI_ISP_GetGammaCurveByType");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetCSCAttr, "CVI_ISP_SetCSCAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetCSCAttr, "CVI_ISP_GetCSCAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetCCtrlAttr, "CVI_ISP_SetCCtrlAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetCCtrlAttr, "CVI_ISP_GetCCtrlAttr");

	// ISP YUV-Top
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetLDCIAttr, "CVI_ISP_SetLDCIAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetLDCIAttr, "CVI_ISP_GetLDCIAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetDCIAttr, "CVI_ISP_SetDCIAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetDCIAttr, "CVI_ISP_GetDCIAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetDciAutoGammaAttr, "CVI_ISP_SetDciAutoGammaAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetDciAutoGammaAttr, "CVI_ISP_GetDciAutoGammaAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetPreSharpenAttr, "CVI_ISP_SetPreSharpenAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetPreSharpenAttr, "CVI_ISP_GetPreSharpenAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetPreSharpenRefineAttr, "CVI_ISP_SetPreSharpenRefineAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetPreSharpenRefineAttrr, "CVI_ISP_GetPreSharpenRefineAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetPreSharpenEdgeExtAttr, "CVI_ISP_SetPreSharpenEdgeExtAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetPreSharpenEdgeExtAttr, "CVI_ISP_GetPreSharpenEdgeExtAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetCAdjAttr, "CVI_ISP_SetCAdjAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetCAdjAttr, "CVI_ISP_GetCAdjAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetTnrAttr, "CVI_ISP_SetTNRAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetTnrAttr, "CVI_ISP_GetTNRAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetTnrMdAttr, "CVI_ISP_SetTNRMdAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetTnrMdAttr, "CVI_ISP_GetTNRMdAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetTnrNRAttr, "CVI_ISP_SetTNRNrAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetTnrNRAttr, "CVI_ISP_GetTNRNrAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetCNRAttr, "CVI_ISP_SetCNRAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetCNRAttr, "CVI_ISP_GetCNRAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetCNRFilterAttr, "CVI_ISP_SetCNRFilterAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetCNRFilterAttr, "CVI_ISP_GetCNRFilterAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetSharpenAttr, "CVI_ISP_SetSharpenAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetSharpenAttr, "CVI_ISP_GetSharpenAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetCAAttr, "CVI_ISP_SetCAAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetCAAttr, "CVI_ISP_GetCAAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetCA2Attr, "CVI_ISP_SetCA2Attr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetCA2Attr, "CVI_ISP_GetCA2Attr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetYContrastAttr, "CVI_ISP_SetYContrastAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetYContrastAttr, "CVI_ISP_GetYContrastAttr");

	// ISP Other
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetPubAttr, "CVI_ISP_SetPubAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetPubAttr, "CVI_ISP_GetPubAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetCtrlParam, "CVI_ISP_SetCtrlParam");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetCtrlParam, "CVI_ISP_GetCtrlParam");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetModuleEnAttr, "CVI_ISP_SetModuleEnAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetModuleEnAttr, "CVI_ISP_GetModuleEnAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetNoiseProfileAttr, "CVI_ISP_SetNoiseProfileAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetNoiseProfileAttr, "CVI_ISP_GetNoiseProfileAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetMonoAttr, "CVI_ISP_SetMonoAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetMonoAttr, "CVI_ISP_GetMonoAttr");

	// TNR MO motion map snapshot (two-step: info, then binary stream)
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetMmapSnapEnable, "CVI_ISP_SetMmapSnapEnable");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetMmapSts, "CVI_ISP_GetMmapSts");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetMmapStsData, "CVI_ISP_GetMmapStsData");

	// AE
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetExposureAttr, "CVI_ISP_SetExposureAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetExposureAttr, "CVI_ISP_GetExposureAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetAERouteAttr, "CVI_ISP_SetAERouteAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetAERouteAttr, "CVI_ISP_GetAERouteAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetAERouteAttrEx, "CVI_ISP_SetAERouteAttrEx");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetAERouteAttrEx, "CVI_ISP_GetAERouteAttrEx");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetAERouteSFAttr, "CVI_ISP_SetAERouteSFAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetAERouteSFAttr, "CVI_ISP_GetAERouteSFAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetAERouteSFAttrEx, "CVI_ISP_SetAERouteSFAttrEx");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetAERouteSFAttrEx, "CVI_ISP_GetAERouteSFAttrEx");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetSmartExposureAttr, "CVI_ISP_SetSmartExposureAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetSmartExposureAttr, "CVI_ISP_GetSmartExposureAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetIrisAttr, "CVI_ISP_SetIrisAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetIrisAttr, "CVI_ISP_GetIrisAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetDCIrisAttr, "CVI_ISP_SetDcirisAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetDCIrisAttr, "CVI_ISP_GetDcirisAttr");

	// AWB
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetWBAttr, "CVI_ISP_SetWBAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetWBAttr, "CVI_ISP_GetWBAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetAWBAttrEx, "CVI_ISP_SetAWBAttrEx");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetAWBAttrEx, "CVI_ISP_GetAWBAttrEx");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetWBCalibration, "CVI_ISP_SetWBCalibration");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetWBCalibration, "CVI_ISP_GetWBCalibration");

	// AF
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetAFAttr, "CVI_ISP_GetAFAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetAFAttr, "CVI_ISP_SetAFAttr");
	// 3A
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_SetStatisticsConfig, "CVI_ISP_SetStatisticsConfig");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_GetStatisticsConfig, "CVI_ISP_GetStatisticsConfig");

	// Read only
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_QueryExposureInfo, "CVI_ISP_QueryExposureInfo");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ISP_QueryWBInfo, "CVI_ISP_QueryWBInfo");

	// Daemon
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_GetVersionInfo, "CVI_GetVersion");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_SetTopInfo, "CVI_SetTopInfo");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_GetTopInfo, "CVI_GetTopInfo");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_SetLogLevelInfo, "CVI_SetLogLevelInfo");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_GetLogLevelInfo, "CVI_GetLogLevelInfo");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_SetTelemetryAttr, "CVI_SetTelemetryAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_GetTelemetryAttr, "CVI_GetTelemetryAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_GetDRCHistogramInfo, "CVI_GetDRCHistogramInfo");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_Get3AStatisticsInfo, "CVI_Get3AStatisticsInfo");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_GetAFStatisticsInfo, "CVI_GetAFStatisticsInfo");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_GetChipInfo, "CVI_GetChipInfo");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_GetWDRInfo, "CVI_GetWDRInfo");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_ExportBinFile, "CVI_ExportBinFile");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_FixBinToFlash, "CVI_FixBinToFlash");

	// Applications
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_GetSingleYUVFrame, "CVI_GetSingleYUVFrame");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_GetMultipleYUVFrames, "CVI_GetMultipleYUVFrame");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_GetMultipleRAWFrames, "CVI_GetMultipleRAWFrame");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_GetImageInfo, "CVI_GetImageInfo");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_GetImageData, "CVI_GetImageData");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_StopGetImageData, "CVI_StopGetImageData");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_GetBinaryInfo, "CVI_GetBinaryInfo");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_PrepareBinaryData, "CVI_PrepareBinaryData");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_GetBinaryData, "CVI_GetBinaryData");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_SetBinaryData, "CVI_SetBinaryData");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_StartBracketing, "CVI_StartBracketing");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_FinishBracketing, "CVI_FinishBracketing");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_GetBracketingData, "CVI_GetBracketingData");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_StartRawReplay, "CVI_ISP_StartRawReplay");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_CancelRawReplay, "CVI_ISP_CancelRawReplay");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_I2cRead, "CVI_I2cRead");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_I2cWrite, "CVI_I2cWrite");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_RegGet, "CVI_RegGet");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_RegSet, "CVI_RegSet");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_GetRawDumpMaxFrames, "CVI_GetRawDumpMaxFrames");


	// VI
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_VI_SetChnLDCAttr, "CVI_VI_SetChnLDCAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_VI_GetChnLDCAttr, "CVI_VI_GetChnLDCAttr");

	// VPSS
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_VPSS_SetChnLDCAttr, "CVI_VPSS_SetChnLDCAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_VPSS_GetChnLDCAttr, "CVI_VPSS_GetChnLDCAttr");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_VPSS_SetGrpProcAmp, "CVI_VPSS_SetGrpProcAmp");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_VPSS_GetGrpProcAmp, "CVI_VPSS_GetGrpProcAmp");

	// VC
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_VC_SetCodingParamInfo, "CVI_VC_SetCodingParamInfo");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_VC_GetCodingParamInfo, "CVI_VC_GetCodingParamInfo");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_VC_SetGopModeInfo, "CVI_VC_SetGopModeInfo");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_VC_GetGopModeInfo, "CVI_VC_GetGopModeInfo");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_VC_SetRCAttrInfo, "CVI_VC_SetRCAttrInfo");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_VC_GetRCAttrInfo, "CVI_VC_GetRCAttrInfo");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_VC_SetRCParamInfo, "CVI_VC_SetRCParamInfo");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_VC_GetRCParamInfo, "CVI_VC_GetRCParamInfo");

	// Uart
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_Uart_Close, "CVI_Uart_Close");

	// CMODEL
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_CMODEL_Config, "CVI_CMODEL_Config");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_CMODEL_Start, "CVI_CMODEL_Start");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_CMODEL_Stop, "CVI_CMODEL_Stop");

	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_RawReplayOffline_Start, "CVI_RawReplay_Start");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_RawReplayOffline_Stop, "CVI_RawReplay_Stop");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_RawReplayOffline_Reset, "CVI_RawReplay_Reset");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_RawReplayOffline_WaitContinue, "CVI_RawReplay_WaitContinue");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_RawReplayOffline_Update, "CVI_RawReplay_Update");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_RawReplayOffline_SetRunMode, "CVI_RawReplay_Run_Mode");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_RawReplayOffline_SetFrame, "CVI_RawReplay_Frame_Set");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_RawReplayOffline_SetYuvSave, "CVI_RawReplay_YuvSave_Set");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_RawReplayOffline_SetStopWait, "CVI_RawReplay_Stop_Wait");
	CVI_ISPD2_REGISTER_CB(CVI_ISPD2_CBFunc_RawReplayOffline_SetCmdArgs, "CVI_RawReplay_Cmd_Args");
}
// -----------------------------------------------------------------------------
