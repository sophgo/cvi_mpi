/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2022. All rights reserved.
 *
 * File Name: cvi_ispd2_callback_funcs_isp.c
 * Description:
 */
#include <string.h>
#include <pthread.h>

#include "cvi_ispd2_callback_funcs_local.h"
#include "isp_json_struct_local.h"
#include "cvi_isp.h"

// -----------------------------------------------------------------------------
#define CVI_ISP_SET_API(set_api_name, get_api_name, struct_name) \
	{ \
		struct_name stAttr; \
		char content_buffer[CONTENT_BUFFER_SIZE] = {0}; \
\
		JSONObject *pJsonContentForISPBin = ISPD2_json_object_new_object(); \
		TISPD2Session *ptSession = ptContentIn->ptSession; \
\
		snprintf(content_buffer, CONTENT_BUFFER_SIZE, "%s-%s", GET_RESPONSE_KEY_NAME, #struct_name);\
		ISPD2_json_object_object_add(pJsonContentForISPBin, content_buffer, ptContentIn->pParams); \
		ISPD2_json_object_get(ptContentIn->pParams); \
\
		/* a failed Get leaves stAttr uninitialized: never let stack garbage flow into the Set below */ \
		if (get_api_name(ptSession->s32ViPipe, &stAttr) != CVI_SUCCESS) { \
			CVI_ISPD2_Utils_ComposeAPIErrorMessage(ptContentOut); \
			ISPD2_json_object_put(pJsonContentForISPBin); \
			return CVI_FAILURE; \
		} \
		struct_name##_JSON(JSONBIN_READ, pJsonContentForISPBin, content_buffer, &stAttr); \
\
		if (set_api_name(ptSession->s32ViPipe, &stAttr) != CVI_SUCCESS) { \
			CVI_ISPD2_Utils_ComposeAPIErrorMessage(ptContentOut); \
			ISPD2_json_object_put(pJsonContentForISPBin); \
			return CVI_FAILURE; \
		} \
\
		ISPD2_json_object_put(pJsonContentForISPBin); \
		UNUSED(pJsonResponse); \
		return CVI_SUCCESS; \
	}

// -----------------------------------------------------------------------------
#define CVI_ISP_GET_API(get_api_name, struct_name) \
	{ \
		struct_name stAttr; \
\
		TISPD2Session *ptSession = ptContentIn->ptSession; \
		if (get_api_name(ptSession->s32ViPipe, &stAttr) != CVI_SUCCESS) { \
			CVI_ISPD2_Utils_ComposeAPIErrorMessage(ptContentOut); \
			return CVI_FAILURE; \
		} \
		struct_name##_JSON(JSONBIN_WRITE, pJsonResponse, GET_RESPONSE_KEY_NAME, &stAttr); \
\
		return CVI_SUCCESS; \
	}

// -----------------------------------------------------------------------------
#define CVI_ISP_SET_API_EX(module_name, struct_name) \
	{ \
		CVI_ISP_SET_API(CVI_ISP_Set##module_name##Attr, CVI_ISP_Get##module_name##Attr, struct_name) \
	}

// -----------------------------------------------------------------------------
#define CVI_ISP_GET_API_EX(module_name, struct_name) \
	{ \
		CVI_ISP_GET_API(CVI_ISP_Get##module_name##Attr, struct_name) \
	}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetPubAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPD2Session	*ptSession = ptContentIn->ptSession;
	CVI_S32			s32Ret = CVI_SUCCESS;
	double			dlFrameRate = 0;

	ISP_PUB_ATTR_S	stAttr;

	ptContentOut->s32StatusCode = JSONRPC_CODE_OK;

	if (CVI_ISP_GetPubAttr(ptSession->s32ViPipe, &stAttr) != CVI_SUCCESS) {
		CVI_ISPD2_Utils_ComposeAPIErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	GET_DOUBLE_FROM_JSON(ptContentIn->pParams, "/f32FrameRate", dlFrameRate, s32Ret);

	if (s32Ret != CVI_SUCCESS) {
		CVI_ISPD2_Utils_ComposeMissParameterErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	stAttr.f32FrameRate = (CVI_FLOAT)(dlFrameRate);

	if (CVI_ISP_SetPubAttr(ptSession->s32ViPipe, &stAttr) != CVI_SUCCESS) {
		CVI_ISPD2_Utils_ComposeAPIErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	UNUSED(pJsonResponse);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetPubAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPD2Session	*ptSession = ptContentIn->ptSession;

	ISP_PUB_ATTR_S	stAttr;

	if (CVI_ISP_GetPubAttr(ptSession->s32ViPipe, &stAttr) != CVI_SUCCESS) {
		CVI_ISPD2_Utils_ComposeAPIErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	JSONObject *pDataOut = ISPD2_json_object_new_object();

	SET_INT_TO_JSON("stWndRect.s32X", stAttr.stWndRect.s32X, pDataOut);
	SET_INT_TO_JSON("stWndRect.s32Y", stAttr.stWndRect.s32Y, pDataOut);
	SET_INT_TO_JSON("stWndRect.u32Width", stAttr.stWndRect.u32Width, pDataOut);
	SET_INT_TO_JSON("stWndRect.u32Height", stAttr.stWndRect.u32Height, pDataOut);
	SET_INT_TO_JSON("stSnsSize.u32Width", stAttr.stSnsSize.u32Width, pDataOut);
	SET_INT_TO_JSON("stSnsSize.u32Height", stAttr.stSnsSize.u32Height, pDataOut);
	SET_DOUBLE_TO_JSON("f32FrameRate", stAttr.f32FrameRate, pDataOut);
	SET_INT_TO_JSON("enBayer", stAttr.enBayer, pDataOut);
	SET_INT_TO_JSON("enWDRMode", stAttr.enWDRMode, pDataOut);
	SET_INT_TO_JSON("u8SnsMode", stAttr.u8SnsMode, pDataOut);

	ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);

	ptContentOut->s32StatusCode = JSONRPC_CODE_OK;

	UNUSED(ptContentIn);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetCtrlParam(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	ISP_CTRL_PARAM_S stAttr;
	char content_buffer[CONTENT_BUFFER_SIZE] = {0};

	JSONObject *pJsonContentForISPBin = ISPD2_json_object_new_object();
	TISPD2Session *ptSession = ptContentIn->ptSession;

	snprintf(content_buffer, CONTENT_BUFFER_SIZE, "%s-%s", GET_RESPONSE_KEY_NAME, "ISP_CTRL_PARAM_S");
	ISPD2_json_object_object_add(pJsonContentForISPBin, content_buffer, ptContentIn->pParams);
	ISPD2_json_object_get(ptContentIn->pParams);

	CVI_ISP_GetCtrlParam(ptSession->s32ViPipe, &stAttr);
	ISP_CTRL_PARAM_S_JSON(JSONBIN_READ, pJsonContentForISPBin, content_buffer, &stAttr);

	if (CVI_ISP_SetCtrlParam(ptSession->s32ViPipe, &stAttr) != CVI_SUCCESS) {
		CVI_ISPD2_Utils_ComposeAPIErrorMessage(ptContentOut);
		ISPD2_json_object_put(pJsonContentForISPBin);
		return CVI_FAILURE;
	}

	ISPD2_json_object_put(pJsonContentForISPBin);
	UNUSED(pJsonResponse);
	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetCtrlParam(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	ISP_CTRL_PARAM_S stAttr;

	TISPD2Session *ptSession = ptContentIn->ptSession;

	if (CVI_ISP_GetCtrlParam(ptSession->s32ViPipe, &stAttr) != CVI_SUCCESS) {
		CVI_ISPD2_Utils_ComposeAPIErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}
	ISP_CTRL_PARAM_S_JSON(JSONBIN_WRITE, pJsonResponse, GET_RESPONSE_KEY_NAME, &stAttr);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetModuleEnAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(ModuleEn, ISP_ModuleEn_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetModuleEnAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(ModuleEn, ISP_ModuleEn_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetColorToneAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(ColorTone, ISP_COLOR_TONE_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetColorToneAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(ColorTone, ISP_COLOR_TONE_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetGammaAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(Gamma, ISP_GAMMA_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetGammaAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(Gamma, ISP_GAMMA_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetGammaCurveByType(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPD2Session		*ptSession = ptContentIn->ptSession;
	CVI_S32				s32Ret;

	ISP_GAMMA_ATTR_S	stAttr;
	CVI_S32				s32CurveType;

	s32Ret = CVI_SUCCESS;
	GET_INT_FROM_JSON(ptContentIn->pParams, "/curveType", s32CurveType, s32Ret);
	if (s32Ret != CVI_SUCCESS) {
		CVI_ISPD2_Utils_ComposeMissParameterErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	if (CVI_ISP_GetGammaCurveByType(ptSession->s32ViPipe, &stAttr, s32CurveType) != CVI_SUCCESS) {
		CVI_ISPD2_Utils_ComposeAPIErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	ISP_GAMMA_ATTR_S_JSON(JSONBIN_WRITE, pJsonResponse, GET_RESPONSE_KEY_NAME, &stAttr);

	ptContentOut->s32StatusCode = JSONRPC_CODE_OK;

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetBNRAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(BNR, ISP_BNR_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetBNRAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(BNR, ISP_BNR_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetBNRFilterAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(BNRFilter, ISP_BNR_FILTER_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetBNRFilterAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(BNRFilter, ISP_BNR_FILTER_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetCNRAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(CNR, ISP_CNR_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetCNRAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(CNR, ISP_CNR_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetCNRFilterAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(CNRFilter, ISP_CNR_FILTER_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetCNRFilterAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(CNRFilter, ISP_CNR_FILTER_ATTR_S);
}


// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetDemosaicAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(Demosaic, ISP_DEMOSAIC_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetDemosaicAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(Demosaic, ISP_DEMOSAIC_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetMeshShadingAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(MeshShading, ISP_MESH_SHADING_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetMeshShadingAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(MeshShading, ISP_MESH_SHADING_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetMeshShadingGainLutAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(MeshShadingGainLut, ISP_MESH_SHADING_GAIN_LUT_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetMeshShadingGainLutAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(MeshShadingGainLut, ISP_MESH_SHADING_GAIN_LUT_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetRadialShadingAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(RadialShading, ISP_RADIAL_SHADING_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetRadialShadingAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(RadialShading, ISP_RADIAL_SHADING_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetRadialShadingGainLutAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(RadialShadingGainLut, ISP_RADIAL_SHADING_GAIN_LUT_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetRadialShadingGainLutAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(RadialShadingGainLut, ISP_RADIAL_SHADING_GAIN_LUT_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetBlackLevelAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(BlackLevel, ISP_BLACK_LEVEL_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetBlackLevelAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(BlackLevel, ISP_BLACK_LEVEL_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetLocalBlackLevelAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(LocalBlackLevel, ISP_LOCAL_BLACK_LEVEL_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetLocalBlackLevelAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(LocalBlackLevel, ISP_LOCAL_BLACK_LEVEL_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetCCMAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(CCM, ISP_CCM_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetCCMAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(CCM, ISP_CCM_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetCCMSaturationAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(CCMSaturation, ISP_CCM_SATURATION_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetCCMSaturationAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(CCMSaturation, ISP_CCM_SATURATION_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetDRCAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(DRC, ISP_DRC_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetDRCAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(DRC, ISP_DRC_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetTnrAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(TNR, ISP_TNR_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetTnrAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(TNR, ISP_TNR_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetTnrMdAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(TNRMd, ISP_TNR_MD_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetTnrMdAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(TNRMd, ISP_TNR_MD_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetTnrNRAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(TNRNr, ISP_TNR_NR_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetTnrNRAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(TNRNr, ISP_TNR_NR_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetLDCIAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(LDCI, ISP_LDCI_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetLDCIAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(LDCI, ISP_LDCI_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetDCIAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(DCI, ISP_DCI_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetDCIAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(DCI, ISP_DCI_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetDciAutoGammaAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(DciAutoGamma, ISP_DCI_AUTO_GAMMA_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetDciAutoGammaAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(DciAutoGamma, ISP_DCI_AUTO_GAMMA_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetDPDynamicAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(DPDynamic, ISP_DP_DYNAMIC_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetDPDynamicAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(DPDynamic, ISP_DP_DYNAMIC_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetCrosstalkAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(Crosstalk, ISP_CROSSTALK_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetCrosstalkAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(Crosstalk, ISP_CROSSTALK_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetPreSharpenAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(PreSharpen, ISP_PRESHARPEN_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetPreSharpenAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(PreSharpen, ISP_PRESHARPEN_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetPreSharpenRefineAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(PreSharpenRefine, ISP_PRESHARPEN_REFINE_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetPreSharpenRefineAttrr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(PreSharpenRefine, ISP_PRESHARPEN_REFINE_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetPreSharpenEdgeExtAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(PreSharpenEdgeExt, ISP_PRESHARPEN_EDGE_EXT_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetPreSharpenEdgeExtAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(PreSharpenEdgeExt, ISP_PRESHARPEN_EDGE_EXT_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetSharpenAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(Sharpen, ISP_SHARPEN_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetSharpenAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(Sharpen, ISP_SHARPEN_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetSaturationAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(Saturation, ISP_SATURATION_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetSaturationAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(Saturation, ISP_SATURATION_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetStatisticsConfig(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPD2Session	*ptSession = ptContentIn->ptSession;
	ISP_STATISTICS_CFG_S	stAttr;
	JSONObject		*pstJsonObject = ISPD2_json_object_new_object();

	ptContentOut->s32StatusCode = JSONRPC_CODE_OK;
	if (CVI_ISP_GetStatisticsConfig(ptSession->s32ViPipe, &stAttr) != CVI_SUCCESS) {
		CVI_ISPD2_Utils_ComposeAPIErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	ISPD2_json_pointer_set(&ptContentIn->pParams, "/unKey", pstJsonObject);
	SET_UINT64_TO_JSON("bit1FEAeGloStat", stAttr.unKey.bit1FEAeGloStat, pstJsonObject);
	SET_UINT64_TO_JSON("bit1FEAeLocStat", stAttr.unKey.bit1FEAeLocStat, pstJsonObject);
	SET_UINT64_TO_JSON("bit1AwbStat1", stAttr.unKey.bit1AwbStat1, pstJsonObject);
	SET_UINT64_TO_JSON("bit1AwbStat2", stAttr.unKey.bit1AwbStat2, pstJsonObject);
	SET_UINT64_TO_JSON("bit1FEAfStat", stAttr.unKey.bit1FEAfStat, pstJsonObject);
	SET_UINT64_TO_JSON("bit14Rsv", stAttr.unKey.bit14Rsv, pstJsonObject);

	CVI_ISP_SET_API(CVI_ISP_SetStatisticsConfig, CVI_ISP_GetStatisticsConfig, ISP_STATISTICS_CFG_S);
	ISPD2_json_object_put(pstJsonObject);
	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetStatisticsConfig(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API(CVI_ISP_GetStatisticsConfig, ISP_STATISTICS_CFG_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetNoiseProfileAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(NoiseProfile, ISP_CMOS_NOISE_CALIBRATION_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetNoiseProfileAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(NoiseProfile, ISP_CMOS_NOISE_CALIBRATION_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetMonoAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(Mono, ISP_MONO_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetMonoAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(Mono, ISP_MONO_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetCSCAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(CSC, ISP_CSC_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetCSCAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(CSC, ISP_CSC_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetCAAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(CA, ISP_CA_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetCAAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(CA, ISP_CA_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetCA2Attr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(CA2, ISP_CA2_ATTR_S);
}

CVI_S32 CVI_ISPD2_CBFunc_ISP_GetCA2Attr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(CA2, ISP_CA2_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetYContrastAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(YContrast, ISP_YCONTRAST_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetYContrastAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(YContrast, ISP_YCONTRAST_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetCCtrlAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(CCtrl, ISP_CCTRL_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetCCtrlAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(CCtrl, ISP_CCTRL_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetCAdjAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_SET_API_EX(CAdj, ISP_CADJ_ATTR_S);
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetCAdjAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_ISP_GET_API_EX(CAdj, ISP_CADJ_ATTR_S);
}
