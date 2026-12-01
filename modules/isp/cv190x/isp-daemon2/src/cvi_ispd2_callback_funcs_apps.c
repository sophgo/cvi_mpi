/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2022. All rights reserved.
 *
 * File Name: cvi_ispd2_callback_funcs_apps.c
 * Description:
 */

#include <sys/stat.h>
#include <sys/syslog.h>
#if RTOS_ALIOS
#include "lwip/sockets.h"
#else
#include <sys/socket.h>
#endif
#include <unistd.h>
#include <errno.h>

#include "cvi_ispd2_callback_funcs_local.h"
#include "cvi_ispd2_callback_funcs_apps_local.h"
#include "cvi_ispd2_log.h"
#include "cvi_pqtool_json.h"

#include "cvi_math.h"

#include "cvi_sys.h"
#include "cvi_buffer.h"
#include "cvi_vb.h"
#include "cvi_vi.h"
#include "cvi_vpss.h"
#include "peri.h"

#include "cvi_isp.h"
#include "3A_internal.h"
#include "cvi_ae.h"
#include "cvi_awb.h"
#include "cvi_ispd2_uart.h"
// #include "cvi_af.h"

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_InitialFrameData(TFrameData *ptFrameData)
{
	ptFrameData->pstYUVHeader = NULL;
	ptFrameData->pstRAWHeader = NULL;
	ptFrameData->pu8ImageBuffer = NULL;
	ptFrameData->pu8AELogBuffer = NULL;
	ptFrameData->pu8AWBLogBuffer = NULL;
	ptFrameData->pu8RawInfo = NULL;
	ptFrameData->pu8RegDump = NULL;

	ptFrameData->u32YUVFrameSize = 0;
	ptFrameData->u32RawFrameSize = 0;

	ptFrameData->u32TotalFrames = 0;
	ptFrameData->u32CurFrame = 0;
	ptFrameData->u32MemOffset = 0;
	ptFrameData->bTightlyMode = CVI_FALSE;
	ptFrameData->getRawVbPoolID = VB_INVALID_POOLID;

	ptFrameData->bAE10RAWMode = CVI_FALSE;

	memset(ptFrameData->astVideoFrame, 0, sizeof(VIDEO_FRAME_INFO_S) * MAX_WDR_FUSION_FRAMES);
	memset(ptFrameData->astVpssVideoFrame, 0, sizeof(VIDEO_FRAME_INFO_S) * MAX_WDR_FUSION_FRAMES);
	memset(&(ptFrameData->stFrameInfo), 0, sizeof(TGetFrameInfo));

	for (int i = 0; i < MAX_WDR_FUSION_FRAMES; i++) {
		ptFrameData->getRawVbBlk[i] = VB_INVALID_HANDLE;
	}

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_ReleaseFrameData(TISPD2Session *ptSession)
{
	TFrameData		*ptFrameData = &(ptSession->tFrameData);
	TGetFrameInfo	*ptFrameInfo = &(ptFrameData->stFrameInfo);

	ptFrameData->u32YUVFrameSize = 0;
	ptFrameData->u32RawFrameSize = 0;

	ptFrameData->u32TotalFrames = 0;
	ptFrameData->u32CurFrame = 0;
	ptFrameData->u32MemOffset = 0;

	if (ptFrameData->pstYUVHeader != NULL) {
		SAFE_FREE(ptFrameData->pstYUVHeader);

		if ((ptFrameInfo->pau8FrameAddr[0] != NULL) && (ptFrameInfo->pau8FrameAddr[1] == NULL)) {
			ISP_DAEMON2_DEBUG(LOG_DEBUG, "Release YUV buffer");

			CVI_SYS_Munmap(ptFrameInfo->pau8FrameAddr[0], ptFrameInfo->u32FrameSize[0]);
			ptFrameInfo->pau8FrameAddr[0] = NULL;

			if (ptFrameInfo->eImageSrc == IMAGE_FROM_VI) {
				CVI_VI_ReleaseChnFrame(ptFrameInfo->ViPipe, ptFrameInfo->ViChn, &(ptFrameData->astVideoFrame[0]));
			} else if (ptFrameInfo->eImageSrc == IMAGE_FROM_VPSS) {
				CVI_VPSS_ReleaseChnFrame(ptFrameInfo->VpssGrp, ptFrameInfo->VpssChn,
					&(ptFrameData->astVideoFrame[0]));
			}
		}
	}

	if (ptFrameData->pstRAWHeader != NULL) {
		SAFE_FREE(ptFrameData->pstRAWHeader);

		if (ptFrameInfo->pau8FrameAddr[0]) {
			for (CVI_U32 u32Idx = 0; u32Idx < MAX_WDR_FUSION_FRAMES; ++u32Idx) {
				if (
					(ptFrameInfo->pau8FrameAddr[u32Idx] != NULL)
					&& (ptFrameInfo->u32FrameSize[u32Idx] > 0)
				) {
					CVI_SYS_Munmap(ptFrameInfo->pau8FrameAddr[u32Idx],
								ptFrameInfo->u32FrameSize[u32Idx]);
					ptFrameInfo->pau8FrameAddr[u32Idx] = NULL;
					ptFrameInfo->u32FrameSize[u32Idx] = 0;
				}
			}

			CVI_VI_ReleasePipeFrame(ptFrameInfo->ViPipe, ptFrameData->astVideoFrame);
		}

		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Release RAW VB pool");
		for (int i = 0; i < MAX_WDR_FUSION_FRAMES; i++) {
			if (ptFrameData->getRawVbBlk[i] != VB_INVALID_HANDLE) {
				CVI_VB_ReleaseBlock(ptFrameData->getRawVbBlk[i]);
				ptFrameData->getRawVbBlk[i] = VB_INVALID_HANDLE;
			}
		}

		if (ptFrameData->getRawVbPoolID != VB_INVALID_POOLID) {
			CVI_VB_DestroyPool(ptFrameData->getRawVbPoolID);
			ptFrameData->getRawVbPoolID = VB_INVALID_POOLID;
		}

		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Release VPSS Chn frame buffer");

		CVI_S32 VpssGrp, VpssChn;

		CVI_ISPD2_Utils_GetCurrentVPSSInfo(ptSession, &VpssGrp, &VpssChn);

		CVI_S32 s32Ret = CVI_SUCCESS;

		if (ptFrameData->astVpssVideoFrame[0].stVFrame.u64PhyAddr[0] != 0) {
			s32Ret = CVI_VPSS_ReleaseChnFrame(VpssGrp, VpssChn, &(ptFrameData->astVpssVideoFrame[0]));
		}
#ifdef USE_TWO_YUV_FRAME
		if (ptFrameData->astVpssVideoFrame[1].stVFrame.u64PhyAddr[0] != 0) {
			s32Ret = CVI_VPSS_ReleaseChnFrame(VpssGrp, VpssChn, &(ptFrameData->astVpssVideoFrame[1]));
		}
#endif // USE_TWO_YUV_FRAME
		if (s32Ret != CVI_SUCCESS) {
			ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_VPSS_ReleaseChnFrame fail");
		}

		memset(ptFrameData->astVpssVideoFrame, 0, sizeof(VIDEO_FRAME_INFO_S) * MAX_WDR_FUSION_FRAMES);
	}

	memset(ptFrameData->astVideoFrame, 0, sizeof(VIDEO_FRAME_INFO_S) * MAX_WDR_FUSION_FRAMES);

	SAFE_FREE(ptFrameData->pu8ImageBuffer);
	SAFE_FREE(ptFrameData->pu8RawInfo);
	SAFE_FREE(ptFrameData->pu8RegDump);
	SAFE_FREE(ptFrameData->pu8AELogBuffer);
	SAFE_FREE(ptFrameData->pu8AWBLogBuffer);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_InitialSession(TISPD2Session *ptSession, const TISPD2Session *ptDefault)
{
	memset(ptSession, 0, sizeof(TISPD2Session));

	CVI_ISPD2_InitialFrameData(&(ptSession->tFrameData));
	CVI_ISPD2_InitialRawReplayHandle(&(ptSession->tRawReplayHandle));
	CVI_ISPD2_InitialBinaryData(&(ptSession->tBinaryInData));
	CVI_ISPD2_InitialBinaryData(&(ptSession->tBinaryOutData));
	CVI_ISPD2_InitialBinaryData(&(ptSession->tAEBinData));
	CVI_ISPD2_InitialBinaryData(&(ptSession->tAWBBinData));
	CVI_ISPD2_InitialBinaryData(&(ptSession->tMmapStsData));

	if (ptDefault != CVI_NULL) {
		ptSession->s32ViPipe = ptDefault->s32ViPipe;
		ptSession->s32ViChn = ptDefault->s32ViChn;
		ptSession->s32VpssGrp = ptDefault->s32VpssGrp;
		ptSession->s32VpssChn = ptDefault->s32VpssChn;
	}

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_ReleaseSession(TISPD2Session *ptSession)
{
	CVI_ISPD2_ResetBinaryInStructure(&(ptSession->tBinaryInData));
	CVI_ISPD2_ReleaseFrameData(ptSession);
	CVI_ISPD2_ReleaseRawReplayHandle(&(ptSession->tRawReplayHandle));
	CVI_ISPD2_ReleaseBinaryData(&(ptSession->tAEBinData));
	CVI_ISPD2_ReleaseBinaryData(&(ptSession->tAWBBinData));
	CVI_ISPD2_ReleaseBinaryData(&(ptSession->tBinaryOutData));
	CVI_ISPD2_ReleaseBinaryData(&(ptSession->tMmapStsData));

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_InitialBinaryData(TBinaryData *ptBinary)
{
	ptBinary->eDataType		= EBINARYDATA_NONE;
	ptBinary->eDataState	= EBINARYSTATE_DEFAULT;
	ptBinary->u32Size		= 0;
	ptBinary->u32RecvSize	= 0;
	ptBinary->pu8Buffer		= CVI_NULL;
	ptBinary->u32BufferSize	= 0;

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_ReleaseBinaryData(TBinaryData *ptBinary)
{
	ptBinary->eDataType		= EBINARYDATA_NONE;
	ptBinary->eDataState	= EBINARYSTATE_DEFAULT;
	ptBinary->u32Size		= 0;
	ptBinary->u32RecvSize	= 0;
	ptBinary->u32BufferSize	= 0;
	SAFE_FREE(ptBinary->pu8Buffer);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_ResetBinaryInStructure(TBinaryData *ptBinaryIn)
{
	ptBinaryIn->eDataType		= EBINARYDATA_NONE;
	ptBinaryIn->eDataState		= EBINARYSTATE_DEFAULT;
	ptBinaryIn->u32Size			= 0;
	ptBinaryIn->u32RecvSize		= 0;
	ptBinaryIn->pu8Buffer		= CVI_NULL;
	ptBinaryIn->u32BufferSize	= 0;

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_GetYUVFrameInfo(const TGetFrameInfo *pstFrameInfo, TFrameHeader *pstFrameHeader)
{
	VIDEO_FRAME_INFO_S	stVideoFrame = {};
	EImageSource		eImageSrc = pstFrameInfo->eImageSrc;

	CVI_S32		s32Ret;

	memset(pstFrameHeader, 0, sizeof(TFrameHeader));

	s32Ret = CVI_FAILURE;
	if (eImageSrc == IMAGE_FROM_VI) {
		s32Ret = CVI_VI_GetChnFrame(pstFrameInfo->ViPipe, pstFrameInfo->ViChn,
			&stVideoFrame, MAX_GET_FRAME_TIMEOUT);
	} else if (eImageSrc == IMAGE_FROM_VPSS) {
		s32Ret = CVI_VPSS_GetChnFrame(pstFrameInfo->VpssGrp, pstFrameInfo->VpssChn,
			&stVideoFrame, MAX_GET_FRAME_TIMEOUT);
	}
	if (s32Ret != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "GetChnFrame fail (timeout)");
		return CVI_FAILURE;
	}

	pstFrameHeader->width		= stVideoFrame.stVFrame.u32Width;
	pstFrameHeader->height		= stVideoFrame.stVFrame.u32Height;
	pstFrameHeader->stride[0]	= stVideoFrame.stVFrame.u32Stride[0];
	pstFrameHeader->stride[1]	= stVideoFrame.stVFrame.u32Stride[1];
	pstFrameHeader->stride[2]	= stVideoFrame.stVFrame.u32Stride[2];

	pstFrameHeader->size = pstFrameHeader->height * (pstFrameHeader->stride[0] +
			pstFrameHeader->stride[1] + pstFrameHeader->stride[2]);

	pstFrameHeader->pixelFormat = stVideoFrame.stVFrame.enPixelFormat;

	s32Ret = CVI_FAILURE;
	if (eImageSrc == IMAGE_FROM_VI) {
		s32Ret = CVI_VI_ReleaseChnFrame(pstFrameInfo->ViPipe, pstFrameInfo->ViChn, &stVideoFrame);
	} else if (eImageSrc == IMAGE_FROM_VPSS) {
		s32Ret = CVI_VPSS_ReleaseChnFrame(pstFrameInfo->VpssGrp, pstFrameInfo->VpssChn, &stVideoFrame);
	}
	if (s32Ret != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "ReleaseChnFrame fail");
		return CVI_FAILURE;
	}

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_InitYUVFrameBuffer(TFrameData *ptFrameData, const TFrameHeader *ptFrameHeader,
	CVI_U32 u32TotalFrames)
{
	ptFrameData->pstYUVHeader = (TYUVHeader *)calloc(u32TotalFrames, sizeof(TYUVHeader));
	if (ptFrameData->pstYUVHeader == NULL) {
		return CVI_FAILURE;
	}

	if (ptFrameData->bTightlyMode) {
		ptFrameData->pu8ImageBuffer = (CVI_U8 *)calloc(u32TotalFrames, ptFrameData->u32YUVFrameSize);
		if (ptFrameData->pu8ImageBuffer == NULL) {
			return CVI_FAILURE;
		}
	}

	for (CVI_U32 u32Idx = 0; u32Idx < MAX_WDR_FUSION_FRAMES; ++u32Idx) {
		ptFrameData->stFrameInfo.pau8FrameAddr[u32Idx] = NULL;
		ptFrameData->stFrameInfo.u32FrameSize[u32Idx] = 0;
	}

	TYUVHeader *pstYUVHeader = ptFrameData->pstYUVHeader;

	for (CVI_U32 u32FrameIdx = 0; u32FrameIdx < u32TotalFrames; ++u32FrameIdx, pstYUVHeader++) {
		pstYUVHeader->curFrame		= u32FrameIdx;
		pstYUVHeader->numFrame		= u32TotalFrames;
		pstYUVHeader->width			= ptFrameHeader->width;
		pstYUVHeader->height		= ptFrameHeader->height;
		pstYUVHeader->stride[0]		= ptFrameHeader->stride[0];
		pstYUVHeader->stride[1]		= ptFrameHeader->stride[1];
		pstYUVHeader->stride[2]		= ptFrameHeader->stride[2];
		pstYUVHeader->pixelFormat	= ptFrameHeader->pixelFormat;
		pstYUVHeader->size			= ptFrameHeader->size;
	}

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_U8 CVI_ISPD2_GetWDRFusionFrame(WDR_MODE_E eWDRMode)
{
	CVI_U8 u8WDRFusionFrame = 1;

	switch (eWDRMode) {
	case WDR_MODE_4To1_LINE:
	case WDR_MODE_4To1_FRAME:
	case WDR_MODE_4To1_FRAME_FULL_RATE:
		u8WDRFusionFrame = 4;
		break;
	case WDR_MODE_3To1_LINE:
	case WDR_MODE_3To1_FRAME:
	case WDR_MODE_3To1_FRAME_FULL_RATE:
		u8WDRFusionFrame = 3;
		break;
	case WDR_MODE_2To1_LINE:
	case WDR_MODE_2To1_FRAME:
	case WDR_MODE_2To1_FRAME_FULL_RATE:
		u8WDRFusionFrame = 2;
		break;
	default:
		u8WDRFusionFrame = 1;
		break;
	}

	return u8WDRFusionFrame;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_GetRAWFrameInfo(const TGetFrameInfo *pstFrameInfo, TFrameHeader *pstFrameHeader)
{
	CVI_U32 u32FrameWidth, u32FrameHeight;
	CVI_U32 u32BlkSize;
	CVI_U8 u8WDRFusionFrame;
	WDR_MODE_E wdrMode;
	BAYER_FORMAT_E bayerFormat;
	COMPRESS_MODE_E compressMode;

	memset(pstFrameHeader, 0, sizeof(TFrameHeader));
	VI_DEV_ATTR_S stDevAttr;
	VI_CHN_ATTR_S stChnAttr;

	if (CVI_VI_GetDevAttr(pstFrameInfo->ViPipe, &stDevAttr) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_VI_GetDevAttr fail");
		return CVI_FAILURE;
	}

	if (CVI_VI_GetChnAttr(pstFrameInfo->ViPipe, pstFrameInfo->ViChn, &stChnAttr) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_VI_GetChnAttr fail");
		return CVI_FAILURE;
	}

	u32FrameWidth	= stChnAttr.stSize.u32Width;
	u32FrameHeight	= stChnAttr.stSize.u32Height;
	compressMode = stChnAttr.enCompressMode;
	wdrMode = stDevAttr.stWDRAttr.enWDRMode;
	bayerFormat = stDevAttr.enBayerFormat;
	u32BlkSize		= VI_GetRawBufferSize(u32FrameWidth, u32FrameHeight,
		PIXEL_FORMAT_RGB_BAYER_12BPP, compressMode, DEFAULT_ALIGN,
		(u32FrameWidth > RAW_FRAME_TILE_MODE_WIDTH) ? CVI_TRUE : CVI_FALSE);
	u8WDRFusionFrame = CVI_ISPD2_GetWDRFusionFrame(wdrMode);
	u8WDRFusionFrame = (u8WDRFusionFrame < MAX_WDR_FUSION_FRAMES) ?
		u8WDRFusionFrame : MAX_WDR_FUSION_FRAMES;

	pstFrameHeader->width		= u32FrameWidth;
	pstFrameHeader->height		= u32FrameHeight;
	pstFrameHeader->stride[0]	= 0;
	pstFrameHeader->stride[1]	= 0;
	pstFrameHeader->stride[2]	= 0;
	pstFrameHeader->size		= u32BlkSize;
	pstFrameHeader->pixelFormat	= PIXEL_FORMAT_RGB_BAYER_12BPP;
	pstFrameHeader->bayerID		= bayerFormat;
	pstFrameHeader->compress	= compressMode;
	pstFrameHeader->fusionFrame	= u8WDRFusionFrame;

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_InitRAWFrameBuffer(TFrameData *ptFrameData, const TFrameHeader *ptFrameHeader,
	CVI_U32 u32TotalFrames, CVI_U32 u32CropWidth, CVI_U32 u32CropHeight)
{
	CVI_U32 u32AELogBufSize, u32AWBLogBufSize;
	CVI_U32 u32Temp;

	ptFrameData->pstRAWHeader = (TRAWHeader *)calloc(u32TotalFrames, sizeof(TRAWHeader));
	if (ptFrameData->pstRAWHeader == NULL) {
		return CVI_FAILURE;
	}

	if (ptFrameData->bTightlyMode) {
		ptFrameData->pu8ImageBuffer = (CVI_U8 *)calloc(u32TotalFrames, ptFrameHeader->size);
		if (ptFrameData->pu8ImageBuffer == NULL) {
			return CVI_FAILURE;
		}
	}

	for (CVI_U32 u32Idx = 0; u32Idx < MAX_WDR_FUSION_FRAMES; ++u32Idx) {
		ptFrameData->stFrameInfo.pau8FrameAddr[u32Idx] = NULL;
		ptFrameData->stFrameInfo.u32FrameSize[u32Idx] = 0;
	}

	ptFrameData->pu8RawInfo = (CVI_U8 *)calloc(RAW_INFO_BUFFER_SIZE, sizeof(CVI_U8));
	if (ptFrameData->pu8RawInfo == NULL) {
		return CVI_FAILURE;
	}

	ptFrameData->pu8RegDump = (CVI_U8 *)calloc(REG_DUMP_BUFFER_SIZE, sizeof(CVI_U8));
	if (ptFrameData->pu8RegDump == NULL) {
		return CVI_FAILURE;
	}

	CVI_ISP_GetAELogBufSize(0, &u32Temp);
	u32AELogBufSize = MULTIPLE_4(u32Temp);
	if (u32AELogBufSize == 0)
		u32AELogBufSize = 4;
	/*
	 * Guard against calloc(0); real size is determined later when
	 * AE_GetLogBuf lazily creates the buffer.
	 */
	ptFrameData->pu8AELogBuffer = (CVI_U8 *)calloc(u32AELogBufSize, sizeof(CVI_U8));
	if (ptFrameData->pu8AELogBuffer == NULL) {
		return CVI_FAILURE;
	}

	u32AWBLogBufSize = MULTIPLE_4(AWB_SNAP_LOG_BUFF_SIZE);
	ptFrameData->pu8AWBLogBuffer = (CVI_U8 *)calloc(u32AWBLogBufSize, sizeof(CVI_U8));
	if (ptFrameData->pu8AWBLogBuffer == NULL) {
		return CVI_FAILURE;
	}

	TRAWHeader *pstRAWHeader = ptFrameData->pstRAWHeader;

	for (CVI_U32 u32FrameIdx = 0; u32FrameIdx < u32TotalFrames; ++u32FrameIdx, pstRAWHeader++) {
		pstRAWHeader->numFrame		= u32TotalFrames;
		pstRAWHeader->cropWidth		= u32CropWidth;
		pstRAWHeader->cropHeight	= u32CropHeight;
		pstRAWHeader->stride[0]		= ptFrameHeader->stride[0];
		pstRAWHeader->stride[1]		= ptFrameHeader->stride[1];
		pstRAWHeader->stride[2]		= ptFrameHeader->stride[2];
		pstRAWHeader->curFrame		= u32FrameIdx;
		pstRAWHeader->bayerID		= ptFrameHeader->bayerID;
		pstRAWHeader->compress		= ptFrameHeader->compress;
		pstRAWHeader->fusionFrame	= ptFrameHeader->fusionFrame;
	}

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_UpdateRAWHeader(TFrameData *ptFrameData)
{
	CVI_S32					ViPipe = ptFrameData->stFrameInfo.ViPipe;

	ISP_EXP_INFO_S			stExpInfo;
	ISP_WB_INFO_S			stWBInfo;
	ISP_INNER_STATE_INFO_S	stInnerStateInfo;

	if (CVI_ISP_QueryExposureInfo(ViPipe, &stExpInfo) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_ISP_QueryExposureInfo fail");
		return CVI_FAILURE;
	}

	if (CVI_ISP_QueryWBInfo(ViPipe, &stWBInfo) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_ISP_QueryWBInfo fail");
		return CVI_FAILURE;
	}

	if (CVI_ISP_QueryInnerStateInfo(ViPipe, &stInnerStateInfo) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_ISP_QueryInnerStateInfo fail");
		return CVI_FAILURE;
	}

	TRAWHeader *pstRAWHeader = ptFrameData->pstRAWHeader;

	for (CVI_U32 u32FrameIdx = 0; u32FrameIdx < ptFrameData->u32TotalFrames; ++u32FrameIdx, pstRAWHeader++) {
		pstRAWHeader->exposure[0]		= stExpInfo.u32LongExpTime;
		pstRAWHeader->exposure[1]		= stExpInfo.u32ShortExpTime;
		pstRAWHeader->exposure[2]		= 0;
		pstRAWHeader->exposure[3]		= 0;
		pstRAWHeader->exposureRatio		= stExpInfo.u32WDRExpRatio;
		pstRAWHeader->ispDGain			= stExpInfo.u32ISPDGain;
		pstRAWHeader->iso				= stExpInfo.u32ISO;
		pstRAWHeader->colorTemp			= stWBInfo.u16ColorTemp;
		pstRAWHeader->wbRGain			= stWBInfo.u16Rgain;
		pstRAWHeader->wbBGain			= stWBInfo.u16Bgain;

		for (CVI_U32 u32CCMIdx = 0; u32CCMIdx < 9; ++u32CCMIdx) {
			pstRAWHeader->ccm[u32CCMIdx] = stInnerStateInfo.ccm[u32CCMIdx];
		}

		pstRAWHeader->blcOffset[0]		= stInnerStateInfo.blcOffsetR;
		pstRAWHeader->blcOffset[1]		= stInnerStateInfo.blcOffsetGr;
		pstRAWHeader->blcOffset[2]		= stInnerStateInfo.blcOffsetGb;
		pstRAWHeader->blcOffset[3]		= stInnerStateInfo.blcOffsetB;
		pstRAWHeader->blcGain[0]		= stInnerStateInfo.blcDgainR;
		pstRAWHeader->blcGain[1]		= stInnerStateInfo.blcDgainGr;
		pstRAWHeader->blcGain[2]		= stInnerStateInfo.blcDgainGb;
		pstRAWHeader->blcGain[3]		= stInnerStateInfo.blcDgainB;
	}

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_GetMultiplyYUV(TISPD2Session *ptSession, CVI_U32 u32TotalFrames)
{
	TFrameData          *ptFrameData = &(ptSession->tFrameData);
	TGetFrameInfo		*ptFrameInfo = &(ptFrameData->stFrameInfo);
	VIDEO_FRAME_INFO_S	*ptVideoFrame = ptFrameData->astVideoFrame;
	TYUVHeader			*ptYUVHeader = ptFrameData->pstYUVHeader;
	CVI_VOID			*pvVirAddr = NULL;

	EImageSource		eImageSrc;
	CVI_U32				u32BufOffset;
	CVI_S32				ViPipe, ViChn, VpssGrp, VpssChn;
	CVI_S32				s32Ret;

	eImageSrc		= ptFrameInfo->eImageSrc;
	ViPipe			= ptFrameInfo->ViPipe;
	ViChn			= ptFrameInfo->ViChn;
	VpssGrp			= ptFrameInfo->VpssGrp;
	VpssChn			= ptFrameInfo->VpssChn;
	u32BufOffset	= 0;

	ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "GetMultiplyYUV Source (%d, 0:VI, 1:VPSS), FrameCounts : %u\n"
		"VIPipe: %d, VIChn: %d, VPSSGrp: %d, VPSSChn: %d",
		eImageSrc, u32TotalFrames, ViPipe, ViChn, VpssGrp, VpssChn);

	for (CVI_U32 u32FrameIdx = 0; u32FrameIdx < u32TotalFrames; ++u32FrameIdx, ptYUVHeader++) {
		s32Ret = CVI_FAILURE;

		if (ptFrameInfo->bGetRawReplayYuv) {
			if (eImageSrc == IMAGE_FROM_VI) {
				s32Ret = CVI_ISPD2_GetRawReplayYuv(&(ptSession->tRawReplayHandle),
					ptFrameInfo->u8GetRawReplayYuvId,
					0, ViPipe, ViChn, ptVideoFrame);
			} else if (eImageSrc == IMAGE_FROM_VPSS) {
				s32Ret = CVI_ISPD2_GetRawReplayYuv(&(ptSession->tRawReplayHandle),
					ptFrameInfo->u8GetRawReplayYuvId,
					1, VpssGrp, VpssChn, ptVideoFrame);
			}
		} else {
			if (eImageSrc == IMAGE_FROM_VI) {
				s32Ret = CVI_VI_GetChnFrame(ViPipe, ViChn, ptVideoFrame, MAX_GET_FRAME_TIMEOUT);
			} else if (eImageSrc == IMAGE_FROM_VPSS) {
				s32Ret = CVI_VPSS_GetChnFrame(VpssGrp, VpssChn, ptVideoFrame, MAX_GET_FRAME_TIMEOUT);
			}
		}

		if (s32Ret != CVI_SUCCESS) {
			ISP_DAEMON2_DEBUG(LOG_ERR, "GetChnFrame fail (timeout)");
			return CVI_FAILURE;
		}

		CVI_U32 u32MemoryBufSize;

		u32MemoryBufSize = ptVideoFrame->stVFrame.u32Length[0]
			+ ptVideoFrame->stVFrame.u32Length[1]
			+ ptVideoFrame->stVFrame.u32Length[2];

		pvVirAddr = CVI_SYS_Mmap(ptVideoFrame->stVFrame.u64PhyAddr[0], u32MemoryBufSize);
		if (pvVirAddr == NULL) {
			return CVI_FAILURE;
		}

		CVI_SYS_IonInvalidateCache(ptVideoFrame->stVFrame.u64PhyAddr[0], pvVirAddr, u32MemoryBufSize);

		if (ptFrameData->bTightlyMode) {
			memcpy(ptFrameData->pu8ImageBuffer + u32BufOffset, pvVirAddr, u32MemoryBufSize);
			u32BufOffset += u32MemoryBufSize;

			CVI_SYS_Munmap(pvVirAddr, u32MemoryBufSize);

			if (eImageSrc == IMAGE_FROM_VI) {
				s32Ret = CVI_VI_ReleaseChnFrame(ViPipe, ViChn, ptVideoFrame);
			} else if (eImageSrc == IMAGE_FROM_VPSS) {
				s32Ret = CVI_VPSS_ReleaseChnFrame(VpssGrp, VpssChn, ptVideoFrame);
			}
			if (s32Ret != CVI_SUCCESS) {
				ISP_DAEMON2_DEBUG(LOG_ERR, "ReleaseChnFrame fail");
				return CVI_FAILURE;
			}
			ptYUVHeader->size = u32MemoryBufSize;
		} else {
			ptYUVHeader->size = u32MemoryBufSize;
			ptFrameInfo->pau8FrameAddr[0] = (CVI_U8 *)pvVirAddr;
			ptFrameInfo->u32FrameSize[0] = u32MemoryBufSize;

			for (CVI_U32 u32Idx = 1; u32Idx < MAX_WDR_FUSION_FRAMES; ++u32Idx) {
				ptFrameInfo->pau8FrameAddr[u32Idx] = CVI_NULL;
				ptFrameInfo->u32FrameSize[u32Idx] = 0;
			}
		}

		ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "Frame#: %u / %u", u32FrameIdx, u32TotalFrames);
	}

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_GetMultiplyRAW_Kernel(TFrameData *ptFrameData, CVI_U32 u32TotalFrames)
{
	VIDEO_FRAME_INFO_S	*ptVideoFrame = ptFrameData->astVideoFrame;
	TGetFrameInfo		*ptFrameInfo = &(ptFrameData->stFrameInfo);
	TRAWHeader			*ptRAWHeader = ptFrameData->pstRAWHeader;
	VI_PIPE				ViPipe = ptFrameData->stFrameInfo.ViPipe;

	VI_DUMP_ATTR_S		stDumpAttr;
	CVI_U32				au32ExposureSize[MAX_WDR_FUSION_FRAMES];
	CVI_U32				u32FrameSize;
	CVI_U32				u32BufOffset;

	ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "GetMultiplyRAW Source: VIPipe: %d, TotalFrames: %u",
		ViPipe, u32TotalFrames);

	for (CVI_U32 u32Idx = 0; u32Idx < MAX_WDR_FUSION_FRAMES; ++u32Idx) {
		ptVideoFrame[u32Idx].stVFrame.enPixelFormat = PIXEL_FORMAT_RGB_BAYER_12BPP;
		au32ExposureSize[u32Idx] = 0;
	}

	stDumpAttr.bEnable		= 1;
	stDumpAttr.u32Depth		= 0;
	stDumpAttr.enDumpType	= VI_DUMP_TYPE_RAW;
	if (CVI_VI_SetPipeDumpAttr(ViPipe, &stDumpAttr) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_VI_SetPipeDumpAttr fail");
		return CVI_FAILURE;
	}

	u32BufOffset = 0;

	for (CVI_U32 u32FrameIdx = 0; u32FrameIdx < u32TotalFrames; ++u32FrameIdx, ptRAWHeader++) {
		if (CVI_VI_GetPipeFrame(ViPipe, ptVideoFrame, MAX_GET_FRAME_TIMEOUT) != CVI_SUCCESS) {
			ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_VI_GetPipeFrame fail (timeout)");
			return CVI_FAILURE;
		}

		for (CVI_U32 u32Idx = 0; u32Idx < ptRAWHeader->fusionFrame; ++u32Idx) {
			if (u32Idx > 0) {
				u32FrameIdx++;
				ptRAWHeader++;
			}

			ptRAWHeader->compress	= ptVideoFrame[u32Idx].stVFrame.enCompressMode;
			ptRAWHeader->width		= ptVideoFrame[u32Idx].stVFrame.u32Width;
			ptRAWHeader->height		= ptVideoFrame[u32Idx].stVFrame.u32Height;
			ptRAWHeader->size		= ptVideoFrame[u32Idx].stVFrame.u32Length[0];
			ptRAWHeader->cropX		= ptVideoFrame[u32Idx].stVFrame.s16OffsetLeft;
			ptRAWHeader->cropY		= ptVideoFrame[u32Idx].stVFrame.s16OffsetTop;
			u32FrameSize			= ptVideoFrame[u32Idx].stVFrame.u32Length[0];

			if (u32FrameSize > ptFrameData->u32RawFrameSize) {
				ISP_DAEMON2_DEBUG_EX(LOG_ERR, "Frame size (%u) is larger than expected (%u)",
					u32FrameSize, ptFrameData->u32RawFrameSize);
				return CVI_FAILURE;
			}

			ptVideoFrame[u32Idx].stVFrame.pu8VirAddr[0] =
				(CVI_U8 *)CVI_SYS_Mmap(ptVideoFrame[u32Idx].stVFrame.u64PhyAddr[0],
										u32FrameSize);

			if (ptFrameData->bTightlyMode) {
				memcpy((void *)(ptFrameData->pu8ImageBuffer + u32BufOffset),
						(const void *)ptVideoFrame[u32Idx].stVFrame.pu8VirAddr[0],
						u32FrameSize);
				CVI_SYS_Munmap((void *)ptVideoFrame[u32Idx].stVFrame.pu8VirAddr[0],
								u32FrameSize);
				u32BufOffset += u32FrameSize;
			} else {
				ptFrameInfo->pau8FrameAddr[u32Idx] = ptVideoFrame[u32Idx].stVFrame.pu8VirAddr[0];
				ptFrameInfo->u32FrameSize[u32Idx] = u32FrameSize;
			}

			au32ExposureSize[u32Idx] = u32FrameSize;
		}

		if (ptFrameData->bTightlyMode) {
			if (CVI_VI_ReleasePipeFrame(ViPipe, ptVideoFrame) != CVI_SUCCESS) {
				ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_VI_ReleasePipeFrame fail");
				return CVI_FAILURE;
			}
		}

		usleep(33 * 1000);
		ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "Frame#: %u / %u, fusion frame = %u",
			u32FrameIdx, u32TotalFrames, ptRAWHeader->fusionFrame);
		for (CVI_U32 u32Idx = 0; u32Idx < ptRAWHeader->fusionFrame; ++u32Idx) {
			ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "Frame size (%u) : %u",
				u32Idx, au32ExposureSize[u32Idx]);
		}
	}

	UNUSED(au32ExposureSize);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_GetMultiplyRAW_ByCustomVBPool(TFrameData *ptFrameData, CVI_U32 u32TotalFrames)
{
	TRAWHeader	*pstRAWHeader = ptFrameData->pstRAWHeader;
	CVI_U32		u32FusionFrame = pstRAWHeader[0].fusionFrame;
	CVI_S32		s32Ret = CVI_SUCCESS;

	if ((!ptFrameData->bTightlyMode) && (u32TotalFrames > u32FusionFrame)) {
		ISP_DAEMON2_DEBUG_EX(LOG_WARNING,
			"GetMultiplyRAW doesn't support total frame (%u) > (%u) at non-tightly mode",
			u32TotalFrames, u32FusionFrame);
		return CVI_FAILURE;
	}

	ptFrameData->getRawVbPoolID = VB_INVALID_POOLID;

	VB_POOL_CONFIG_S	stVBPoolCfg = {0};

	stVBPoolCfg.u32BlkCnt = MIN(u32FusionFrame, MAX_WDR_FUSION_FRAMES);
	stVBPoolCfg.u32BlkSize = VI_GetRawBufferSize(
		pstRAWHeader[0].cropWidth, pstRAWHeader[0].cropHeight,
		PIXEL_FORMAT_RGB_BAYER_12BPP,
		(pstRAWHeader[0].compress != 0) ? COMPRESS_MODE_TILE : COMPRESS_MODE_NONE,
		DEFAULT_ALIGN,
		(pstRAWHeader[0].cropWidth > RAW_FRAME_TILE_MODE_WIDTH) ? CVI_TRUE : CVI_FALSE);

	ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "Create VB pool, BlkSize: %u, BlkCnt: %u,  WDR fusion frame: %u",
		stVBPoolCfg.u32BlkSize, stVBPoolCfg.u32BlkCnt, pstRAWHeader[0].fusionFrame);

	ptFrameData->getRawVbPoolID = CVI_VB_CreatePool(&stVBPoolCfg);
	if (ptFrameData->getRawVbPoolID == VB_INVALID_POOLID) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_VB_CreatePool fail");
		return CVI_FAILURE;
	}

	for (CVI_U32 i = 0; i < stVBPoolCfg.u32BlkCnt; ++i) {
		ptFrameData->getRawVbBlk[i] = VB_INVALID_HANDLE;
		ptFrameData->getRawVbBlk[i] = CVI_VB_GetBlock(ptFrameData->getRawVbPoolID, stVBPoolCfg.u32BlkSize);
		if (ptFrameData->getRawVbBlk[i] == VB_INVALID_HANDLE) {
			ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_VB_GetBlock fail");
			// release vb
			for (CVI_U32 j = 0; j < stVBPoolCfg.u32BlkCnt; ++j) {
				if (ptFrameData->getRawVbBlk[j] != VB_INVALID_HANDLE) {
					CVI_VB_ReleaseBlock(ptFrameData->getRawVbBlk[j]);
					ptFrameData->getRawVbBlk[j] = VB_INVALID_HANDLE;
				}
			}
			sleep(1);
			CVI_VB_DestroyPool(ptFrameData->getRawVbPoolID);
			ptFrameData->getRawVbPoolID = VB_INVALID_POOLID;
			return CVI_FAILURE;
		}
	}

	VIDEO_FRAME_INFO_S *ptVideoFrame = ptFrameData->astVideoFrame;

	for (CVI_U32 i = 0; i < stVBPoolCfg.u32BlkCnt; ++i) {
		ptVideoFrame[i].stVFrame.u64PhyAddr[0] = CVI_VB_Handle2PhysAddr(ptFrameData->getRawVbBlk[i]);
		ptVideoFrame[i].stVFrame.u32Length[0] = stVBPoolCfg.u32BlkSize;
	}

	s32Ret = CVI_ISPD2_GetMultiplyRAW_Kernel(ptFrameData, u32TotalFrames);

	if (ptFrameData->bTightlyMode) {
		for (CVI_U32 i = 0; i < stVBPoolCfg.u32BlkCnt; ++i) {
			if (ptFrameData->getRawVbBlk[i] != VB_INVALID_HANDLE) {
				CVI_VB_ReleaseBlock(ptFrameData->getRawVbBlk[i]);
				ptFrameData->getRawVbBlk[i] = VB_INVALID_HANDLE;
			}
		}
		if (ptFrameData->getRawVbPoolID != VB_INVALID_POOLID) {
			CVI_VB_DestroyPool(ptFrameData->getRawVbPoolID);
			ptFrameData->getRawVbPoolID = VB_INVALID_POOLID;
		}
	}

	return s32Ret;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_GetMultiplyRAW_ByUsingVPSSBuffer(TFrameData *ptFrameData, CVI_U32 u32TotalFrames)
{
	TRAWHeader	*pstRAWHeader = ptFrameData->pstRAWHeader;
	CVI_U32		u32FusionFrame = pstRAWHeader[0].fusionFrame;
	CVI_S32		s32Ret = CVI_SUCCESS;

	if ((!ptFrameData->bTightlyMode) && (u32TotalFrames > u32FusionFrame)) {
		ISP_DAEMON2_DEBUG_EX(LOG_WARNING,
			"GetMultiplyRAW doesn't support total frame (%u) > (%u) at non-tightly mode",
			u32TotalFrames, u32FusionFrame);
		return CVI_FAILURE;
	}

	VIDEO_FRAME_INFO_S	*ptVideoFrame = ptFrameData->astVideoFrame;
	VIDEO_FRAME_INFO_S	*ptVPSSVideoFrame = ptFrameData->astVpssVideoFrame;
	TGetFrameInfo		*ptFrameInfo = &(ptFrameData->stFrameInfo);

	CVI_S32		VpssGrp, VpssChn;
	CVI_U32		u32GetFrameCount;

	VpssGrp = ptFrameInfo->VpssGrp;
	VpssChn = ptFrameInfo->VpssChn;

	u32GetFrameCount = 0;
	do {
		s32Ret = CVI_VPSS_GetChnFrame(VpssGrp, VpssChn, ptVideoFrame, MAX_GET_FRAME_TIMEOUT);
		if (s32Ret != CVI_SUCCESS) {
			ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_VPSS_GetChnFrame for LE fail");
		}

		u32GetFrameCount++;
	} while ((s32Ret != CVI_SUCCESS) && (u32GetFrameCount < 3));

	if (s32Ret != CVI_SUCCESS) {
		return CVI_FAILURE;
	}

	memcpy(&(ptVPSSVideoFrame[0]), &(ptVideoFrame[0]), sizeof(VIDEO_FRAME_INFO_S));

	ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "VPSS Chn Frame : Length : %u, %u, %u",
		ptVideoFrame[0].stVFrame.u32Length[0],
		ptVideoFrame[0].stVFrame.u32Length[1],
		ptVideoFrame[0].stVFrame.u32Length[2]);

	ptVideoFrame[0].stVFrame.u32Length[0] = ptVideoFrame[0].stVFrame.u32Length[0]
		+ ptVideoFrame[0].stVFrame.u32Length[1] + ptVideoFrame[0].stVFrame.u32Length[2];

#ifdef USE_TWO_YUV_FRAME
	if (pstRAWHeader[0].fusionFrame > 1) {
		u32GetFrameCount = 0;
		do {
			s32Ret = CVI_VPSS_GetChnFrame(VpssGrp, VpssChn, &(ptVideoFrame[1]), MAX_GET_FRAME_TIMEOUT);
			if (s32Ret != CVI_SUCCESS) {
				ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_VPSS_GetChnFrame for SE fail");
			}

			u32GetFrameCount++;
		} while ((s32Ret != CVI_SUCCESS) && (u32GetFrameCount < 3));

		if (s32Ret != CVI_SUCCESS) {
			if (ptVPSSVideoFrame[0].stVFrame.u64PhyAddr[0] != 0) {
				if (CVI_VPSS_ReleaseChnFrame(VpssGrp, VpssChn, &(ptVPSSVideoFrame[0])) != CVI_SUCCESS) {
					ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_VPSS_ReleaseChnFrame for LE fail");
				}
			}

			memset(ptVideoFrame, 0, 2 * sizeof(VIDEO_FRAME_INFO_S));
			memset(ptVPSSVideoFrame, 0, 2 * sizeof(VIDEO_FRAME_INFO_S));

			return CVI_FAILURE;
		}

		memcpy(&(ptVPSSVideoFrame[1]), &(ptVideoFrame[1]), sizeof(VIDEO_FRAME_INFO_S));
	}
#else
	if (u32FusionFrame > 1) {
		if (ptVideoFrame[0].stVFrame.u32Length[0] >= (pstRAWHeader[0].size * u32FusionFrame)) {
			// fusion header value is untrusted: clamp so the split loop below
			// can never walk past the MAX_WDR_FUSION_FRAMES-sized frame arrays
			CVI_U32 u32FusionFrames = MIN(u32FusionFrame, MAX_WDR_FUSION_FRAMES);
			CVI_U32 u32PerFrameSize = ptVideoFrame[0].stVFrame.u32Length[0] / u32FusionFrames;

			ptVideoFrame[0].stVFrame.u32Length[0] = u32PerFrameSize;

			for (CVI_U32 u32Idx = 1; u32Idx < u32FusionFrames; ++u32Idx) {
				ptVideoFrame[u32Idx].stVFrame.u32Length[0] = u32PerFrameSize;
				ptVideoFrame[u32Idx].stVFrame.u64PhyAddr[0] =
					ptVideoFrame[0].stVFrame.u64PhyAddr[0] + (u32PerFrameSize * u32Idx);

				memcpy(&ptVPSSVideoFrame[u32Idx], &ptVideoFrame[u32Idx], sizeof(VIDEO_FRAME_INFO_S));
			}
		} else {
			ISP_DAEMON2_DEBUG_EX(LOG_WARNING,
				"GetMultiplyRAW (VPSS buffer), YUV buffer < sum(%d fusion frames)",
				pstRAWHeader[0].fusionFrame);

			if (ptVPSSVideoFrame[0].stVFrame.u64PhyAddr[0] != 0) {
				if (CVI_VPSS_ReleaseChnFrame(VpssGrp, VpssChn, ptVPSSVideoFrame) != CVI_SUCCESS) {
					ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_VPSS_ReleaseChnFrame for LE fail");
				}
			}

			memset(ptVideoFrame, 0, sizeof(VIDEO_FRAME_INFO_S) * MAX_WDR_FUSION_FRAMES);
			memset(ptVPSSVideoFrame, 0, sizeof(VIDEO_FRAME_INFO_S) * MAX_WDR_FUSION_FRAMES);

			return CVI_FAILURE;
		}
	}
#endif // USE_TWO_YUV_FRAME

	sleep(1);

	s32Ret = CVI_ISPD2_GetMultiplyRAW_Kernel(ptFrameData, u32TotalFrames);

	if (ptFrameData->bTightlyMode) {
		if (ptVPSSVideoFrame[0].stVFrame.u64PhyAddr[0] != 0) {
			s32Ret = CVI_VPSS_ReleaseChnFrame(VpssGrp, VpssChn, &(ptVPSSVideoFrame[0]));
		}
#ifdef USE_TWO_YUV_FRAME
		if (ptVPSSVideoFrame[1].stVFrame.u64PhyAddr[0] != 0) {
			s32Ret = CVI_VPSS_ReleaseChnFrame(VpssGrp, VpssChn, &(ptVPSSVideoFrame[1]));
		}
#endif // USE_TWO_YUV_FRAME
		if (s32Ret != CVI_SUCCESS) {
			ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_VPSS_ReleaseChnFrame fail");
		}

		memset(ptVideoFrame, 0, sizeof(VIDEO_FRAME_INFO_S) * MAX_WDR_FUSION_FRAMES);
		memset(ptVPSSVideoFrame, 0, sizeof(VIDEO_FRAME_INFO_S) * MAX_WDR_FUSION_FRAMES);
	}

	return s32Ret;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_GetMultiplyRAW(TFrameData *ptFrameData, CVI_U32 u32TotalFrames)
{
	memset(ptFrameData->astVideoFrame, 0, sizeof(VIDEO_FRAME_INFO_S) * MAX_WDR_FUSION_FRAMES);
	memset(ptFrameData->astVpssVideoFrame, 0, sizeof(VIDEO_FRAME_INFO_S) * MAX_WDR_FUSION_FRAMES);

	if (CVI_ISPD2_GetMultiplyRAW_Kernel(ptFrameData, u32TotalFrames) == CVI_SUCCESS) {
		return CVI_SUCCESS;
	}

	ISP_DAEMON2_DEBUG(LOG_INFO, "GetMultiplyRAW (system buffer) fail. Try use create VB pool mode");

	if (CVI_ISPD2_GetMultiplyRAW_ByCustomVBPool(ptFrameData, u32TotalFrames) == CVI_SUCCESS) {
		return CVI_SUCCESS;
	}

	ISP_DAEMON2_DEBUG(LOG_INFO, "GetMultiplyRAW (custom VB pool) fail. Try use VPSS frame buffer mode");

	if (CVI_ISPD2_GetMultiplyRAW_ByUsingVPSSBuffer(ptFrameData, u32TotalFrames) == CVI_SUCCESS) {
		return CVI_SUCCESS;
	}

	return CVI_FAILURE;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_BinaryData_WriteDataToDestination(int iFd,
	CVI_VOID *pvData, CVI_U32 u32DataLen, CVI_U32 u32PartialLen)
{
	CVI_VOID	*pvDataAddr = pvData;
	CVI_U32		u32WriteLen = 0;
	ssize_t		lWriteLen = 0;

	while (u32WriteLen < u32DataLen) {
		CVI_U32 u32WriteDataLen = MIN(u32DataLen - u32WriteLen, u32PartialLen);

		// printf("Write Data To Dest : %d + %d/%d\n", u32WriteLen, u32PartialLen, u32DataLen);

		lWriteLen = send(iFd, pvDataAddr + u32WriteLen, u32WriteDataLen, MSG_NOSIGNAL);
		if ((lWriteLen == -1) && (errno == ENOTSOCK)) {
			// non-socket fd (uart tty): plain write, a tty never raises SIGPIPE
			lWriteLen = write(iFd, pvDataAddr + u32WriteLen, u32WriteDataLen);
		}
		if (lWriteLen >= 0) {
			u32WriteLen += lWriteLen;
		} else {
			if ((lWriteLen == -1) && (errno == EAGAIN)) {
				usleep(1000);
				// printf("EAGAIN\n");
				continue;
			} else {
				ISP_DAEMON2_DEBUG_EX(LOG_WARNING, "Write partial data to socket fail (%d)\"%s\"",
					errno, strerror(errno));
				return CVI_FAILURE;
			}
		}
	}

	// UNUSED(iFd);
	// UNUSED(pvDataAddr);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_BinaryData_WriteNONEDataToDestination(int iFd)
{
	CVI_S32		s32Ret = CVI_SUCCESS;

	char		szNoneStrings[8];

	snprintf(szNoneStrings, 8, "NONE");

	if (CVI_ISPD2_BinaryData_WriteDataToDestination(iFd,
		(CVI_VOID *)szNoneStrings, strlen(szNoneStrings),
		MAX_TCP_DATA_SIZE_PER_TRANSMIT) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Write data to socket fail");
		s32Ret = CVI_FAILURE;
	}

	return s32Ret;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_BinaryData_ExportSingleYUVFrame(int iFd, TISPD2Session *ptSession)
{
	TFrameData		*ptFrameData = &(ptSession->tFrameData);
	TYUVHeader		*pstYUVHeader = NULL;

	CVI_U32			u32CurFrame, u32TotalFrames, u32HeadLen;

	u32CurFrame		= ptFrameData->u32CurFrame;
	u32TotalFrames	= ptFrameData->u32TotalFrames;
	u32HeadLen		= sizeof(TYUVHeader);

	if ((u32CurFrame >= u32TotalFrames) || (ptFrameData->pstYUVHeader == NULL)) {
		ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "Frame index error (%u >= %u) or Null YUVHeader",
			u32CurFrame, u32TotalFrames);
		if (CVI_ISPD2_BinaryData_WriteNONEDataToDestination(iFd) != CVI_SUCCESS) {
			return CVI_FAILURE;
		}
		return CVI_SUCCESS;
	}

	pstYUVHeader	= ptFrameData->pstYUVHeader;

	ISP_DAEMON2_DEBUG_EX(LOG_INFO, "YUV Image (tightly:%d)\n"
		"header: %u\nimage: %u\ninfo: %ux%u, (%u, %u, %u)",
		ptFrameData->bTightlyMode,
		u32HeadLen, pstYUVHeader->size,
		pstYUVHeader->width, pstYUVHeader->height,
		pstYUVHeader->stride[0], pstYUVHeader->stride[1], pstYUVHeader->stride[2]);

	if (ptFrameData->bTightlyMode) {
		if (ptFrameData->pu8ImageBuffer != NULL) {
			// header
			if (CVI_ISPD2_BinaryData_WriteDataToDestination(iFd,
				(CVI_VOID *)pstYUVHeader, u32HeadLen,
				MAX_TCP_DATA_SIZE_PER_TRANSMIT) != CVI_SUCCESS) {
				ISP_DAEMON2_DEBUG(LOG_ERR, "Write data to socket fail");
				return CVI_FAILURE;
			}
			// data
			if (CVI_ISPD2_BinaryData_WriteDataToDestination(iFd,
				(CVI_VOID *)ptFrameData->pu8ImageBuffer, pstYUVHeader->size,
				MAX_TCP_DATA_SIZE_PER_TRANSMIT) != CVI_SUCCESS) {
				ISP_DAEMON2_DEBUG(LOG_ERR, "Write data to socket fail");
				return CVI_FAILURE;
			}

			ptFrameData->u32CurFrame++;
		} else {
			if (CVI_ISPD2_BinaryData_WriteNONEDataToDestination(iFd) != CVI_SUCCESS) {
				return CVI_FAILURE;
			}
		}
	} else {
		if (ptFrameData->stFrameInfo.pau8FrameAddr[0] != NULL) {
			// header
			if (CVI_ISPD2_BinaryData_WriteDataToDestination(iFd,
				(CVI_VOID *)pstYUVHeader, u32HeadLen,
				MAX_TCP_DATA_SIZE_PER_TRANSMIT) != CVI_SUCCESS) {
				ISP_DAEMON2_DEBUG(LOG_ERR, "Write data to socket fail");
				return CVI_FAILURE;
			}
			// data
			if (CVI_ISPD2_BinaryData_WriteDataToDestination(iFd,
				(CVI_VOID *)ptFrameData->stFrameInfo.pau8FrameAddr[0], pstYUVHeader->size,
				MAX_TCP_DATA_SIZE_PER_TRANSMIT) != CVI_SUCCESS) {
				ISP_DAEMON2_DEBUG(LOG_ERR, "Write data to socket fail");
				return CVI_FAILURE;
			}

			ptFrameData->u32CurFrame++;
		} else {
			if (CVI_ISPD2_BinaryData_WriteNONEDataToDestination(iFd) != CVI_SUCCESS) {
				return CVI_FAILURE;
			}
		}
	}

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_BinaryData_ExportMultipleYUVFrame(int iFd, TISPD2Session *ptSession)
{
	TFrameData		*ptFrameData = &(ptSession->tFrameData);
	TYUVHeader		*pstYUVHeader = NULL;

	CVI_U32			u32CurFrame, u32TotalFrames, u32MemOffset, u32HeadLen;

	u32CurFrame		= ptFrameData->u32CurFrame;
	u32TotalFrames	= ptFrameData->u32TotalFrames;
	u32MemOffset	= ptFrameData->u32MemOffset;
	u32HeadLen		= sizeof(TYUVHeader);

	if ((u32CurFrame >= u32TotalFrames) || (ptFrameData->pstYUVHeader == NULL)) {
		ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "Frame index error (%u >= %u) or Null YUVHeader",
			u32CurFrame, u32TotalFrames);
		if (CVI_ISPD2_BinaryData_WriteNONEDataToDestination(iFd) != CVI_SUCCESS) {
			return CVI_FAILURE;
		}
		return CVI_SUCCESS;
	}

	pstYUVHeader	= ptFrameData->pstYUVHeader + u32CurFrame;

	ISP_DAEMON2_DEBUG_EX(LOG_INFO, "YUV Multiple Image (tightly:%d) (%u/%u, %u)\n"
		"header: %u\nimage: %u\ninfo: %ux%u, (%u, %u, %u)",
		ptFrameData->bTightlyMode, u32CurFrame, u32TotalFrames, u32MemOffset,
		u32HeadLen, pstYUVHeader->size,
		pstYUVHeader->width, pstYUVHeader->height,
		pstYUVHeader->stride[0], pstYUVHeader->stride[1], pstYUVHeader->stride[2]);

	if (ptFrameData->bTightlyMode) {
		if (ptFrameData->pu8ImageBuffer != NULL) {
			// header
			if (CVI_ISPD2_BinaryData_WriteDataToDestination(iFd,
				(CVI_VOID *)pstYUVHeader, u32HeadLen,
				MAX_TCP_DATA_SIZE_PER_TRANSMIT) != CVI_SUCCESS) {
				ISP_DAEMON2_DEBUG(LOG_ERR, "Write data to socket fail");
				return CVI_FAILURE;
			}
			// data
			if (CVI_ISPD2_BinaryData_WriteDataToDestination(iFd,
				(CVI_VOID *)(ptFrameData->pu8ImageBuffer + u32MemOffset), pstYUVHeader->size,
				MAX_TCP_DATA_SIZE_PER_TRANSMIT) != CVI_SUCCESS) {
				ISP_DAEMON2_DEBUG(LOG_ERR, "Write data to socket fail");
				return CVI_FAILURE;
			}

			ptFrameData->u32MemOffset += pstYUVHeader->size;
			ptFrameData->u32CurFrame++;
		} else {
			if (CVI_ISPD2_BinaryData_WriteNONEDataToDestination(iFd) != CVI_SUCCESS) {
				return CVI_FAILURE;
			}
		}
	} else {
		if (ptFrameData->stFrameInfo.pau8FrameAddr[0] != NULL) {
			// header
			if (CVI_ISPD2_BinaryData_WriteDataToDestination(iFd,
				(CVI_VOID *)pstYUVHeader, u32HeadLen,
				MAX_TCP_DATA_SIZE_PER_TRANSMIT) != CVI_SUCCESS) {
				ISP_DAEMON2_DEBUG(LOG_ERR, "Write data to socket fail");
				return CVI_FAILURE;
			}
			// data
			if (CVI_ISPD2_BinaryData_WriteDataToDestination(iFd,
				(CVI_VOID *)ptFrameData->stFrameInfo.pau8FrameAddr[0], pstYUVHeader->size,
				MAX_TCP_DATA_SIZE_PER_TRANSMIT) != CVI_SUCCESS) {
				ISP_DAEMON2_DEBUG(LOG_ERR, "Write data to socket fail");
				return CVI_FAILURE;
			}

			ptFrameData->u32CurFrame++;
		} else {
			if (CVI_ISPD2_BinaryData_WriteNONEDataToDestination(iFd) != CVI_SUCCESS) {
				return CVI_FAILURE;
			}
		}
	}

	return CVI_SUCCESS;
}

#ifdef DEBUG_DUMP_BINARY_FRAME_BUFFER
// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_WriteBufferToFile(const char *pszFilename, const CVI_VOID *pvBuffer, CVI_U32 u32BufferSize)
{
	FILE *pfFile = fopen(pszFilename, "w");
	CVI_S32 u32Ret = CVI_SUCCESS;

	if (pfFile == NULL) {
		printf("Open file for data write fail\n");
		return CVI_FAILURE;
	}

	size_t lWriteLen = 0;

	lWriteLen = fwrite(pvBuffer, sizeof(CVI_U8), u32BufferSize, pfFile);
	if ((CVI_U32)lWriteLen != u32BufferSize) {
		printf("Write data to file fail \"%s\" (%u != %u)\n",
			pszFilename, lWriteLen, u32BufferSize);

		u32Ret = CVI_FAILURE;
	}

	fclose(pfFile); pfFile = NULL;

	printf("Write data to file success \"%s\"\n", pszFilename);

	return u32Ret;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_WriteBufferToFile_EX(CVI_U32 u32FrameIdx, CVI_U32 u32TotalFrame,
	const CVI_VOID *pvBuffer, CVI_U32 u32BufferSize)
{
	char szFilename[128];

	snprintf(szFilename, 128, "/mnt/data/RAW_%u_%u.raw", u32FrameIdx, u32TotalFrame);

	return CVI_ISPD2_WriteBufferToFile(szFilename, pvBuffer, u32BufferSize);
}
#endif // DEBUG_DUMP_BINARY_FRAME_BUFFER

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_BinaryData_ExportMultipleRAWFrame(int iFd, TISPD2Session *ptSession)
{
	TFrameData		*ptFrameData = &(ptSession->tFrameData);
	TRAWHeader		*pstRAWHeader = NULL;

	CVI_U32			u32CurFrame, u32TotalFrames, u32MemOffset, u32HeadLen;

	u32CurFrame		= ptFrameData->u32CurFrame;
	u32TotalFrames	= ptFrameData->u32TotalFrames;
	u32MemOffset	= ptFrameData->u32MemOffset;
	u32HeadLen		= sizeof(TRAWHeader);

	if ((u32CurFrame >= u32TotalFrames) || (ptFrameData->pstRAWHeader == NULL)) {
		ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "Frame index error (%u >= %u) or Null RAWHeader",
			u32CurFrame, u32TotalFrames);
		if (CVI_ISPD2_BinaryData_WriteNONEDataToDestination(iFd) != CVI_SUCCESS) {
			return CVI_FAILURE;
		}
		return CVI_SUCCESS;
	}

	pstRAWHeader	= ptFrameData->pstRAWHeader + u32CurFrame;

	ISP_DAEMON2_DEBUG_EX(LOG_INFO, "RAW Multiple Image (tightly:%d) (%u/%u, %u)\n"
		"header:%u\nimage:%u\ninfo: %ux%u, Crop: (%u, %u), %ux%u",
		ptFrameData->bTightlyMode, u32CurFrame, u32TotalFrames, u32MemOffset,
		u32HeadLen, pstRAWHeader->size,
		pstRAWHeader->width, pstRAWHeader->height,
		pstRAWHeader->cropX, pstRAWHeader->cropY,
		pstRAWHeader->cropWidth, pstRAWHeader->cropHeight);

	if (ptFrameData->bTightlyMode) {
		if (ptFrameData->pu8ImageBuffer != NULL) {
			// header
			if (CVI_ISPD2_BinaryData_WriteDataToDestination(iFd,
				(CVI_VOID *)pstRAWHeader, u32HeadLen,
				MAX_TCP_DATA_SIZE_PER_TRANSMIT) != CVI_SUCCESS) {
				ISP_DAEMON2_DEBUG(LOG_ERR, "Write data to socket fail");
				return CVI_FAILURE;
			}
			// data
			if (CVI_ISPD2_BinaryData_WriteDataToDestination(iFd,
				(CVI_VOID *)(ptFrameData->pu8ImageBuffer + u32MemOffset), pstRAWHeader->size,
				MAX_TCP_DATA_SIZE_PER_TRANSMIT) != CVI_SUCCESS) {
				ISP_DAEMON2_DEBUG(LOG_ERR, "Write data to socket fail");
				return CVI_FAILURE;
			}

#ifdef DEBUG_DUMP_BINARY_FRAME_BUFFER
			CVI_ISPD2_WriteBufferToFile_EX(u32CurFrame, u32TotalFrames,
				(const CVI_VOID *)(ptFrameData->pu8ImageBuffer + u32MemOffset),
				pstRAWHeader->size);
#endif // DEBUG_DUMP_BINARY_FRAME_BUFFER

			ptFrameData->u32MemOffset += pstRAWHeader->size;
			ptFrameData->u32CurFrame++;
		} else {
			if (CVI_ISPD2_BinaryData_WriteNONEDataToDestination(iFd) != CVI_SUCCESS) {
				return CVI_FAILURE;
			}
		}
	} else {
		CVI_U32 u32NonTightlyIndex = (u32CurFrame < pstRAWHeader->fusionFrame) ?
			u32CurFrame : 0;

		if (ptFrameData->stFrameInfo.pau8FrameAddr[u32NonTightlyIndex] != NULL) {
			// header
			if (CVI_ISPD2_BinaryData_WriteDataToDestination(iFd,
				(CVI_VOID *)pstRAWHeader, u32HeadLen,
				MAX_TCP_DATA_SIZE_PER_TRANSMIT) != CVI_SUCCESS) {
				ISP_DAEMON2_DEBUG(LOG_ERR, "Write data to socket fail");
				return CVI_FAILURE;
			}
			// data
			if (CVI_ISPD2_BinaryData_WriteDataToDestination(iFd,
				(CVI_VOID *)ptFrameData->stFrameInfo.pau8FrameAddr[u32NonTightlyIndex],
				pstRAWHeader->size,
				MAX_TCP_DATA_SIZE_PER_TRANSMIT) != CVI_SUCCESS) {
				ISP_DAEMON2_DEBUG(LOG_ERR, "Write data to socket fail");
				return CVI_FAILURE;
			}

#ifdef DEBUG_DUMP_BINARY_FRAME_BUFFER
			CVI_ISPD2_WriteBufferToFile_EX(u32CurFrame, u32TotalFrames,
				(const CVI_VOID *)(ptFrameData->stFrameInfo.pau8FrameAddr[u32NonTightlyIndex]),
				pstRAWHeader->size);
#endif // DEBUG_DUMP_BINARY_FRAME_BUFFER

			ptFrameData->u32CurFrame++;
		} else {
			if (CVI_ISPD2_BinaryData_WriteNONEDataToDestination(iFd) != CVI_SUCCESS) {
				return CVI_FAILURE;
			}
		}
	}

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_BinaryData_ExportAEBinData(int iFd, TISPD2Session *ptSession)
{
	TBinaryData	*ptBinData = &(ptSession->tAEBinData);

	ISP_DAEMON2_DEBUG_EX(LOG_INFO, "AE bin data Info: %u", ptBinData->u32Size);

	if ((ptBinData->pu8Buffer) && (ptBinData->u32Size > 0)) {
		if (CVI_ISPD2_BinaryData_WriteDataToDestination(iFd,
			(CVI_VOID *)ptBinData->pu8Buffer,
			ptBinData->u32Size,
			MAX_TCP_DATA_SIZE_PER_TRANSMIT) != CVI_SUCCESS) {
			ISP_DAEMON2_DEBUG(LOG_ERR, "Write data to socket fail");
			return CVI_FAILURE;
		}
	} else {
		if (CVI_ISPD2_BinaryData_WriteNONEDataToDestination(iFd) != CVI_SUCCESS) {
			return CVI_FAILURE;
		}
	}

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_BinaryData_ExportAWBBinData(int iFd, TISPD2Session *ptSession)
{
	TBinaryData	*ptBinData = &(ptSession->tAWBBinData);

	ISP_DAEMON2_DEBUG_EX(LOG_INFO, "AWB bin data Info: %u", ptBinData->u32Size);

	if ((ptBinData->pu8Buffer) && (ptBinData->u32Size > 0)) {
		if (CVI_ISPD2_BinaryData_WriteDataToDestination(iFd,
			(CVI_VOID *)ptBinData->pu8Buffer,
			ptBinData->u32Size,
			MAX_TCP_DATA_SIZE_PER_TRANSMIT) != CVI_SUCCESS) {
			ISP_DAEMON2_DEBUG(LOG_ERR, "Write data to socket fail");
			return CVI_FAILURE;
		}
	} else {
		if (CVI_ISPD2_BinaryData_WriteNONEDataToDestination(iFd) != CVI_SUCCESS) {
			return CVI_FAILURE;
		}
	}

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_BinaryData_ExportTuningBinData(int iFd, TISPD2Session *ptSession)
{
	TBinaryData *ptBinaryData = &(ptSession->tBinaryOutData);

	if (ptBinaryData->eDataType != EBINARYDATA_TUNING_BIN_DATA) {
		if (CVI_ISPD2_BinaryData_WriteNONEDataToDestination(iFd) != CVI_SUCCESS) {
			return CVI_FAILURE;
		}

		// NONE marker already sent: returning would keep the wire stream aligned
		return CVI_SUCCESS;
	}

	ISP_DAEMON2_DEBUG_EX(LOG_INFO, "Tuning bin data Info: %u", ptBinaryData->u32Size);

	if ((ptBinaryData->pu8Buffer) && (ptBinaryData->u32Size > 0)) {
		if (CVI_ISPD2_BinaryData_WriteDataToDestination(iFd,
			(CVI_VOID *)ptBinaryData->pu8Buffer,
			ptBinaryData->u32Size,
			MAX_TCP_DATA_SIZE_PER_TRANSMIT) != CVI_SUCCESS) {
			ISP_DAEMON2_DEBUG(LOG_ERR, "Write data to socket fail");
			return CVI_FAILURE;
		}
	} else {
		if (CVI_ISPD2_BinaryData_WriteNONEDataToDestination(iFd) != CVI_SUCCESS) {
			return CVI_FAILURE;
		}
	}

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_BinaryData_ExportToolDefinitionData(int iFd, TISPD2Session *ptSession)
{
	TBinaryData *ptBinaryData = &(ptSession->tBinaryOutData);

	if (ptBinaryData->eDataType != EBINARYDATA_TOOL_DEFINITION_DATA) {
		if (CVI_ISPD2_BinaryData_WriteNONEDataToDestination(iFd) != CVI_SUCCESS) {
			return CVI_FAILURE;
		}

		// NONE marker already sent: returning would keep the wire stream aligned
		return CVI_SUCCESS;
	}

	ISP_DAEMON2_DEBUG_EX(LOG_INFO, "Tool definition data Info: %u", ptBinaryData->u32Size);

	if ((ptBinaryData->pu8Buffer) && (ptBinaryData->u32Size > 0)) {
		if (CVI_ISPD2_BinaryData_WriteDataToDestination(iFd,
			(CVI_VOID *)ptBinaryData->pu8Buffer,
			ptBinaryData->u32Size,
			MAX_TCP_DATA_SIZE_PER_TRANSMIT) != CVI_SUCCESS) {
			ISP_DAEMON2_DEBUG(LOG_ERR, "Write data to socket fail");
			return CVI_FAILURE;
		}
	} else {
		if (CVI_ISPD2_BinaryData_WriteNONEDataToDestination(iFd) != CVI_SUCCESS) {
			return CVI_FAILURE;
		}
	}

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
// CVI_ISP_GetMmapStsData: latched mo map snapshot, [16B hdr][2bpp data]
// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_BinaryData_ExportMoMapData(int iFd, TISPD2Session *ptSession)
{
	TBinaryData *ptBinaryData = &(ptSession->tMmapStsData);

	if ((ptBinaryData->eDataType != EBINARYDATA_MO_MAP_DATA) ||
		(ptBinaryData->pu8Buffer == NULL) || (ptBinaryData->u32Size == 0)) {
		// nothing latched (GetMmapSts failed or was never called): keep the
		// wire aligned with the usual NONE marker
		if (CVI_ISPD2_BinaryData_WriteNONEDataToDestination(iFd) != CVI_SUCCESS) {
			return CVI_FAILURE;
		}

		return CVI_SUCCESS;
	}

	ISP_DAEMON2_DEBUG_EX(LOG_INFO, "Mo map snapshot data: %u bytes",
		ptBinaryData->u32Size);

	// header and 2bpp payload sit in one contiguous buffer, one write
	if (CVI_ISPD2_BinaryData_WriteDataToDestination(iFd,
		(CVI_VOID *)ptBinaryData->pu8Buffer, ptBinaryData->u32Size,
		MAX_TCP_DATA_SIZE_PER_TRANSMIT) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Write data to socket fail");
		return CVI_FAILURE;
	}

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_Handle_BinaryOut(int iFd, TISPD2Session *ptSession, TJSONRpcBinaryOut *ptBinaryInfo)
{
	if ((!ptBinaryInfo->bDataValid) || (ptBinaryInfo->pvData == NULL)) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "No binary data info. for transmit");
		return CVI_FAILURE;
	}

	// export context lives in the session of the connection being served:
	// filled by the export handler, consumed here in the same reader thread
	TExportDataInfo		*ptExportDataInfo = &(ptSession->tExportDataInfo);
	EBinaryContentType	eContentType = ptExportDataInfo->eContentType;
	CVI_S32				s32Ret = CVI_SUCCESS;

	if (eContentType == ECONTENTDATA_SINGLE_YUV_FRAME) {
		s32Ret = CVI_ISPD2_BinaryData_ExportSingleYUVFrame(iFd, ptSession);
	} else if (eContentType == ECONTENTDATA_MULTIPLE_YUV_FRAMES) {
		s32Ret = CVI_ISPD2_BinaryData_ExportMultipleYUVFrame(iFd, ptSession);
	} else if (eContentType == ECONTENTDATA_MULTIPLE_RAW_FRAMES) {
		s32Ret = CVI_ISPD2_BinaryData_ExportMultipleRAWFrame(iFd, ptSession);
	} else if (eContentType == ECONTENTDATA_AE_BIN_DATA) {
		s32Ret = CVI_ISPD2_BinaryData_ExportAEBinData(iFd, ptSession);
	} else if (eContentType == ECONTENTDATA_AWB_BIN_DATA) {
		s32Ret = CVI_ISPD2_BinaryData_ExportAWBBinData(iFd, ptSession);
	} else if (eContentType == ECONTENTDATA_TUNING_BIN_DATA) {
		s32Ret = CVI_ISPD2_BinaryData_ExportTuningBinData(iFd, ptSession);
	} else if (eContentType == ECONTENTDATA_TOOL_DEFINITION_DATA) {
		s32Ret = CVI_ISPD2_BinaryData_ExportToolDefinitionData(iFd, ptSession);
	} else if (eContentType == ECONTENTDATA_MO_MAP_DATA) {
		s32Ret = CVI_ISPD2_BinaryData_ExportMoMapData(iFd, ptSession);
	} else if (eContentType == ECONTENTDATA_NONE) {
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "No frame data in system");

		if (CVI_ISPD2_BinaryData_WriteNONEDataToDestination(iFd) != CVI_SUCCESS) {
			s32Ret = CVI_FAILURE;
		}
	}

	TFrameData		*ptFrameData = &(ptSession->tFrameData);

	// release frame data
	if (ptExportDataInfo->eReleaseMode & ERELEASE_FRAME_DATA_YES) {
		CVI_ISPD2_ReleaseFrameData(ptSession);
	} else if (ptExportDataInfo->eReleaseMode & ERELEASE_FRAME_DATA_CHECK_FRAMES) {
		if (ptFrameData->u32CurFrame >= ptFrameData->u32TotalFrames) {
			CVI_ISPD2_ReleaseFrameData(ptSession);
		}
	}

	// release ae bin data (tAEBinData)
	if (ptExportDataInfo->eReleaseMode & ERELEASE_BINARY_AE_BIN) {
		CVI_ISPD2_ReleaseBinaryData(&(ptSession->tAEBinData));
	}
	// release awb bin data (tAWBBinData)
	if (ptExportDataInfo->eReleaseMode & ERELEASE_BINARY_AWB_BIN) {
		CVI_ISPD2_ReleaseBinaryData(&(ptSession->tAWBBinData));
	}
	// release tuning data/tool definition data (share tBinaryOutData)
	if (ptExportDataInfo->eReleaseMode & ERELEASE_BINARY_OUT_DATA_YES) {
		CVI_ISPD2_ReleaseBinaryData(&(ptSession->tBinaryOutData));
	}
	// release latched mo map snapshot (tMmapStsData)
	if (ptExportDataInfo->eReleaseMode & ERELEASE_BINARY_MO_MAP_DATA) {
		CVI_ISPD2_ReleaseBinaryData(&(ptSession->tMmapStsData));
	}

	return s32Ret;
}

static CVI_S64 CVI_ISPD2_GetIonSizeInfo(const char *path)
{
	FILE *fd = NULL;
	char cmd[256] = {0};

	snprintf(cmd, 256, "cat %s", path);

	fd = popen(cmd, "r");

	if (fd == NULL) {
		ISP_DAEMON2_DEBUG_EX(LOG_ERR, "fail, popen: %s\n", cmd);
		return 0;
	}

	memset(cmd, 0, 128);

	fgets(cmd, 128, fd);

	pclose(fd);

	return atol(cmd);
}

CVI_S32 CVI_ISPD2_CBFunc_GetRawDumpMaxFrames(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPD2Session		*ptSession = ptContentIn->ptSession;
	CVI_S32				ViPipe = ptSession->s32ViPipe;
	CVI_U32				cropW = 0, cropH = 0;
	CVI_S32				s32Ret = CVI_SUCCESS;
	VI_DEV_ATTR_S		stDevAttr;
	VI_PIPE_ATTR_S		stPipeAttr;
	VI_CHN_ATTR_S		stChnAttr;
	CVI_U32				fullFrameSize, roiFrameSize;
	CVI_U32				frm_num;
	CVI_S64				total_mem = 0, alloc_mem = 0;
	CVI_S32				max_frame;

	if (ptContentIn->pParams) {
		GET_INT_FROM_JSON(ptContentIn->pParams, "/cropW", cropW, s32Ret);
		GET_INT_FROM_JSON(ptContentIn->pParams, "/cropH", cropH, s32Ret);
	}

	if ((CVI_VI_GetDevAttr(ViPipe, &stDevAttr) != CVI_SUCCESS)
		|| (CVI_VI_GetChnAttr(ViPipe, 0, &stChnAttr) != CVI_SUCCESS)
		|| (CVI_VI_GetPipeAttr(ViPipe, &stPipeAttr) != CVI_SUCCESS)) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Get VI dev/chn/pipe attr fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Get VI attr fail");
		return CVI_FAILURE;
	}

	if (stPipeAttr.enCompressMode == COMPRESS_MODE_NONE) {
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INVALID_REQUEST,
			"CompressMode error, must be compressed mode!");
		return CVI_FAILURE;
	}

	if ((cropW <= 0) || (cropW > stChnAttr.stSize.u32Width)
		|| (cropH <= 0) || (cropH > stChnAttr.stSize.u32Height)) {
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INVALID_PARAMS,
			"Invalid params!");
		return CVI_FAILURE;
	}

	frm_num = (stDevAttr.stWDRAttr.enWDRMode == WDR_MODE_2To1_LINE) ? 2 : 1;

	fullFrameSize = VI_GetRawBufferSize(stChnAttr.stSize.u32Width,
		stChnAttr.stSize.u32Height,
		PIXEL_FORMAT_RGB_BAYER_12BPP,
		stPipeAttr.enCompressMode,
		DEFAULT_ALIGN,
		CVI_FALSE);

	roiFrameSize = VI_GetRawBufferSize(cropW,
		cropH,
		PIXEL_FORMAT_RGB_BAYER_12BPP,
		stPipeAttr.enCompressMode,
		DEFAULT_ALIGN,
		CVI_FALSE);

	if ((fullFrameSize == 0) || (roiFrameSize == 0)) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Compute RAW frame size fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Compute RAW frame size fail");
		return CVI_FAILURE;
	}

	total_mem = CVI_ISPD2_GetIonSizeInfo("/sys/kernel/debug/ion/cvi_carveout_heap_dump/total_mem");
	alloc_mem = CVI_ISPD2_GetIonSizeInfo("/sys/kernel/debug/ion/cvi_carveout_heap_dump/alloc_mem");

	max_frame = (total_mem - alloc_mem - fullFrameSize * frm_num * 3) / (roiFrameSize * frm_num);
	max_frame = max_frame - frm_num * 3;

	JSONObject *pDataOut = ISPD2_json_object_new_object();

	SET_INT_TO_JSON("max frames", max_frame, pDataOut);

	ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);

	ptContentOut->s32StatusCode = JSONRPC_CODE_OK;

	UNUSED(s32Ret);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_GetSingleYUVFrame(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPD2Session		*ptSession = ptContentIn->ptSession;
	TFrameData			*ptFrameData = &(ptSession->tFrameData);
	TGetFrameInfo		*pstFrameInfo = &(ptFrameData->stFrameInfo);

	VI_VPSS_MODE_S		stVIVPSSMode;
	TVPSSAdjGroupInfo	stVPSSAdjGrp;
	TFrameHeader		stFrameHeader;
	CVI_BOOL			bSetVPSSDefault;
	CVI_S32				s32Ret, s32GetYUVRet;

	ptFrameData->bTightlyMode = CVI_FALSE;

	CVI_ISPD2_ReleaseFrameData(ptSession);

	pstFrameInfo->ViPipe = ptSession->s32ViPipe;
	pstFrameInfo->ViChn = ptSession->s32ViChn;
	pstFrameInfo->VpssGrp = ptSession->s32VpssGrp;
	pstFrameInfo->VpssChn = ptSession->s32VpssChn;
	pstFrameInfo->eImageSrc = IMAGE_FROM_VI;

	CVI_SYS_GetVIVPSSMode(&stVIVPSSMode);
	ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "VPSS mode (offline/online) : %d",
		stVIVPSSMode.aenMode[pstFrameInfo->ViPipe]);

	bSetVPSSDefault = CVI_FALSE;
	if ((stVIVPSSMode.aenMode[pstFrameInfo->ViPipe] == VI_OFFLINE_VPSS_ONLINE)
		|| (stVIVPSSMode.aenMode[pstFrameInfo->ViPipe] == VI_ONLINE_VPSS_ONLINE)) {
		pstFrameInfo->eImageSrc = IMAGE_FROM_VPSS;
		bSetVPSSDefault = CVI_TRUE;

		CVI_S32 s32DefaultBrightness, s32DefaultContrast, s32DefaultSaturation, s32DefaultHue;

		s32DefaultBrightness = 50;
		s32DefaultContrast = 50;
		s32DefaultSaturation = 50;
		s32DefaultHue = 50;

		// backup and apply default VPSS Adjustment
		CVI_VPSS_GetGrpProcAmp(pstFrameInfo->VpssGrp, PROC_AMP_BRIGHTNESS, &(stVPSSAdjGrp.s32Brightness));
		CVI_VPSS_GetGrpProcAmp(pstFrameInfo->VpssGrp, PROC_AMP_CONTRAST, &(stVPSSAdjGrp.s32Contrast));
		CVI_VPSS_GetGrpProcAmp(pstFrameInfo->VpssGrp, PROC_AMP_SATURATION, &(stVPSSAdjGrp.s32Saturation));
		CVI_VPSS_GetGrpProcAmp(pstFrameInfo->VpssGrp, PROC_AMP_HUE, &(stVPSSAdjGrp.s32Hue));


		CVI_VPSS_SetGrpProcAmp(pstFrameInfo->VpssGrp, PROC_AMP_BRIGHTNESS, s32DefaultBrightness);
		CVI_VPSS_SetGrpProcAmp(pstFrameInfo->VpssGrp, PROC_AMP_CONTRAST, s32DefaultContrast);
		CVI_VPSS_SetGrpProcAmp(pstFrameInfo->VpssGrp, PROC_AMP_SATURATION, s32DefaultSaturation);
		CVI_VPSS_SetGrpProcAmp(pstFrameInfo->VpssGrp, PROC_AMP_HUE, s32DefaultHue);
	}

	if (CVI_ISPD2_GetYUVFrameInfo(pstFrameInfo, &stFrameHeader) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Get YUV frame info fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Get YUV frame info fail");

		return CVI_FAILURE;
	}

	ISP_DAEMON2_DEBUG_EX(LOG_INFO, "Single YUV Frame, W/H : %u x %u, Stride : %u, Size : %u",
		stFrameHeader.width, stFrameHeader.height, stFrameHeader.stride[0], stFrameHeader.size);

	// initialize yuv header and buffer
	ptFrameData->u32YUVFrameSize = stFrameHeader.size;
	if (CVI_ISPD2_InitYUVFrameBuffer(ptFrameData, &stFrameHeader, 1) != CVI_SUCCESS) {
		CVI_ISPD2_ReleaseFrameData(ptSession);

		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Init YUV frame buffer fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Init YUV frame buffer fail (Failed to allocate memory.)");

		return CVI_FAILURE;
	}

	s32GetYUVRet = CVI_ISPD2_GetMultiplyYUV(ptSession, 1);

	// restore VPSS adjustment
	if (bSetVPSSDefault) {
		CVI_VPSS_SetGrpProcAmp(pstFrameInfo->VpssGrp, PROC_AMP_BRIGHTNESS, stVPSSAdjGrp.s32Brightness);
		CVI_VPSS_SetGrpProcAmp(pstFrameInfo->VpssGrp, PROC_AMP_CONTRAST, stVPSSAdjGrp.s32Contrast);
		CVI_VPSS_SetGrpProcAmp(pstFrameInfo->VpssGrp, PROC_AMP_SATURATION, stVPSSAdjGrp.s32Saturation);
		CVI_VPSS_SetGrpProcAmp(pstFrameInfo->VpssGrp, PROC_AMP_HUE, stVPSSAdjGrp.s32Hue);
	}

	if (s32GetYUVRet != CVI_SUCCESS) {
		CVI_ISPD2_ReleaseFrameData(ptSession);

		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get YUV frame fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Get YUV frame fail (Fail to get yuv frame.)");

		return CVI_FAILURE;
	}

	ptFrameData->u32MemOffset = 0;
	ptFrameData->u32CurFrame = 0;
	ptFrameData->u32TotalFrames = 1;

	// compose JSON data
	JSONObject	*pDataOut = ISPD2_json_object_new_object();
	TYUVHeader	*ptYUVHeader = ptFrameData->pstYUVHeader;
	CVI_U32		u32DataSize = sizeof(TYUVHeader) + ptYUVHeader->size;

	SET_STRING_TO_JSON("Content type", "YUV frame", pDataOut);
	SET_INT_TO_JSON("Data size", u32DataSize, pDataOut);

	ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);
	ptContentOut->s32StatusCode = JSONRPC_CODE_OK;

	UNUSED(s32Ret);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_GetMultipleYUVFrames(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPD2Session		*ptSession = ptContentIn->ptSession;
	TFrameData			*ptFrameData = &(ptSession->tFrameData);
	TGetFrameInfo		*pstFrameInfo = &(ptFrameData->stFrameInfo);
	CVI_S32				s32Ret = CVI_SUCCESS;

	VI_VPSS_MODE_S		stVIVPSSMode;
	TVPSSAdjGroupInfo	stVPSSAdjGrp;
	TFrameHeader		stFrameHeader;
	CVI_BOOL			bSetVPSSDefault;
	CVI_S32				ViPipe, ViChn, VpssGrp, VpssChn;

	CVI_U32				u32TotalFrames = 0;
	CVI_BOOL			bTightlyMode = CVI_FALSE;
	EImageSource		eImageSrc = IMAGE_FROM_VI;

	if (ptContentIn->pParams) {
		int Temp;

		GET_INT_FROM_JSON(ptContentIn->pParams, "/frames", u32TotalFrames, s32Ret);

		Temp = 0;
		GET_INT_FROM_JSON(ptContentIn->pParams, "/tightly", Temp, s32Ret);
		bTightlyMode = (Temp > 0) ? CVI_TRUE : CVI_FALSE;

		Temp = 0;
		GET_INT_FROM_JSON(ptContentIn->pParams, "/from", Temp, s32Ret);
		eImageSrc = (Temp > 0) ? IMAGE_FROM_VPSS : IMAGE_FROM_VI;

		Temp = 0;
		GET_INT_FROM_JSON(ptContentIn->pParams, "/getRawReplayYuv", Temp, s32Ret);
		pstFrameInfo->bGetRawReplayYuv = (Temp > 0) ? CVI_TRUE : CVI_FALSE;

		Temp = 0;
		GET_INT_FROM_JSON(ptContentIn->pParams, "/getRawReplayYuvId", Temp, s32Ret);
		pstFrameInfo->u8GetRawReplayYuvId = Temp;
	}

	ViPipe = ptSession->s32ViPipe;
	ViChn = ptSession->s32ViChn;
	VpssGrp = ptSession->s32VpssGrp;
	VpssChn = ptSession->s32VpssChn;
	pstFrameInfo->eImageSrc = eImageSrc;

	CVI_ISPD2_ReleaseFrameData(ptSession);

	if ((!bTightlyMode) && (u32TotalFrames > 1)) {
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "YUV multiple frame function only support 1 frame in non-tightly mode");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INVALID_PARAMS,
			"YUV multiple frame function only support 1 frame in non-tightly mode!)");

		return CVI_FAILURE;
	}

	ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "Capture images from (0: VI, 1: VPSS) : %d", eImageSrc);

	bSetVPSSDefault = CVI_FALSE;
	if (eImageSrc == IMAGE_FROM_VI) {
		CVI_SYS_GetVIVPSSMode(&stVIVPSSMode);
		ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "VPSS mode (offline/online) : %d",
			stVIVPSSMode.aenMode[ViPipe]);

		if ((stVIVPSSMode.aenMode[ViPipe] == VI_OFFLINE_VPSS_ONLINE)
			|| (stVIVPSSMode.aenMode[ViPipe] == VI_ONLINE_VPSS_ONLINE)) {
			pstFrameInfo->eImageSrc = IMAGE_FROM_VPSS;
			bSetVPSSDefault = CVI_TRUE;
			CVI_ISPD2_Utils_GetCurrentVPSSInfo(ptSession, &VpssGrp, &VpssChn);

			CVI_S32 s32DefaultBrightness, s32DefaultContrast, s32DefaultSaturation, s32DefaultHue;

			s32DefaultBrightness = 50;
			s32DefaultContrast = 50;
			s32DefaultSaturation = 50;
			s32DefaultHue = 50;

			// backup and apply default VPSS Adjustment
			CVI_VPSS_GetGrpProcAmp(VpssGrp, PROC_AMP_BRIGHTNESS, &(stVPSSAdjGrp.s32Brightness));
			CVI_VPSS_GetGrpProcAmp(VpssGrp, PROC_AMP_CONTRAST, &(stVPSSAdjGrp.s32Contrast));
			CVI_VPSS_GetGrpProcAmp(VpssGrp, PROC_AMP_SATURATION, &(stVPSSAdjGrp.s32Saturation));
			CVI_VPSS_GetGrpProcAmp(VpssGrp, PROC_AMP_HUE, &(stVPSSAdjGrp.s32Hue));

			CVI_VPSS_SetGrpProcAmp(VpssGrp, PROC_AMP_BRIGHTNESS, s32DefaultBrightness);
			CVI_VPSS_SetGrpProcAmp(VpssGrp, PROC_AMP_CONTRAST, s32DefaultContrast);
			CVI_VPSS_SetGrpProcAmp(VpssGrp, PROC_AMP_SATURATION, s32DefaultSaturation);
			CVI_VPSS_SetGrpProcAmp(VpssGrp, PROC_AMP_HUE, s32DefaultHue);
		}
	} else if (eImageSrc == IMAGE_FROM_VPSS) {
		CVI_ISPD2_Utils_GetCurrentVPSSInfo(ptSession, &VpssGrp, &VpssChn);
	} else {
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Image source invalid");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Image source invalid (Image source select error!)");

		return CVI_FAILURE;
	}

	ptFrameData->bTightlyMode = bTightlyMode;
	pstFrameInfo->ViPipe = ViPipe;
	pstFrameInfo->ViChn = ViChn;
	pstFrameInfo->VpssGrp = VpssGrp;
	pstFrameInfo->VpssChn = VpssChn;

	if (CVI_ISPD2_GetYUVFrameInfo(pstFrameInfo, &stFrameHeader) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get YUV frame info fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Get YUV frame info fail");

		return CVI_FAILURE;
	}

	ISP_DAEMON2_DEBUG_EX(LOG_INFO, "Multiple YUV Frames (%u), W/H : %u x %u, Stride : %u, Size : %u",
		u32TotalFrames,
		stFrameHeader.width, stFrameHeader.height, stFrameHeader.stride[0], stFrameHeader.size);

	// initialize yuv header and buffer
	ptFrameData->u32YUVFrameSize = stFrameHeader.size;
	if (CVI_ISPD2_InitYUVFrameBuffer(ptFrameData, &stFrameHeader, u32TotalFrames) != CVI_SUCCESS) {
		CVI_ISPD2_ReleaseFrameData(ptSession);

		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Init YUV frame buffer fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Init YUV frame buffer fail (Failed to allocate memory. Please decrease the number of frame or uncheck the \"Capture raw tightly\" checkbox.)");

		return CVI_FAILURE;
	}

	s32Ret = CVI_ISPD2_GetMultiplyYUV(ptSession, u32TotalFrames);

	// restore VPSS adjustment
	if (bSetVPSSDefault) {
		CVI_VPSS_SetGrpProcAmp(VpssGrp, PROC_AMP_BRIGHTNESS, stVPSSAdjGrp.s32Brightness);
		CVI_VPSS_SetGrpProcAmp(VpssGrp, PROC_AMP_CONTRAST, stVPSSAdjGrp.s32Contrast);
		CVI_VPSS_SetGrpProcAmp(VpssGrp, PROC_AMP_SATURATION, stVPSSAdjGrp.s32Saturation);
		CVI_VPSS_SetGrpProcAmp(VpssGrp, PROC_AMP_HUE, stVPSSAdjGrp.s32Hue);
	}

	if (s32Ret != CVI_SUCCESS) {
		CVI_ISPD2_ReleaseFrameData(ptSession);

		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get YUV frame fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Get YUV frame fail (Fail to get yuv frame.)");

		return CVI_FAILURE;
	}

	ptFrameData->u32MemOffset = 0;
	ptFrameData->u32CurFrame = 0;
	ptFrameData->u32TotalFrames = u32TotalFrames;

	// compose JSON data
	JSONObject	*pDataOut = ISPD2_json_object_new_object();
	TYUVHeader	*ptYUVHeader = ptFrameData->pstYUVHeader;
	CVI_U32		u32DataSize = sizeof(TYUVHeader) + ptYUVHeader->size;

	SET_STRING_TO_JSON("Content type", "YUV multiple frames", pDataOut);
	SET_INT_TO_JSON("Frame count", u32TotalFrames, pDataOut);
	SET_INT_TO_JSON("Data size", u32DataSize, pDataOut);

	ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);
	ptContentOut->s32StatusCode = JSONRPC_CODE_OK;

	return CVI_SUCCESS;
}

#if RTOS_ALIOS
/* AliOS: DumpFrameRawInfoToBuffer implemented in cvi_isp_alios.c. */
extern CVI_S32 CVI_ISP_DumpFrameRawInfoToBuffer(VI_PIPE ViPipe, CVI_U8 *buf, CVI_S32 buf_size);
#endif

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_UpdateRegDump(TFrameData *ptFrameData)
{
	const VI_PIPE	ViPipe = ptFrameData->stFrameInfo.ViPipe;

#if RTOS_ALIOS
	/*
	 * AliOS: write directly into the pre-allocated buffer from
	 * InitRAWFrameBuffer (no temp files).
	 */
	VI_DUMP_REGISTER_TABLE_S	stDumpRegTable;
	ISP_INNER_STATE_INFO_S		stInnerStateInfo;

	if (CVI_ISP_QueryInnerStateInfo(ViPipe, &stInnerStateInfo) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_ISP_QueryInnerStateInfo fail");
		return CVI_FAILURE;
	}

	stDumpRegTable.MlscGainLut.RGain = stInnerStateInfo.mlscGainTable.RGain;
	stDumpRegTable.MlscGainLut.GGain = stInnerStateInfo.mlscGainTable.GGain;
	stDumpRegTable.MlscGainLut.BGain = stInnerStateInfo.mlscGainTable.BGain;

	if (CVI_VI_DumpHwRegisterToFile(ViPipe, (FILE *)ptFrameData->pu8RegDump, &stDumpRegTable) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_VI_DumpHwRegisterToFile fail");
		return CVI_FAILURE;
	}

#else
	/* Linux: use temp file + fread back into buffer. */
	FILE			*pfFile = NULL;
	long			lFileSize = 0;

	VI_DUMP_REGISTER_TABLE_S	stDumpRegTable;
	ISP_INNER_STATE_INFO_S		stInnerStateInfo;

	if (CVI_ISP_QueryInnerStateInfo(ViPipe, &stInnerStateInfo) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_ISP_QueryInnerStateInfo fail");
		return CVI_FAILURE;
	}

	pfFile = fopen(REG_DUMP_TEMP_LOCATION, "w+");
	if (pfFile == NULL) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Open file fail");
		return CVI_FAILURE;
	}

	stDumpRegTable.MlscGainLut.RGain = stInnerStateInfo.mlscGainTable.RGain;
	stDumpRegTable.MlscGainLut.GGain = stInnerStateInfo.mlscGainTable.GGain;
	stDumpRegTable.MlscGainLut.BGain = stInnerStateInfo.mlscGainTable.BGain;

	if (CVI_VI_DumpHwRegisterToFile(ViPipe, pfFile, &stDumpRegTable) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_VI_DumpHwRegisterToFile fail");
		fclose(pfFile);
		return CVI_FAILURE;
	}

	fseek(pfFile, 0, SEEK_END);
	lFileSize = ftell(pfFile);
	fseek(pfFile, 0, SEEK_SET);

	SAFE_FREE(ptFrameData->pu8RegDump);
	ptFrameData->pu8RegDump = (CVI_U8 *)calloc(lFileSize + 1, sizeof(CVI_U8));
	if (ptFrameData->pu8RegDump == NULL) {
		fclose(pfFile);
		return CVI_FAILURE;
	}

	fread(ptFrameData->pu8RegDump, sizeof(char), lFileSize, pfFile);
	fclose(pfFile);

	remove(REG_DUMP_TEMP_LOCATION);
#endif

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_UpdateRAWInfo(TFrameData *ptFrameData)
{
	const VI_PIPE	ViPipe = ptFrameData->stFrameInfo.ViPipe;

#if RTOS_ALIOS
	if (CVI_ISP_DumpFrameRawInfoToBuffer(ViPipe, ptFrameData->pu8RawInfo,
			RAW_INFO_BUFFER_SIZE) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_ISP_DumpFrameRawInfoToBuffer fail");
		return CVI_FAILURE;
	}
#else
	FILE			*pfFile = NULL;
	long			lFileSize = 0;

	pfFile = fopen(RAW_INFO_TEMP_LOCATION, "w+");
	if (pfFile == NULL) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Open file fail");
		return CVI_FAILURE;
	}

	if (CVI_ISP_DumpFrameRawInfoToFile(ViPipe, pfFile) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_ISP_DumpFrameRawInfoToFile fail");
		fclose(pfFile);
		return CVI_FAILURE;
	}

	fseek(pfFile, 0, SEEK_END);
	lFileSize = ftell(pfFile);
	fseek(pfFile, 0, SEEK_SET);
	fread(ptFrameData->pu8RawInfo, sizeof(char), lFileSize, pfFile);
	fclose(pfFile);

	remove(RAW_INFO_TEMP_LOCATION);
#endif

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_UpdateAELogData(TFrameData *ptFrameData)
{
	const VI_PIPE	ViPipe = ptFrameData->stFrameInfo.ViPipe;

	CVI_U32			u32LogSize;

	if (CVI_ISP_GetAELogBufSize(ViPipe, &u32LogSize) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "AE log size invalid");
		return CVI_FAILURE;
	}

	if (CVI_ISP_GetAELogBuf(ViPipe, ptFrameData->pu8AELogBuffer, u32LogSize) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_ISP_GetAELogBuf fail");
		return CVI_FAILURE;
	}

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_UpdateAEBinData(TFrameData *ptFrameData, TISPD2Session *ptSession)
{
	TBinaryData		*ptAEBinData = &(ptSession->tAEBinData);
	VI_PIPE			ViPipe = ptSession->s32ViPipe;

	CVI_U32			u32BufferSize, u32BinSize;

	if (ptFrameData != NULL) {
		ViPipe = ptFrameData->stFrameInfo.ViPipe;
	}

	CVI_ISPD2_ReleaseBinaryData(ptAEBinData);

	if (CVI_ISP_GetAEBinBufSize(ViPipe, &u32BinSize) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "AE bin size invalid");
		return CVI_FAILURE;
	}
	u32BufferSize = MULTIPLE_4(u32BinSize);

	ptAEBinData->pu8Buffer = (CVI_U8 *)calloc(u32BufferSize, sizeof(CVI_U8));
	if (ptAEBinData->pu8Buffer == NULL) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Allocate AE bin buffer fail");
		return CVI_FAILURE;
	}

	if (CVI_ISP_GetAEBinBuf(ViPipe, ptAEBinData->pu8Buffer, u32BinSize) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_ISP_GetAEBinBuf fail");
		CVI_ISPD2_ReleaseBinaryData(ptAEBinData);
		return CVI_FAILURE;
	}

	ptAEBinData->eDataType = EBINARYDATA_AE_BIN_DATA;
	ptAEBinData->u32Size = u32BinSize;

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_UpdateAWBLogData(TFrameData *ptFrameData)
{
	const VI_PIPE	ViPipe = ptFrameData->stFrameInfo.ViPipe;

	if (CVI_ISP_GetAWBSnapLogBuf(ViPipe, ptFrameData->pu8AWBLogBuffer, AWB_SNAP_LOG_BUFF_SIZE) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_ISP_GetAWBSnapLogBuf fail");
		return CVI_FAILURE;
	}

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_UpdateAWBBinData(TFrameData *ptFrameData, TISPD2Session *ptSession)
{
	TBinaryData		*ptAWBBinData = &(ptSession->tAWBBinData);
	VI_PIPE			ViPipe = ptSession->s32ViPipe;

	CVI_U32			u32BufferSize;
	CVI_S32			s32BinSize;

	if (ptFrameData != NULL) {
		ViPipe = ptFrameData->stFrameInfo.ViPipe;
	}

	CVI_ISPD2_ReleaseBinaryData(ptAWBBinData);

	s32BinSize = CVI_ISP_GetAWBDbgBinSize();
	if (s32BinSize <= 0) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "AWB bin size invalid");
		return CVI_FAILURE;
	}

	u32BufferSize = MULTIPLE_4(s32BinSize);

	ptAWBBinData->pu8Buffer = (CVI_U8 *)calloc(u32BufferSize, sizeof(CVI_U8));
	if (ptAWBBinData->pu8Buffer == NULL) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Allocate AWB bin buffer fail");
		return CVI_FAILURE;
	}

	if (CVI_ISP_GetAWBDbgBinBuf(ViPipe, ptAWBBinData->pu8Buffer, s32BinSize) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "CVI_ISP_GetAWBDbgBinBuf fail");
		CVI_ISPD2_ReleaseBinaryData(ptAWBBinData);
		return CVI_FAILURE;
	}

	ptAWBBinData->eDataType = EBINARYDATA_AWB_BIN_DATA;
	ptAWBBinData->u32Size = (CVI_U32)s32BinSize;

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_UpdateAEData(TFrameData *ptFrameData, TISPD2Session *ptSession)
{
	if (CVI_ISPD2_UpdateAELogData(ptFrameData) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get AE log data fail");
		return CVI_FAILURE;
	}
	if (CVI_ISPD2_UpdateAEBinData(ptFrameData, ptSession) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get AE bin data fail");
		return CVI_FAILURE;
	}
	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_UpdateAWBData(TFrameData *ptFrameData, TISPD2Session *ptSession)
{
	if (CVI_ISPD2_UpdateAWBLogData(ptFrameData) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get AWB log data fail");
		return CVI_FAILURE;
	}
	if (CVI_ISPD2_UpdateAWBBinData(ptFrameData, ptSession) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get AWB bin data fail");
		return CVI_FAILURE;
	}
	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_Update3AData(TFrameData *ptFrameData, TISPD2Session *ptSession)
{
	if (CVI_ISPD2_UpdateAEData(ptFrameData, ptSession) != CVI_SUCCESS) {
		return CVI_FAILURE;
	}
	if (CVI_ISPD2_UpdateAWBData(ptFrameData, ptSession) != CVI_SUCCESS) {
		return CVI_FAILURE;
	}
	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_GetMultipleRAWFrames(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPD2Session		*ptSession = ptContentIn->ptSession;
	TFrameData			*ptFrameData = &(ptSession->tFrameData);
	TGetFrameInfo		*pstFrameInfo = &(ptFrameData->stFrameInfo);
	CVI_S32				s32Ret = CVI_SUCCESS;

	TFrameHeader		stFrameHeader;
	ISP_PUB_ATTR_S		stPubAttr;
	CVI_S32				ViPipe, ViChn;
	CVI_U32				u32CropWidth, u32CropHeight;

	CVI_U32				u32TotalFrames = 1;
	CVI_BOOL			bTightlyMode = CVI_FALSE;
	CVI_BOOL			bDumpReg = CVI_FALSE;
	CVI_U32				u32DataSize = 0;
	CVI_BOOL			bDumpRaw = CVI_TRUE;

	ViPipe = ptSession->s32ViPipe;
	ViChn = ptSession->s32ViChn;

	if (ptContentIn->pParams) {
		int Temp;

		GET_INT_FROM_JSON(ptContentIn->pParams, "/frames", u32TotalFrames, s32Ret);

		Temp = 0;
		GET_INT_FROM_JSON(ptContentIn->pParams, "/tightly", Temp, s32Ret);
		bTightlyMode = (Temp > 0) ? CVI_TRUE : CVI_FALSE;

		Temp = 0;
		GET_INT_FROM_JSON(ptContentIn->pParams, "/dump_reg", Temp, s32Ret);
		bDumpReg = (Temp > 0) ? CVI_TRUE : CVI_FALSE;

		Temp = 0;
		GET_INT_FROM_JSON(ptContentIn->pParams, "/dump_raw", Temp, s32Ret);
		bDumpRaw = (Temp > 0) ? CVI_TRUE : CVI_FALSE;
	}

	CVI_ISPD2_ReleaseFrameData(ptSession);

	if ((!bTightlyMode) && (u32TotalFrames > 1)) {
		ISP_DAEMON2_DEBUG(LOG_WARNING, "RAW multiple frame function only support 1 frame in non-tightly mode");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INVALID_PARAMS,
			"YUV multiple frame function only support 1 frame in non-tightly mode!)");

		return CVI_FAILURE;
	}

	if (CVI_ISP_GetPubAttr(ViPipe, &stPubAttr) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Get Pub Attr fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"ISP Get pub attr fail");

		return CVI_FAILURE;
	}

	ptFrameData->bTightlyMode = bTightlyMode;
	pstFrameInfo->ViPipe = ViPipe;
	pstFrameInfo->ViChn = ViChn;
	u32CropWidth = stPubAttr.stWndRect.u32Width;
	u32CropHeight = stPubAttr.stWndRect.u32Height;

	if (CVI_ISPD2_GetRAWFrameInfo(pstFrameInfo, &stFrameHeader) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get RAW frame info fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Get RAW frame info fail");

		return CVI_FAILURE;
	}

	// WDR (fusion frame > 1) raw size is variable, use 1.15 times buffer size
	if (stFrameHeader.fusionFrame > 1) {
		stFrameHeader.size *= 1.15;
		stFrameHeader.size = MULTIPLE_4(stFrameHeader.size);
		u32TotalFrames *= stFrameHeader.fusionFrame;
	}
	ptFrameData->u32TotalFrames = u32TotalFrames;

	ISP_DAEMON2_DEBUG_EX(LOG_INFO, "Multiple RawFrames (%u), W/H : %u x %u, Crop W/H : %u x %u, Size : %u\n"
		"Fusion frame = %u, BayerID : %u, Compress : %u",
		u32TotalFrames,
		stFrameHeader.width, stFrameHeader.height, u32CropWidth, u32CropHeight, stFrameHeader.size,
		stFrameHeader.fusionFrame, stFrameHeader.bayerID, stFrameHeader.compress);

	// initialize raw header and buffer
	ptFrameData->u32RawFrameSize = stFrameHeader.size;
	if (CVI_ISPD2_InitRAWFrameBuffer(ptFrameData, &stFrameHeader, u32TotalFrames,
			u32CropWidth, u32CropHeight) != CVI_SUCCESS) {
		CVI_ISPD2_ReleaseFrameData(ptSession);

		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Init RAW frame buffer fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Init RAW frame buffer fail (Failed to allocate memory. Please decrease the number of frame or uncheck the \"Capture raw tightly\" checkbox.)");

		return CVI_FAILURE;
	}

	// Get RAW header
	if (CVI_ISPD2_UpdateRAWHeader(ptFrameData) != CVI_SUCCESS) {
		CVI_ISPD2_ReleaseFrameData(ptSession);

		ISP_DAEMON2_DEBUG(LOG_DEBUG, "CVI_ISPD2_UpdateRAWHeader fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Update RAW Header fail");

		return CVI_FAILURE;
	}

	// Get Reg dump
	if (bDumpReg) {
		if (CVI_ISPD2_UpdateRegDump(ptFrameData) != CVI_SUCCESS) {
			CVI_ISPD2_ReleaseFrameData(ptSession);

			ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get Reg dump fail");
			CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
				"Get Reg dump fail");

			return CVI_FAILURE;
		}
	}

	if (!CVI_ISPD2_Utils_IsRawReplayMode() && bDumpRaw) {
		// Get RAW info.
		if (CVI_ISPD2_UpdateRAWInfo(ptFrameData) != CVI_SUCCESS) {
			CVI_ISPD2_ReleaseFrameData(ptSession);

			ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get RAW info fail");
			CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
				"Get RAW info fail");

			return CVI_FAILURE;
		}

		if (CVI_ISPD2_GetMultiplyRAW(ptFrameData, u32TotalFrames) != CVI_SUCCESS) {
			CVI_ISPD2_ReleaseFrameData(ptSession);

			ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get RAW frames fail");
			CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
				"Get RAW frames fail");

			return CVI_FAILURE;
		}

		u32DataSize = sizeof(TRAWHeader) + ptFrameData->pstRAWHeader->size;
	}

	// Get 3A data
	if (CVI_ISPD2_Update3AData(ptFrameData, ptSession) != CVI_SUCCESS) {
		CVI_ISPD2_ReleaseFrameData(ptSession);

		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Get 3A data fail");

		return CVI_FAILURE;
	}

	ptFrameData->u32MemOffset = 0;
	ptFrameData->u32CurFrame = 0;
	ptFrameData->u32TotalFrames = u32TotalFrames;

	// compose JSON data
	JSONObject	*pDataOut = ISPD2_json_object_new_object();

	SET_STRING_TO_JSON("Content type", "RAW multiple frames", pDataOut);
	SET_INT_TO_JSON("Frame count", u32TotalFrames, pDataOut);
	SET_INT_TO_JSON("Data size", u32DataSize, pDataOut);
	if (bDumpReg) {
		SET_STRING_TO_JSON("Reg dump log", (char *)ptFrameData->pu8RegDump, pDataOut);
	}
	SET_STRING_TO_JSON("Raw info log", (char *)ptFrameData->pu8RawInfo, pDataOut);
	SET_STRING_TO_JSON("AE log", (char *)ptFrameData->pu8AELogBuffer, pDataOut);
	SET_STRING_TO_JSON("AWB log", (char *)ptFrameData->pu8AWBLogBuffer, pDataOut);
	if (u32DataSize == 0) {
		//In Raw replay mode, pqtool do not call CVI_ISPD2_CBFunc_GetImageData
		//we send raw header now
		SET_INT_TO_JSON("Bayer ID", ptFrameData->pstRAWHeader->bayerID, pDataOut);
		SET_INT_TO_JSON("Iso", ptFrameData->pstRAWHeader->iso, pDataOut);
		SET_INT_TO_JSON("Crop Width", ptFrameData->pstRAWHeader->cropWidth, pDataOut);
		SET_INT_TO_JSON("Crop Height", ptFrameData->pstRAWHeader->cropHeight, pDataOut);
	}

	ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);
	ptContentOut->s32StatusCode = JSONRPC_CODE_OK;

	UNUSED(s32Ret);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_GetImageInfo(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPD2Session	*ptSession = ptContentIn->ptSession;
	TFrameData		*ptFrameData = &(ptSession->tFrameData);
	TGetFrameInfo	*pstFrameInfo = &(ptFrameData->stFrameInfo);

	CVI_U32			u32CurFrame, u32TotalFrames, u32MemOffset;
	CVI_BOOL		bTightlyMode;

	u32CurFrame		= ptFrameData->u32CurFrame;
	u32TotalFrames	= ptFrameData->u32TotalFrames;
	u32MemOffset	= ptFrameData->u32MemOffset;
	bTightlyMode	= ptFrameData->bTightlyMode;

	if (ptFrameData->pstYUVHeader != NULL) {
		// YUV frame
		TYUVHeader	*ptYUVHeader = ptFrameData->pstYUVHeader;
		CVI_BOOL	bDataReady = CVI_FALSE;
		CVI_U32		u32DataSize = 0;

		if (u32CurFrame < u32TotalFrames) {
			ptYUVHeader += u32CurFrame;

			ISP_DAEMON2_DEBUG_EX(LOG_INFO,
				"Get YUV frame info: (Tightly:%u) (%u/%u, %u), %ux%u",
				bTightlyMode, u32CurFrame, u32TotalFrames, u32MemOffset,
				ptYUVHeader->width, ptYUVHeader->height);

			if (bTightlyMode) {
				if (ptFrameData->pu8ImageBuffer != NULL) {
					bDataReady = CVI_TRUE;
					u32DataSize = sizeof(TYUVHeader) + ptYUVHeader->size;
				}
			} else {
				// we only design 1 HW buffer for non-tightly mode
				if (pstFrameInfo->pau8FrameAddr[0] != NULL) {
					bDataReady = CVI_TRUE;
					u32DataSize = sizeof(TYUVHeader) + ptYUVHeader->size;
				}
			}
		}

		JSONObject *pDataOut = ISPD2_json_object_new_object();

		if (bDataReady) {
			SET_STRING_TO_JSON("Content type", "YUV frame", pDataOut);
		} else {
			SET_STRING_TO_JSON("Content type", "Empty frame", pDataOut);
		}
		SET_INT_TO_JSON("Data size", u32DataSize, pDataOut);

		ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);
		ptContentOut->s32StatusCode = JSONRPC_CODE_OK;
	} else if (ptFrameData->pstRAWHeader != NULL) {
		// RAW frame
		TRAWHeader	*ptRAWHeader = ptFrameData->pstRAWHeader;
		CVI_BOOL	bDataReady = CVI_FALSE;
		CVI_U32		u32DataSize = 0;

		if (u32CurFrame < u32TotalFrames) {
			ptRAWHeader += u32CurFrame;

			ISP_DAEMON2_DEBUG_EX(LOG_INFO,
				"Get RAW frame info: (Tightly:%u) (%u/%u, %u), %ux%u, Crop: (%u, %u), %ux%u",
				bTightlyMode, u32CurFrame, u32TotalFrames, u32MemOffset,
				ptRAWHeader->width, ptRAWHeader->height,
				ptRAWHeader->cropX, ptRAWHeader->cropY,
				ptRAWHeader->cropWidth, ptRAWHeader->cropHeight);

			if (bTightlyMode) {
				if (ptFrameData->pu8ImageBuffer != NULL) {
					bDataReady = CVI_TRUE;
					u32DataSize = sizeof(TRAWHeader) + ptRAWHeader->size;
				}
			} else {
				// we only design MAX_WDR_FUSION_FRAMES HW buffer for non-tightly mode
				// but it depend on sensor fusion mode
				CVI_U32 u32NonTightlyIndex = (u32CurFrame < ptRAWHeader->fusionFrame) ?
					u32CurFrame : 0;

				if (pstFrameInfo->pau8FrameAddr[u32NonTightlyIndex] != NULL) {
					bDataReady = CVI_TRUE;
					u32DataSize = sizeof(TRAWHeader) + ptRAWHeader->size;
				}
			}
		}

		JSONObject *pDataOut = ISPD2_json_object_new_object();

		if (bDataReady) {
			SET_STRING_TO_JSON("Content type", "RAW frame", pDataOut);
		} else {
			SET_STRING_TO_JSON("Content type", "Empty frame", pDataOut);
		}
		SET_INT_TO_JSON("Data size", u32DataSize, pDataOut);

		ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);
		ptContentOut->s32StatusCode = JSONRPC_CODE_OK;
	} else {
		// empty content
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "No image data");

		// compose JSON data
		JSONObject *pDataOut = ISPD2_json_object_new_object();

		SET_STRING_TO_JSON("Content type", "Empty frame", pDataOut);
		SET_INT_TO_JSON("Data size", 0, pDataOut);

		ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);
		ptContentOut->s32StatusCode = JSONRPC_CODE_OK;
	}

	UNUSED(pJsonResponse);
	UNUSED(u32MemOffset);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_GetImageData(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPD2Session	*ptSession = ptContentIn->ptSession;
	TFrameData		*ptFrameData = &(ptSession->tFrameData);
	TGetFrameInfo	*pstFrameInfo = &(ptFrameData->stFrameInfo);
	TExportDataInfo	*ptExportDataInfo = &(ptSession->tExportDataInfo);

	CVI_U32			u32CurFrame, u32TotalFrames, u32MemOffset;
	CVI_BOOL		bTightlyMode;

	u32CurFrame		= ptFrameData->u32CurFrame;
	u32TotalFrames	= ptFrameData->u32TotalFrames;
	u32MemOffset	= ptFrameData->u32MemOffset;
	bTightlyMode	= ptFrameData->bTightlyMode;

	if (ptFrameData->pstYUVHeader != NULL) {
		// YUV frame
		TYUVHeader	*ptYUVHeader = ptFrameData->pstYUVHeader;
		CVI_BOOL	bDataReady = CVI_FALSE;

		if (u32CurFrame < u32TotalFrames) {
			ptYUVHeader += u32CurFrame;

			ISP_DAEMON2_DEBUG_EX(LOG_INFO,
				"Get YUV frame data: (Tightly:%u) (%u/%u, %u), %ux%u",
				bTightlyMode, u32CurFrame, u32TotalFrames, u32MemOffset,
				ptYUVHeader->width, ptYUVHeader->height);

			if (bTightlyMode) {
				if (ptFrameData->pu8ImageBuffer != NULL) {
					bDataReady = CVI_TRUE;
				}
			} else {
				// we only design 1 HW buffer for non-tightly mode
				if (pstFrameInfo->pau8FrameAddr[0] != NULL) {
					bDataReady = CVI_TRUE;
				}
			}
		}

		ptContentOut->s32StatusCode = JSONRPC_CODE_BINARY_OUTPUT_MODE;

		// prepare binary data
		if (bDataReady) {
			ptExportDataInfo->eContentType = ECONTENTDATA_MULTIPLE_YUV_FRAMES;
			ptExportDataInfo->eReleaseMode = ERELEASE_FRAME_DATA_CHECK_FRAMES;
		} else {
			ptExportDataInfo->eContentType = ECONTENTDATA_NONE;
			ptExportDataInfo->eReleaseMode = ERELEASE_FRAME_DATA_YES;
		}
		ptContentOut->ptBinaryOut->pvData = (CVI_VOID *)ptExportDataInfo;
		ptContentOut->ptBinaryOut->bDataValid = CVI_TRUE;
		ptContentOut->ptBinaryOut->eBinaryDataType = 0;
	} else if (ptFrameData->pstRAWHeader != NULL) {
		// RAW frame
		TRAWHeader	*ptRAWHeader = ptFrameData->pstRAWHeader;
		CVI_BOOL	bDataReady = CVI_FALSE;

		if (u32CurFrame < u32TotalFrames) {
			ptRAWHeader += u32CurFrame;

			ISP_DAEMON2_DEBUG_EX(LOG_INFO,
				"Get RAW frame info: (Tightly:%u) (%u/%u, %u), %ux%u, Crop: (%u, %u), %ux%u",
				bTightlyMode, u32CurFrame, u32TotalFrames, u32MemOffset,
				ptRAWHeader->width, ptRAWHeader->height,
				ptRAWHeader->cropX, ptRAWHeader->cropY,
				ptRAWHeader->cropWidth, ptRAWHeader->cropHeight);

			if (bTightlyMode) {
				if (ptFrameData->pu8ImageBuffer != NULL) {
					bDataReady = CVI_TRUE;
				}
			} else {
				// we only design MAX_WDR_FUSION_FRAMES HW buffer for non-tightly mode
				// but it depend on sensor fusion mode
				CVI_U32 u32NonTightlyIndex = (u32CurFrame < ptRAWHeader->fusionFrame) ?
					u32CurFrame : 0;

				if (pstFrameInfo->pau8FrameAddr[u32NonTightlyIndex] != NULL) {
					bDataReady = CVI_TRUE;
				}
			}
		}

		ptContentOut->s32StatusCode = JSONRPC_CODE_BINARY_OUTPUT_MODE;

		// prepare binary data
		if (bDataReady) {
			ptExportDataInfo->eContentType = ECONTENTDATA_MULTIPLE_RAW_FRAMES;
			ptExportDataInfo->eReleaseMode = ERELEASE_FRAME_DATA_CHECK_FRAMES;
		} else {
			ptExportDataInfo->eContentType = ECONTENTDATA_NONE;
			ptExportDataInfo->eReleaseMode = ERELEASE_FRAME_DATA_YES;
		}
		ptContentOut->ptBinaryOut->pvData = (CVI_VOID *)ptExportDataInfo;
		ptContentOut->ptBinaryOut->bDataValid = CVI_TRUE;
		ptContentOut->ptBinaryOut->eBinaryDataType = 0;
	} else {
		// empty content
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "No image data");

		ptContentOut->s32StatusCode = JSONRPC_CODE_BINARY_OUTPUT_MODE;

		ptExportDataInfo->eContentType = ECONTENTDATA_NONE;
		ptExportDataInfo->eReleaseMode = ERELEASE_FRAME_DATA_YES;

		ptContentOut->ptBinaryOut->pvData = (CVI_VOID *)ptExportDataInfo;
		ptContentOut->ptBinaryOut->bDataValid = CVI_TRUE;
		ptContentOut->ptBinaryOut->eBinaryDataType = 0;
	}

	UNUSED(pJsonResponse);
	UNUSED(u32MemOffset);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_StopGetImageData(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPD2Session	*ptSession = ptContentIn->ptSession;

	CVI_ISPD2_ReleaseFrameData(ptSession);

	ptContentOut->s32StatusCode = JSONRPC_CODE_OK;

	UNUSED(pJsonResponse);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static CVI_S32 CVI_ISPD2_PrepareToolDefinitionData(TISPD2Session *ptSession)
{
	TBinaryData		*ptToolDefData = &(ptSession->tBinaryOutData);
	CVI_U32			u32BufferSize;

	CVI_ISPD2_ReleaseBinaryData(ptToolDefData);

	u32BufferSize = MULTIPLE_4(pqtool_definition_json_len);

	ptToolDefData->pu8Buffer = (CVI_U8 *)calloc(u32BufferSize, sizeof(CVI_U8));
	if (ptToolDefData->pu8Buffer == NULL) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Allocate tooljson buffer fail!");
		return CVI_FAILURE;
	}

	ptToolDefData->u32Size = pqtool_definition_json_len;
	memcpy(ptToolDefData->pu8Buffer, pqtool_definition_json, ptToolDefData->u32Size);

	ptToolDefData->eDataType = EBINARYDATA_TOOL_DEFINITION_DATA;

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_PrepareBinaryData(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPD2Session	*ptSession = ptContentIn->ptSession;
	TBinaryData		*ptBinData = NULL;
	JSONObject		*pDataOut = NULL;
	CVI_S32			s32Ret = CVI_SUCCESS;

	CVI_S32			s32ContentID = -1;

	if (ptContentIn->pParams) {
		GET_INT_FROM_JSON(ptContentIn->pParams, "/content", s32ContentID, s32Ret);
	}

	switch (s32ContentID) {
	case EBINARYDATA_AE_BIN_DATA:
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Prepare AE bin");

		if (CVI_ISPD2_UpdateAEBinData(NULL, ptSession) != CVI_SUCCESS) {
			CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
				"Prepare AE bin data fail");
			return CVI_FAILURE;
		}

		ptBinData = &(ptSession->tAEBinData);
		pDataOut = ISPD2_json_object_new_object();

		if ((ptBinData->pu8Buffer) && (ptBinData->u32Size > 0)) {
			SET_STRING_TO_JSON("Content type", "AE bin", pDataOut);
			SET_INT_TO_JSON("Data size", ptBinData->u32Size, pDataOut);
		} else {
			SET_STRING_TO_JSON("Content type", "Empty data", pDataOut);
			SET_INT_TO_JSON("Data size", 0, pDataOut);
		}

		ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);
		ptContentOut->s32StatusCode = JSONRPC_CODE_OK;
		break;

	case EBINARYDATA_AWB_BIN_DATA:
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Prepare AWB bin");

		if (CVI_ISPD2_UpdateAWBBinData(NULL, ptSession) != CVI_SUCCESS) {
			CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
				"Prepare AWB bin data fail");
			return CVI_FAILURE;
		}

		ptBinData = &(ptSession->tAWBBinData);
		pDataOut = ISPD2_json_object_new_object();

		if ((ptBinData->pu8Buffer) && (ptBinData->u32Size > 0)) {
			SET_STRING_TO_JSON("Content type", "AWB bin", pDataOut);
			SET_INT_TO_JSON("Data size", ptBinData->u32Size, pDataOut);
		} else {
			SET_STRING_TO_JSON("Content type", "Empty data", pDataOut);
			SET_INT_TO_JSON("Data size", 0, pDataOut);
		}

		ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);
		ptContentOut->s32StatusCode = JSONRPC_CODE_OK;
		break;

	case EBINARYDATA_TOOL_DEFINITION_DATA:
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Prepare tool definition data");

		if (CVI_ISPD2_PrepareToolDefinitionData(ptSession) != CVI_SUCCESS) {
			CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
				"Prepare Tool definition data fail");
			return CVI_FAILURE;
		}

		ptBinData = &(ptSession->tBinaryOutData);
		pDataOut = ISPD2_json_object_new_object();

		if ((ptBinData->pu8Buffer) && (ptBinData->u32Size > 0)) {
			SET_STRING_TO_JSON("Content type", "Tool definition data", pDataOut);
			SET_INT_TO_JSON("Data size", ptBinData->u32Size, pDataOut);
		} else {
			SET_STRING_TO_JSON("Content type", "Empty data", pDataOut);
			SET_INT_TO_JSON("Data size", 0, pDataOut);
		}

		ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);
		ptContentOut->s32StatusCode = JSONRPC_CODE_OK;
		break;

	case EBINARYDATA_TUNING_BIN_DATA:
	default:
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Un-support content id");
		pDataOut = ISPD2_json_object_new_object();

		SET_STRING_TO_JSON("Content type", "Unknown", pDataOut);
		SET_INT_TO_JSON("Data size", 0, pDataOut);

		ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);
		ptContentOut->s32StatusCode = JSONRPC_CODE_OK;
		break;
	}

	UNUSED(pJsonResponse);
	UNUSED(s32Ret);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_GetBinaryInfo(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPD2Session	*ptSession = ptContentIn->ptSession;
	TBinaryData		*ptBinData = NULL;
	JSONObject		*pDataOut = NULL;
	CVI_S32			s32Ret = CVI_SUCCESS;

	CVI_S32			s32ContentID = -1;

	if (ptContentIn->pParams) {
		GET_INT_FROM_JSON(ptContentIn->pParams, "/content", s32ContentID, s32Ret);
	}

	switch (s32ContentID) {
	case EBINARYDATA_AE_BIN_DATA:
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get AE bin");
		ptBinData = &(ptSession->tAEBinData);
		pDataOut = ISPD2_json_object_new_object();

		if ((ptBinData->pu8Buffer) && (ptBinData->u32Size > 0)) {
			SET_STRING_TO_JSON("Content type", "AE bin", pDataOut);
			SET_INT_TO_JSON("Data size", ptBinData->u32Size, pDataOut);
		} else {
			SET_STRING_TO_JSON("Content type", "Empty data", pDataOut);
			SET_INT_TO_JSON("Data size", 0, pDataOut);
		}

		ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);
		ptContentOut->s32StatusCode = JSONRPC_CODE_OK;
		break;

	case EBINARYDATA_AWB_BIN_DATA:
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get AWB bin");
		ptBinData = &(ptSession->tAWBBinData);
		pDataOut = ISPD2_json_object_new_object();

		if ((ptBinData->pu8Buffer) && (ptBinData->u32Size > 0)) {
			SET_STRING_TO_JSON("Content type", "AWB bin", pDataOut);
			SET_INT_TO_JSON("Data size", ptBinData->u32Size, pDataOut);
		} else {
			SET_STRING_TO_JSON("Content type", "Empty data", pDataOut);
			SET_INT_TO_JSON("Data size", 0, pDataOut);
		}

		ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);
		ptContentOut->s32StatusCode = JSONRPC_CODE_OK;
		break;

	case EBINARYDATA_TUNING_BIN_DATA:
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get tuning bin");
		ptBinData = &(ptSession->tBinaryOutData);
		pDataOut = ISPD2_json_object_new_object();

		if (
			(ptBinData->eDataType == EBINARYDATA_TUNING_BIN_DATA)
			&& (ptBinData->pu8Buffer)
			&& (ptBinData->u32Size > 0)
		) {
			SET_STRING_TO_JSON("Content type", "Tuning bin", pDataOut);
			SET_INT_TO_JSON("Data size", ptBinData->u32Size, pDataOut);
		} else {
			SET_STRING_TO_JSON("Content type", "Empty data", pDataOut);
			SET_INT_TO_JSON("Data size", 0, pDataOut);
		}

		ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);
		ptContentOut->s32StatusCode = JSONRPC_CODE_OK;
		break;

	case EBINARYDATA_TOOL_DEFINITION_DATA:
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get tool definition data");
		ptBinData = &(ptSession->tBinaryOutData);
		pDataOut = ISPD2_json_object_new_object();

		if (
			(ptBinData->eDataType == EBINARYDATA_TOOL_DEFINITION_DATA)
			&& (ptBinData->pu8Buffer)
			&& (ptBinData->u32Size > 0)
		) {
			SET_STRING_TO_JSON("Content type", "Tool definition data", pDataOut);
			SET_INT_TO_JSON("Data size", ptBinData->u32Size, pDataOut);
		} else {
			SET_STRING_TO_JSON("Content type", "Empty data", pDataOut);
			SET_INT_TO_JSON("Data size", 0, pDataOut);
		}

		ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);
		ptContentOut->s32StatusCode = JSONRPC_CODE_OK;
		break;

	default:
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Un-support content id");
		pDataOut = ISPD2_json_object_new_object();

		SET_STRING_TO_JSON("Content type", "Unknown", pDataOut);
		SET_INT_TO_JSON("Data size", 0, pDataOut);

		ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);
		ptContentOut->s32StatusCode = JSONRPC_CODE_OK;
		break;
	}

	UNUSED(pJsonResponse);
	UNUSED(s32Ret);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_GetBinaryData(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPD2Session	*ptSession = ptContentIn->ptSession;
	TExportDataInfo	*ptExportDataInfo = &(ptSession->tExportDataInfo);
	TBinaryData		*ptBinData = NULL;
	CVI_S32			s32Ret = CVI_SUCCESS;

	CVI_S32			s32ContentID = -1;

	if (ptContentIn->pParams) {
		GET_INT_FROM_JSON(ptContentIn->pParams, "/content", s32ContentID, s32Ret);
	}

	switch (s32ContentID) {
	case EBINARYDATA_AE_BIN_DATA:
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get AE bin");
		ptContentOut->s32StatusCode = JSONRPC_CODE_BINARY_OUTPUT_MODE;
		ptBinData = &(ptSession->tAEBinData);

		// prepare binary data
		if ((ptBinData->pu8Buffer) && (ptBinData->u32Size > 0)) {
			ptExportDataInfo->eContentType = ECONTENTDATA_AE_BIN_DATA;
		} else {
			ptExportDataInfo->eContentType = ECONTENTDATA_NONE;
		}
		ptExportDataInfo->eReleaseMode = ERELEASE_BINARY_AE_BIN;

		ptContentOut->ptBinaryOut->pvData = (CVI_VOID *)ptExportDataInfo;
		ptContentOut->ptBinaryOut->bDataValid = CVI_TRUE;
		ptContentOut->ptBinaryOut->eBinaryDataType = 0;
		break;

	case EBINARYDATA_AWB_BIN_DATA:
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get AWB bin");
		ptContentOut->s32StatusCode = JSONRPC_CODE_BINARY_OUTPUT_MODE;
		ptBinData = &(ptSession->tAWBBinData);

		// prepare binary data
		if ((ptBinData->pu8Buffer) && (ptBinData->u32Size > 0)) {
			ptExportDataInfo->eContentType = ECONTENTDATA_AWB_BIN_DATA;
		} else {
			ptExportDataInfo->eContentType = ECONTENTDATA_NONE;
		}
		ptExportDataInfo->eReleaseMode = ERELEASE_BINARY_AWB_BIN;

		ptContentOut->ptBinaryOut->pvData = (CVI_VOID *)ptExportDataInfo;
		ptContentOut->ptBinaryOut->bDataValid = CVI_TRUE;
		ptContentOut->ptBinaryOut->eBinaryDataType = 0;
		break;

	case EBINARYDATA_TUNING_BIN_DATA:
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get tuning bin");
		ptContentOut->s32StatusCode = JSONRPC_CODE_BINARY_OUTPUT_MODE;
		ptBinData = &(ptSession->tBinaryOutData);

		// prepare binary data
		if (
			(ptBinData->eDataType == EBINARYDATA_TUNING_BIN_DATA)
			&& (ptBinData->pu8Buffer)
			&& (ptBinData->u32Size > 0)
		) {
			ptExportDataInfo->eContentType = ECONTENTDATA_TUNING_BIN_DATA;
		} else {
			ptExportDataInfo->eContentType = ECONTENTDATA_NONE;
		}
		ptExportDataInfo->eReleaseMode = ERELEASE_BINARY_OUT_DATA_YES;

		ptContentOut->ptBinaryOut->pvData = (CVI_VOID *)ptExportDataInfo;
		ptContentOut->ptBinaryOut->bDataValid = CVI_TRUE;
		ptContentOut->ptBinaryOut->eBinaryDataType = 0;
		break;

	case EBINARYDATA_TOOL_DEFINITION_DATA:
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get tool definition data");
		ptContentOut->s32StatusCode = JSONRPC_CODE_BINARY_OUTPUT_MODE;
		ptBinData = &(ptSession->tBinaryOutData);

		// prepare binary data
		if (
			(ptBinData->eDataType == EBINARYDATA_TOOL_DEFINITION_DATA)
			&& (ptBinData->pu8Buffer)
			&& (ptBinData->u32Size > 0)
		) {
			ptExportDataInfo->eContentType = ECONTENTDATA_TOOL_DEFINITION_DATA;
		} else {
			ptExportDataInfo->eContentType = ECONTENTDATA_NONE;
		}
		ptExportDataInfo->eReleaseMode = ERELEASE_BINARY_OUT_DATA_YES;

		ptContentOut->ptBinaryOut->pvData = (CVI_VOID *)ptExportDataInfo;
		ptContentOut->ptBinaryOut->bDataValid = CVI_TRUE;
		ptContentOut->ptBinaryOut->eBinaryDataType = 0;
		break;

	default:
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Un-support content id");
		ptContentOut->s32StatusCode = JSONRPC_CODE_BINARY_OUTPUT_MODE;

		ptExportDataInfo->eContentType = ECONTENTDATA_NONE;
		ptExportDataInfo->eReleaseMode = ERELEASE_ALL_DATA_KEEP;

		ptContentOut->ptBinaryOut->pvData = (CVI_VOID *)ptExportDataInfo;
		ptContentOut->ptBinaryOut->bDataValid = CVI_TRUE;
		ptContentOut->ptBinaryOut->eBinaryDataType = 0;
		break;
	}

	UNUSED(pJsonResponse);
	UNUSED(s32Ret);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_SetBinaryData(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPDeviceInfo	*ptDevInfo = ptContentIn->ptDeviceInfo;
	TISPD2Session	*ptSession = ptContentIn->ptSession;
	TBinaryData		*ptBinaryInData = &(ptSession->tBinaryInData);
	CVI_S32			s32Ret = CVI_SUCCESS;

	CVI_S32			s32ContentID = -1;
	CVI_U32			u32DataSize = 0;
	const CVI_CHAR *pszTemp;

	if (ptContentIn->pParams) {
		GET_INT_FROM_JSON(ptContentIn->pParams, "/content", s32ContentID, s32Ret);
		GET_INT_FROM_JSON(ptContentIn->pParams, "/size", u32DataSize, s32Ret);
	}

	if (s32ContentID == EBINARYDATA_RAW_DATA && !CVI_ISPD2_Utils_IsRawReplayMode()) {
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INVALID_REQUEST,
				"Not replay mode!!!");
		return CVI_FAILURE;
	}

	if (u32DataSize == 0) {
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Binary size => 0");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INVALID_PARAMS,
			"Un-support content id)");
		return CVI_FAILURE;
	}

	s32Ret = CVI_SUCCESS;

	switch (s32ContentID) {
	case EBINARYDATA_TUNING_BIN_DATA:
		if (u32DataSize > ISP_DAEMON2_TUNING_BIN_MAX_SIZE) {
			ISP_DAEMON2_DEBUG_EX(LOG_ERR, "Tuning bin size (%u) over limit (%u)",
				u32DataSize, (CVI_U32)ISP_DAEMON2_TUNING_BIN_MAX_SIZE);
			CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INVALID_PARAMS,
				"Tuning bin size over limit");

			s32Ret = CVI_FAILURE;
			break;
		}
		// if (ptBinaryInData->u32Size > 0) {
		//	ISP_DAEMON2_DEBUG(LOG_DEBUG, "Previous recv. binary command not finish, reset");
		// }
		ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "Set to recv. tuning bin (%u)", u32DataSize);

		ptSession->bKeepBinaryInDataInfoOnce = CVI_TRUE;
		ptBinaryInData->eDataType = EBINARYDATA_TUNING_BIN_DATA;
		ptBinaryInData->eDataState = EBINARYSTATE_INITIAL;
		ptBinaryInData->u32Size = u32DataSize;
		ptBinaryInData->u32RecvSize = 0;
		ptBinaryInData->pu8Buffer = CVI_NULL;
		ptBinaryInData->u32BufferSize = u32DataSize;
		// get import bin type
		GET_STRING_FROM_JSON(ptContentIn->pParams, "/bin_type", pszTemp, s32Ret);
		if (s32Ret == CVI_SUCCESS) {
			ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "debug, get the bin_type: %s\n", pszTemp);
			snprintf(ptDevInfo->acImportBinType, 32, "%s", pszTemp);
		}
		break;
	case EBINARYDATA_RAW_DATA:
		s32Ret = CVI_ISPD2_CBFunc_RecvRawReplayDataInfo(ptContentIn, ptContentOut, pJsonResponse);
		if (s32Ret != CVI_SUCCESS) {
			return s32Ret;
		}

		ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "set to recv raw data: %u", u32DataSize);

		TRawReplayHandle *pRawReplayHandle = &(ptSession->tRawReplayHandle);

		if (pRawReplayHandle->u32DataSize < u32DataSize) {
			ISP_DAEMON2_DEBUG(LOG_DEBUG, "out of data buffer size");
			CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INVALID_PARAMS,
				"out of data buffer size.");

			s32Ret = CVI_FAILURE;
		} else {
			ptSession->bKeepBinaryInDataInfoOnce = CVI_TRUE;
			ptBinaryInData->eDataType = EBINARYDATA_RAW_DATA;
			ptBinaryInData->eDataState = EBINARYSTATE_INITIAL;
			ptBinaryInData->u32Size = u32DataSize;
			ptBinaryInData->u32RecvSize = 0;
			ptBinaryInData->pu8Buffer = pRawReplayHandle->data;
			ptBinaryInData->u32BufferSize = pRawReplayHandle->u32DataSize;
		}
		break;
	default:
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Un-support content id");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INVALID_PARAMS,
			"Un-support content id)");

		s32Ret = CVI_FAILURE;
		break;
	}

	UNUSED(pJsonResponse);

	return s32Ret;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_StartBracketing(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPD2Session	*ptSession = ptContentIn->ptSession;
	TFrameData		*ptFrameData = &(ptSession->tFrameData);
	CVI_S32			s32Ret = CVI_SUCCESS;
	CVI_BOOL		bAE10Raw = CVI_FALSE;

	if (ptContentIn->pParams) {
		int Temp = 0;

		GET_INT_FROM_JSON(ptContentIn->pParams, "/ae10raw", Temp, s32Ret);
		bAE10Raw = (Temp > 0) ? CVI_TRUE : CVI_FALSE;
	}

	if (bAE10Raw) {
		CVI_ISP_AEBracketingSetSimple(CVI_TRUE);
		ptFrameData->bAE10RAWMode = CVI_TRUE;
	} else {
		ptFrameData->bAE10RAWMode = CVI_FALSE;
	}

	if (CVI_ISP_AEBracketingStart(ptSession->s32ViPipe) != CVI_SUCCESS) {
		// disarm the global bracketing state again, a failed start must not
		// leave simple-bracketing latched for every later grab
		CVI_ISP_AEBracketingSetSimple(CVI_FALSE);
		ptFrameData->bAE10RAWMode = CVI_FALSE;

		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"AE Bracketing start fail");
		return CVI_FAILURE;
	}

	UNUSED(pJsonResponse);
	UNUSED(s32Ret);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_FinishBracketing(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPD2Session	*ptSession = ptContentIn->ptSession;

	CVI_ISP_AEBracketingSetSimple(CVI_FALSE);

	if (CVI_ISP_AEBracketingFinish(ptSession->s32ViPipe) != CVI_SUCCESS) {
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"AE Bracketing finish fail");
		return CVI_FAILURE;
	}

	UNUSED(pJsonResponse);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_GetBracketingData(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPD2Session		*ptSession = ptContentIn->ptSession;
	TFrameData			*ptFrameData = &(ptSession->tFrameData);
	TGetFrameInfo		*pstFrameInfo = &(ptFrameData->stFrameInfo);
	CVI_S32				s32Ret = CVI_SUCCESS;

	TFrameHeader		stFrameHeader;
	ISP_PUB_ATTR_S		stPubAttr;
	CVI_S32				ViPipe, ViChn;
	CVI_U32				u32CropWidth, u32CropHeight;

	CVI_S16				s16LeEV = 0;
	CVI_S16				s16SeEV = 0;
	CVI_U32				u32TotalFrames = 1;
	CVI_BOOL			bTightlyMode = CVI_FALSE;

	ViPipe = ptSession->s32ViPipe;
	ViChn = ptSession->s32ViChn;

	if (ptContentIn->pParams) {
		// Due to fix tightly mode to FALSE, force frames to 1
		// GET_INT_FROM_JSON(ptContentIn->pParams, "/frames", u32TotalFrames, s32Ret);
		GET_INT_FROM_JSON(ptContentIn->pParams, "/leEV", s16LeEV, s32Ret);
		GET_INT_FROM_JSON(ptContentIn->pParams, "/seEV", s16SeEV, s32Ret);
	}

	CVI_ISPD2_ReleaseFrameData(ptSession);

	if ((!bTightlyMode) && (u32TotalFrames > 1)) {
		ISP_DAEMON2_DEBUG(LOG_WARNING, "RAW multiple frame function only support 1 frame in non-tightly mode");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INVALID_PARAMS,
			"YUV multiple frame function only support 1 frame in non-tightly mode!)");

		return CVI_FAILURE;
	}

	if (CVI_ISP_GetPubAttr(ViPipe, &stPubAttr) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Get Pub Attr fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"ISP Get pub attr fail");

		return CVI_FAILURE;
	}

	ptFrameData->bTightlyMode = bTightlyMode;
	pstFrameInfo->ViPipe = ViPipe;
	pstFrameInfo->ViChn = ViChn;
	u32CropWidth = stPubAttr.stWndRect.u32Width;
	u32CropHeight = stPubAttr.stWndRect.u32Height;

	if (CVI_ISPD2_GetRAWFrameInfo(pstFrameInfo, &stFrameHeader) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get RAW frame info fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Get RAW frame info fail");

		return CVI_FAILURE;
	}

	// WDR (fusion frame > 1) raw size is variable, use 1.15 times buffer size
	if (stFrameHeader.fusionFrame > 1) {
		stFrameHeader.size *= 1.15;
		stFrameHeader.size = MULTIPLE_4(stFrameHeader.size);
		u32TotalFrames *= stFrameHeader.fusionFrame;
	}

	ISP_DAEMON2_DEBUG_EX(LOG_INFO, "Multiple RAW Frames (%u), W/H : %u x %u, Crop W/H : %u x %u, Size : %u\n"
		"Fusion frame = %u, BayerID : %u, Compress : %d",
		u32TotalFrames,
		stFrameHeader.width, stFrameHeader.height, u32CropWidth, u32CropHeight, stFrameHeader.size,
		stFrameHeader.fusionFrame, stFrameHeader.bayerID, stFrameHeader.compress);

	// initialize raw header and buffer
	ptFrameData->u32RawFrameSize = stFrameHeader.size;
	ptFrameData->u32TotalFrames = u32TotalFrames;
	if (CVI_ISPD2_InitRAWFrameBuffer(ptFrameData, &stFrameHeader, u32TotalFrames,
			u32CropWidth, u32CropHeight) != CVI_SUCCESS) {
		CVI_ISPD2_ReleaseFrameData(ptSession);

		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Init RAW frame buffer fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Init RAW frame buffer fail (Failed to allocate memory. Please decrease the number of frame or uncheck the \"Capture raw tightly\" checkbox.)");

		return CVI_FAILURE;
	}

	ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "Bracketing exposure leEV = %d, seEV = %d",
		s16LeEV, s16SeEV);

	CVI_ISP_AEBracketingSetExpsoure(ViPipe, s16LeEV, s16SeEV);
	usleep(200*1000);

	// Get Reg dump
	if (!ptFrameData->bAE10RAWMode) {
		if (CVI_ISPD2_UpdateRegDump(ptFrameData) != CVI_SUCCESS) {
			CVI_ISPD2_ReleaseFrameData(ptSession);

			ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get Reg dump fail");
			CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
				"Get Reg dump fail");

			return CVI_FAILURE;
		}
	}

	if (CVI_ISPD2_GetMultiplyRAW(ptFrameData, u32TotalFrames) != CVI_SUCCESS) {
		CVI_ISPD2_ReleaseFrameData(ptSession);

		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get RAW frames fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Get RAW frames fail");

		return CVI_FAILURE;
	}

	// Get RAW header
	if (CVI_ISPD2_UpdateRAWHeader(ptFrameData) != CVI_SUCCESS) {
		CVI_ISPD2_ReleaseFrameData(ptSession);

		ISP_DAEMON2_DEBUG(LOG_DEBUG, "CVI_ISPD2_UpdateRAWHeader fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Update RAW Header fail");

		return CVI_FAILURE;
	}

	// Get RAW info.
	if (CVI_ISPD2_UpdateRAWInfo(ptFrameData) != CVI_SUCCESS) {
		CVI_ISPD2_ReleaseFrameData(ptSession);

		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Get RAW info fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Get RAW info fail");

		return CVI_FAILURE;
	}

	// Get 3A data
	if (!ptFrameData->bAE10RAWMode) {
		if (CVI_ISPD2_Update3AData(ptFrameData, ptSession) != CVI_SUCCESS) {
			CVI_ISPD2_ReleaseFrameData(ptSession);

			CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
				"Get 3A data fail");

			return CVI_FAILURE;
		}
	}

	ptFrameData->u32MemOffset = 0;
	ptFrameData->u32CurFrame = 0;

	// compose JSON data
	JSONObject	*pDataOut = ISPD2_json_object_new_object();
	TRAWHeader	*ptRAWHeader = ptFrameData->pstRAWHeader;
	CVI_U32		u32DataSize = sizeof(TRAWHeader) + ptRAWHeader->size;

	SET_STRING_TO_JSON("Content type", "Bracketing RAW multiple frames", pDataOut);
	SET_INT_TO_JSON("Frame count", u32TotalFrames, pDataOut);
	SET_INT_TO_JSON("Data size", u32DataSize, pDataOut);

	SET_STRING_TO_JSON("Raw info log", (char *)ptFrameData->pu8RawInfo, pDataOut);

	if (!ptFrameData->bAE10RAWMode) {
		SET_STRING_TO_JSON("Reg dump log", (char *)ptFrameData->pu8RegDump, pDataOut);
		SET_STRING_TO_JSON("AE log", (char *)ptFrameData->pu8AELogBuffer, pDataOut);
		SET_STRING_TO_JSON("AWB log", (char *)ptFrameData->pu8AWBLogBuffer, pDataOut);
	}

	ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);
	ptContentOut->s32StatusCode = JSONRPC_CODE_OK;

	UNUSED(s32Ret);

	return CVI_SUCCESS;
}

