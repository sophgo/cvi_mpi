/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2022. All rights reserved.
 *
 * File Name: cvi_ispd2_define.h
 * Description:
 */

#ifndef _CVI_ISPD2_DEFINE_H_
#define _CVI_ISPD2_DEFINE_H_

#include <stdio.h>
#include <stdlib.h>

#include "cvi_ispd2_version.h"
#include "cvi_ispd2_json_wrapper.h"
#include "cvi_ispd2_callback_funcs_apps_define.h"

#define JSONRPC_VERSION						"2.0"

#define JSONRPC_CODE_OK						(0)
#define JSONRPC_CODE_PARSE_ERROR			(-32700)
	// receive invalid json content
#define JSONRPC_CODE_INVALID_REQUEST		(-32600)
#define JSONRPC_CODE_METHOD_NOT_FOUND		(-32601)
#define JSONRPC_CODE_INVALID_PARAMS			(-32602)
#define JSONRPC_CODE_INTERNAL_ERROR			(-32603)

#define JSONRPC_CODE_SERVER_ERROR			(-32000)
	// Server side error (-32000 to -32099)
#define JSONRPC_CODE_INTERNAL_API_ERROR		(-32050)
	// SDK internal error
#define JSONRPC_CODE_INTERNAL_FILE_ERROR	(-32051)
	// MW internal error (target file issue)
#define JSONRPC_CODE_MISS_PARAMETER_ERROR	(-32060)
	// Can't find mandatory parameter

// #define JSONRPC_CODE_BINARY_INPUT_MODE		(-32200)
	// Equal to OK response, just notify next packet is binary data
#define JSONRPC_CODE_BINARY_OUTPUT_MODE		(-32300)
	// Skip jsonrpc response, write binray content

#define JSONRPC_RESET_RECV_STATE_METHOD		"CVI_ResetRecvState"

#define MAX_CONTENT_ERROR_MSG_LENGTH		(256)
#define MAX_TCP_DATA_SIZE_PER_TRANSMIT		(10240)		// 10K


#ifndef UNUSED
#	define UNUSED(x) { (void)(x); }
#endif // UNUSED

#ifndef MIN
#	define MIN(a, b) (((a) < (b)) ? (a) : (b))
#endif // MIN

#ifndef MAX
#	define MAX(a, b) (((a) > (b)) ? (a) : (b))
#endif // MAX

#ifndef SAFE_FREE
#	define SAFE_FREE(x) { \
	if (x) { \
		free((x)); ((x)) = NULL; \
	} \
}
#endif // SAFE_FREE

typedef struct {
	CVI_S32				s32VoDev;
	CVI_CHAR			acImportBinType[32];
	CVI_BOOL			bVPSSBindCtrl;
} TISPDeviceInfo;

// instance-back reference: every session belongs to one daemon instance
// (TCP, uart or the dump private session); needed by handlers that write
// back to their own instance's stDefaultSession
struct tagISPDaemon2Info;

// Per-connection session state: what used to live on the global TISPDeviceInfo
// but belongs to a single client (device selection, held frames, binary
// transfer and raw replay state). The TISPDeviceInfo global instance remains
// as the "default" used to seed new sessions and as internal-path fallback.
typedef struct {
	// device selection
	CVI_S32				s32ViPipe;
	CVI_S32				s32ViChn;
	CVI_S32				s32VpssGrp;
	CVI_S32				s32VpssChn;
	// held frame state
	TFrameData			tFrameData;
	TRawReplayHandle	tRawReplayHandle;
	// binary transfer state
	TBinaryData			tBinaryInData;
	TBinaryData			tBinaryOutData;
	TBinaryData			tAEBinData;
	TBinaryData			tAWBBinData;
	TBinaryData			tMmapStsData;	// latched mo map snapshot
						// (16B hdr + 2bpp data), see
						// CVI_ISP_GetMmapSts
	CVI_BOOL			bKeepBinaryInDataInfoOnce;
	// two-phase export context: filled by the export handler of THIS session,
	// consumed by Handle_BinaryOut in the same thread; per-session so
	// concurrent readers never share the scratch
	TExportDataInfo		tExportDataInfo;
	struct tagISPDaemon2Info	*ptDaemonInfo;
} TISPD2Session;

typedef struct {
	CVI_VOID			*pvData;
	CVI_BOOL			bDataValid;
	CVI_U32				eBinaryDataType;
	// CVI_U32				u32DataSize;
} TJSONRpcBinaryOut;

typedef struct {
	CVI_VOID			*pvData;
	TISPDeviceInfo		*ptDeviceInfo;
	TISPD2Session		*ptSession;
	JSONObject			*pParams;
	// CVI_U32				u32DataSize;
} TJSONRpcContentIn;

typedef struct {
	CVI_S32				s32StatusCode;
	char				szErrorMessage[MAX_CONTENT_ERROR_MSG_LENGTH];
	TJSONRpcBinaryOut	*ptBinaryOut;
} TJSONRpcContentOut;

typedef struct {
	CVI_U32	u32SquareBracketNum;
	CVI_U32	u32BracketNum;
} TPACKETINFO;

typedef CVI_S32 (*JSONRpcCBFunction)(TJSONRpcContentIn *ptContentIn,
									TJSONRpcContentOut *ptContentOut,
									JSONObject *pJsonResponse);

#endif // _CVI_ISPD2_DEFINE_H_