static CVI_S32 CVI_ISPD2_WriteI2C(I2C_DEVICE device, uint8_t *buffer)
{
	CVI_S32 s32Ret = 0;

	if (buffer == NULL) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "buffer is NULL\n");
		return -1;
	}

	if ((device.addrBytes == 0) || (device.addrBytes >= 3)) {
		ISP_DAEMON2_DEBUG_EX(LOG_ERR,
			"addrBytes[%d] should be greater than 0 and less than 3\n",
			device.addrBytes);
		return -1;
	}

	s32Ret = i2cInit(device.devId, device.devAddr);
	if (s32Ret != 0) {
		ISP_DAEMON2_DEBUG_EX(LOG_ERR, "open i2c bus[%d] fail\n", device.devId);
		return s32Ret;
	}

	s32Ret = i2cWrite(device.startAddr, device.addrBytes, buffer, device.length);
	if (s32Ret != 0) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "i2cWrite fail\n");
	}

	i2cExit();
	return s32Ret;
}

static CVI_S32 CVI_ISPD2_ReadI2C(I2C_DEVICE device, uint8_t *buffer)
{
	CVI_S32 s32Ret = 0;

	if (buffer == NULL) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "buffer is NULL\n");
		return -1;
	}

	if ((device.addrBytes < 1) || (device.addrBytes > 2)) {
		ISP_DAEMON2_DEBUG_EX(LOG_ERR, "addrBytes[%d] should be [1, 2]\n", device.addrBytes);
		return -1;
	}

	s32Ret = i2cInit(device.devId, device.devAddr);
	if (s32Ret != 0) {
		ISP_DAEMON2_DEBUG_EX(LOG_ERR, "open i2c bus[%d] fail\n", device.devId);
		return s32Ret;
	}

	s32Ret = i2cRead(device.startAddr, device.addrBytes, buffer, device.length);
	if (s32Ret != 0) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "i2cRead fail\n");
	}

	i2cExit();
	return s32Ret;
}

CVI_S32 CVI_ISPD2_CBFunc_I2cRead(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_S32 s32Ret = CVI_SUCCESS;
	I2C_DEVICE device;

	memset(&device, 0, sizeof(device));

	if (ptContentIn->pParams == NULL) {
		CVI_ISPD2_Utils_ComposeMissParameterErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	GET_INT_FROM_JSON(ptContentIn->pParams, "/Device ID", device.devId, s32Ret);
	GET_INT_FROM_JSON(ptContentIn->pParams, "/Device Address", device.devAddr, s32Ret);
	GET_INT_FROM_JSON(ptContentIn->pParams, "/Address Bytes", device.addrBytes, s32Ret);
	GET_INT_FROM_JSON(ptContentIn->pParams, "/Start", device.startAddr, s32Ret);
	GET_INT_FROM_JSON(ptContentIn->pParams, "/Length", device.length, s32Ret);

	// same contract as I2cWrite: no bus access built from default/zero fields
	if (s32Ret != CVI_SUCCESS) {
		CVI_ISPD2_Utils_ComposeMissParameterErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	ISP_DAEMON2_DEBUG_EX(LOG_INFO, "Device info, devid:%d, devAddr:%d\n"
		"addrBytes:%d, startAddr:%d, length:%d",
		device.devId, device.devAddr, device.addrBytes, device.startAddr, device.length);

	CVI_U8 *buffer = (CVI_U8 *)calloc(1, device.length);

	if (buffer == NULL) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Allocate i2c buffer fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Allocate i2c buffer fail");
		return CVI_FAILURE;
	}

	if (CVI_ISPD2_ReadI2C(device, buffer) != CVI_SUCCESS) {
		SAFE_FREE(buffer);
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"i2c read fail");
		return CVI_FAILURE;
	}


	JSONObject *pDataOut = ISPD2_json_object_new_object();

	SET_INT_ARRAY_TO_JSON("I2C Data", device.length, buffer, pDataOut);
	ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);
	ptContentOut->s32StatusCode = JSONRPC_CODE_OK;

	SAFE_FREE(buffer);
	UNUSED(s32Ret);

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISPD2_CBFunc_I2cWrite(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_S32 s32Ret = CVI_SUCCESS;
	I2C_DEVICE device;

	memset(&device, 0, sizeof(device));

	if (ptContentIn->pParams == NULL) {
		CVI_ISPD2_Utils_ComposeMissParameterErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	GET_INT_FROM_JSON(ptContentIn->pParams, "/Device ID", device.devId, s32Ret);
	GET_INT_FROM_JSON(ptContentIn->pParams, "/Device Address", device.devAddr, s32Ret);
	GET_INT_FROM_JSON(ptContentIn->pParams, "/Address Bytes", device.addrBytes, s32Ret);
	GET_INT_FROM_JSON(ptContentIn->pParams, "/Start", device.startAddr, s32Ret);
	GET_INT_FROM_JSON(ptContentIn->pParams, "/Length", device.length, s32Ret);

	// never issue a bus transaction built from default/zero fields
	if (s32Ret != CVI_SUCCESS) {
		CVI_ISPD2_Utils_ComposeMissParameterErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	ISP_DAEMON2_DEBUG_EX(LOG_INFO, "Device info, devid:%d, devAddr:%d\n"
		"addrBytes:%d, startAddr:%d, length:%d",
		device.devId, device.devAddr, device.addrBytes, device.startAddr, device.length);

	CVI_U8 *buffer = (CVI_U8 *)calloc(1, device.length);

	if (buffer == NULL) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Allocate i2c buffer fail");
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"Allocate i2c buffer fail");
		return CVI_FAILURE;
	}

	GET_INT_ARRAY_FROM_JSON(ptContentIn->pParams, "/I2C Data", device.length, CVI_U8, buffer, s32Ret)

	if (s32Ret != CVI_SUCCESS) {
		SAFE_FREE(buffer);
		CVI_ISPD2_Utils_ComposeMissParameterErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	if (CVI_ISPD2_WriteI2C(device, buffer) != CVI_SUCCESS) {
		SAFE_FREE(buffer);
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INTERNAL_API_ERROR,
			"i2c write fail");
		return CVI_FAILURE;
	}

	SAFE_FREE(buffer);

	UNUSED(pJsonResponse);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
#define REG_GS_BUF_SIZE 128
#define REG_BLOCK_LEN 32
CVI_S32 CVI_ISPD2_CBFunc_RegGet(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_S32 s32Ret = CVI_SUCCESS;
	const char *reg_get_addr = NULL;
	char *endptr;
	uint64_t phy_addr;
	uint32_t reg_block_val;
	void *vir_addr = NULL;
	char reg_block_val_str[REG_BLOCK_LEN] = {0};

	if (ptContentIn->pParams == NULL) {
		CVI_ISPD2_Utils_ComposeMissParameterErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	GET_STRING_FROM_JSON(ptContentIn->pParams, "/REG_GET_ADDR", reg_get_addr, s32Ret);

	if ((s32Ret != CVI_SUCCESS) || (reg_get_addr == NULL)) {
		CVI_ISPD2_Utils_ComposeMissParameterErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	ISP_DAEMON2_DEBUG_EX(LOG_INFO, "reg get addr: %s\n", reg_get_addr);

	phy_addr = strtoull(reg_get_addr, &endptr, 16);

	if (*endptr != '\0') {
		ISP_DAEMON2_DEBUG(LOG_ERR, "fail to get the register address!");
		return CVI_FAILURE;
	}

	vir_addr = CVI_SYS_Mmap(phy_addr, REG_BLOCK_LEN);

	if (vir_addr == NULL) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "fail to map the register phy address!");
		return CVI_FAILURE;
	}

	reg_block_val = *((uint32_t *)vir_addr);

	CVI_SYS_Munmap(vir_addr, REG_BLOCK_LEN);

	JSONObject *pDataOut = ISPD2_json_object_new_object();

	snprintf(reg_block_val_str, REG_BLOCK_LEN, "0x%x", reg_block_val);

	SET_STRING_TO_JSON("Reg value", reg_block_val_str, pDataOut);
	ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "address: %s, value: %s\n", reg_get_addr, reg_block_val_str);

	ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);
	ptContentOut->s32StatusCode = JSONRPC_CODE_OK;

	UNUSED(s32Ret);

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISPD2_CBFunc_RegSet(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	CVI_S32 s32Ret = CVI_SUCCESS;
	const char *reg_set_addr = NULL;
	const char *reg_set_val = NULL;
	char *endptr;
	uint64_t phy_addr;
	uint64_t set_val;
	void *vir_addr = NULL;

	if (ptContentIn->pParams == NULL) {
		CVI_ISPD2_Utils_ComposeMissParameterErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	GET_STRING_FROM_JSON(ptContentIn->pParams, "/REG_SET_ADDR", reg_set_addr, s32Ret);
	GET_STRING_FROM_JSON(ptContentIn->pParams, "/REG_SET_VAL", reg_set_val, s32Ret);

	if ((s32Ret != CVI_SUCCESS) || (reg_set_addr == NULL) || (reg_set_val == NULL)) {
		CVI_ISPD2_Utils_ComposeMissParameterErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	ISP_DAEMON2_DEBUG_EX(LOG_INFO, "reg set addr: %s\n", reg_set_addr);
	ISP_DAEMON2_DEBUG_EX(LOG_INFO, "reg set value: %s\n", reg_set_val);

	phy_addr = strtoull(reg_set_addr, &endptr, 16);

	if (*endptr != '\0') {
		ISP_DAEMON2_DEBUG(LOG_ERR, "fail to get the register address!");
		return CVI_FAILURE;
	}

	set_val = strtoull(reg_set_val, &endptr, 16);

	if (*endptr != '\0') {
		ISP_DAEMON2_DEBUG(LOG_ERR, "fail to get the register set value!");
		return CVI_FAILURE;
	}

	vir_addr = CVI_SYS_Mmap(phy_addr, REG_BLOCK_LEN);

	if (vir_addr == NULL) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "fail to map the register phy address!");
		return CVI_FAILURE;
	}

	*((uint32_t *)vir_addr) = (set_val & 0xffffffff);

	CVI_SYS_Munmap(vir_addr, REG_BLOCK_LEN);

	UNUSED(s32Ret);
	UNUSED(ptContentOut);
	UNUSED(pJsonResponse);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_Uart_Close(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPDaemon2Info *ptObject = CVI_ISPD2_Uart_GetDaemon2Info();

	ptObject->bServiceThreadRunning = CVI_FALSE;

	UNUSED(ptContentIn);
	UNUSED(ptContentOut);
	UNUSED(pJsonResponse);

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
// TNR MO motion map (MoMp) snapshot over JSON-RPC: the two-step handshake
// mirrors the dumpyuv / exportbin pair -- GetMmapSts latches one snapshot into
// the session (JSON describes it), GetMmapStsData streams that exact latched
// copy as [16B TISPD2MoMapStsHdr][2bpp data] with no JSON reply (-32300), so
// the announced "Data size" and the payload never disagree.
// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetMmapSts(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPD2Session		*ptSession = ptContentIn->ptSession;
	TBinaryData			*ptBinaryData = &(ptSession->tMmapStsData);
	CVI_MMAP_STS_INFO_S	stInfo;
	TISPD2MoMapStsHdr	*ptHdr;
	CVI_U32				u32BufferSize = (CVI_U32)sizeof(TISPD2MoMapStsHdr)
							+ CVI_MMAP_STS_DATA_MAX;

	// a failed fetch must not leave a previous snapshot latched: the data step
	// would otherwise stream stale content as if it answered this request
	ptBinaryData->eDataType = EBINARYDATA_NONE;
	ptBinaryData->eDataState = EBINARYSTATE_DEFAULT;
	ptBinaryData->u32Size = 0;

	// one buffer per session, reused while large enough (header + the libisp
	// export cap); keeps repeated GetMmapSts polls from churning the heap
	if ((ptBinaryData->pu8Buffer == NULL) ||
		(ptBinaryData->u32BufferSize < u32BufferSize)) {
		SAFE_FREE(ptBinaryData->pu8Buffer);
		ptBinaryData->u32BufferSize = 0;

		ptBinaryData->pu8Buffer = (CVI_U8 *)malloc(u32BufferSize);
		if (ptBinaryData->pu8Buffer == NULL) {
			ISP_DAEMON2_DEBUG(LOG_ERR, "Allocate mo map buffer fail");
			CVI_ISPD2_Utils_ComposeMessage(ptContentOut,
				JSONRPC_CODE_INTERNAL_API_ERROR, "Allocate mo map buffer fail");
			return CVI_FAILURE;
		}
		ptBinaryData->u32BufferSize = u32BufferSize;
	}

	memset(&stInfo, 0, sizeof(stInfo));

	// the header is ours: libisp fills the data area only
	if (CVI_ISP_GetMmapSts(ptSession->s32ViPipe,
		ptBinaryData->pu8Buffer + sizeof(TISPD2MoMapStsHdr),
		CVI_MMAP_STS_DATA_MAX, &stInfo) != CVI_SUCCESS) {
		ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "CVI_ISP_GetMmapSts fail (pipe %d)",
			ptSession->s32ViPipe);
		CVI_ISPD2_Utils_ComposeAPIErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	// geometry sanity: header, announced size and streamed payload must agree
	// (GetMmapSts already fails instead of overrunning, this is the contract
	// check on the values we are about to advertise and latch)
	if ((stInfo.u16Format != 0) || (stInfo.u16MapW == 0) ||
		(stInfo.u16MapH == 0) || (stInfo.u32DataSize == 0) ||
		(stInfo.u32DataSize > CVI_MMAP_STS_DATA_MAX) ||
		((CVI_U32)stInfo.u16Stride2bpp * (CVI_U32)stInfo.u16MapH != stInfo.u32DataSize)) {
		ISP_DAEMON2_DEBUG_EX(LOG_ERR,
			"Invalid mo map geometry: %ux%u, stride %u, format %u, size %u",
			stInfo.u16MapW, stInfo.u16MapH, stInfo.u16Stride2bpp,
			stInfo.u16Format, stInfo.u32DataSize);
		CVI_ISPD2_Utils_ComposeAPIErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	ptHdr = (TISPD2MoMapStsHdr *)ptBinaryData->pu8Buffer;
	ptHdr->map_w = stInfo.u16MapW;
	ptHdr->map_h = stInfo.u16MapH;
	ptHdr->stride_2bpp = stInfo.u16Stride2bpp;
	ptHdr->format = stInfo.u16Format;
	ptHdr->data_size = stInfo.u32DataSize;
	ptHdr->frame_id = stInfo.u32FrameId;

	ptBinaryData->eDataType = EBINARYDATA_MO_MAP_DATA;
	ptBinaryData->eDataState = EBINARYSTATE_DONE;
	ptBinaryData->u32Size = (CVI_U32)sizeof(TISPD2MoMapStsHdr) + stInfo.u32DataSize;

	ISP_DAEMON2_DEBUG_EX(LOG_INFO,
		"Mo map snapshot (pipe %d): %ux%u, stride %u, frame %u, %u bytes",
		ptSession->s32ViPipe, stInfo.u16MapW, stInfo.u16MapH,
		stInfo.u16Stride2bpp, stInfo.u32FrameId, stInfo.u32DataSize);

	// "Data size" is the 2bpp payload only, without the 16B header
	JSONObject *pDataOut = ISPD2_json_object_new_object();

	SET_INT_TO_JSON("Map width", stInfo.u16MapW, pDataOut);
	SET_INT_TO_JSON("Map height", stInfo.u16MapH, pDataOut);
	SET_INT_TO_JSON("Stride 2bpp", stInfo.u16Stride2bpp, pDataOut);
	SET_INT_TO_JSON("Format", stInfo.u16Format, pDataOut);
	SET_INT_TO_JSON("Data size", stInfo.u32DataSize, pDataOut);
	SET_INT_TO_JSON("Frame id", stInfo.u32FrameId, pDataOut);

	ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);

	ptContentOut->s32StatusCode = JSONRPC_CODE_OK;

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_GetMmapStsData(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	TISPD2Session	*ptSession = ptContentIn->ptSession;
	TExportDataInfo	*ptExportDataInfo = &(ptSession->tExportDataInfo);
	TBinaryData		*ptBinData = &(ptSession->tMmapStsData);

	// binary stream only: the JSON reply is skipped (-32300)
	ptContentOut->s32StatusCode = JSONRPC_CODE_BINARY_OUTPUT_MODE;

	// the latched snapshot is consumed as-is (no re-fetch) so it still matches
	// the info returned by GetMmapSts; no latch -> "NONE"
	if ((ptBinData->eDataType == EBINARYDATA_MO_MAP_DATA) &&
		(ptBinData->pu8Buffer != NULL) && (ptBinData->u32Size > 0)) {
		ptExportDataInfo->eContentType = ECONTENTDATA_MO_MAP_DATA;
		// consumed once: let Handle_BinaryOut drop the latch
		ptExportDataInfo->eReleaseMode = ERELEASE_BINARY_MO_MAP_DATA;
	} else {
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "No mo map snapshot latched");
		ptExportDataInfo->eContentType = ECONTENTDATA_NONE;
		// nothing latched: keep the session buffer for the next GetMmapSts
		// (same reason it is cached there instead of malloc/free per poll)
		ptExportDataInfo->eReleaseMode = ERELEASE_ALL_DATA_KEEP;
	}

	ptContentOut->ptBinaryOut->pvData = (CVI_VOID *)ptExportDataInfo;
	ptContentOut->ptBinaryOut->bDataValid = CVI_TRUE;
	ptContentOut->ptBinaryOut->eBinaryDataType = 0;

	UNUSED(pJsonResponse);

	return CVI_SUCCESS;
}
