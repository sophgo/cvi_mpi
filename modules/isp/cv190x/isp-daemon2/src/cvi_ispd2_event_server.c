/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2022. All rights reserved.
 *
 * File Name: cvi_ispd2_event_server.c
 * Description:
 */

#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

#if RTOS_ALIOS
#include "lwip/sockets.h"
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#endif

#include <poll.h>
#include <sys/prctl.h>

#include <sys/time.h>

#include "cvi_type.h"
#include "cvi_ispd2_define.h"
#include "cvi_ispd2_log.h"

#include "cvi_ispd2_event_server.h"
#include "cvi_ispd2_message.h"
#include "cvi_ispd2_callback_funcs_apps.h"
#include "cvi_ispd2_callback_funcs_dump.h"
#include "cvi_ispd2_uart.h"

#define MAX_CVI_UART_ALLOCATE_BUFFER_SIZE	(4096)
#define READER_BUFFER_SIZE					(4096)

// -----------------------------------------------------------------------------
#define TIME_INTERVAL_ACCEPT_POLL_MS		(200)		// 200 ms
#define TIME_INTERVAL_CVI_UART_RUN			(40)
#define	TIME_INTERVAL_PACKET_RECV			(2)			// 2 sec
#define DESTORY_WAIT_ROUND					(20)		// 20 x 100 ms = 2 sec

#define DEFAULT_BACKLOG						(128)

#define JRPC_SERVER_DEFAULT_BUF_SIZE		(16384)		// 16Kb
#define JRPC_SERVER_STEP_ADD_BUF_SIZE		(8192)		// 8Kb

// -----------------------------------------------------------------------------
#define MESSAGE_FORMAT_JSONRPC_ARRAY_READY		\
	(EMESSAGE_FORMAT_JSONRPC_ARRAY_HEAD | EMESSAGE_FORMAT_JSONRPC_ARRAY_TAIL)
#define MESSAGE_FORMAT_JSONRPC_ELEMENT_READY	\
	(EMESSAGE_FORMAT_JSONRPC_ELEMENT_HEAD | EMESSAGE_FORMAT_JSONRPC_ELEMENT_TAIL)

#define IS_COMPLETE_JSONRPC(eType) \
	(((eType & MESSAGE_FORMAT_JSONRPC_ARRAY_READY) == MESSAGE_FORMAT_JSONRPC_ARRAY_READY) \
	|| ((eType & MESSAGE_FORMAT_JSONRPC_ELEMENT_READY) == MESSAGE_FORMAT_JSONRPC_ELEMENT_READY))

#define IS_HEADER_ONLY_JSONRPC(eType) \
	((eType & EMESSAGE_FORMAT_JSONRPC_ARRAY_HEAD) || (eType & EMESSAGE_FORMAT_JSONRPC_ELEMENT_HEAD))

#define IS_PARTIAL_JSONRPC(eType)		(eType & EMESSAGE_FORMAT_JSONRPC_PARTICAL)
#define IS_BINARY_DATA(eType)			(eType & EMESSAGE_FORMAT_BINARY)

#define CONNECTINFO_RESET_RECV_BUFFER_STATUS(connectInfo) {	\
	connectInfo->u32RecvBufferOffset = 0; \
	connectInfo->eRecvBufferContentType = EEMPTY; \
}
#define CONNECTINFO_RESET_BINARY_MODE_STATUS(connectInfo) {	\
	if (connectInfo->stSession.bKeepBinaryInDataInfoOnce) { \
		connectInfo->stSession.bKeepBinaryInDataInfoOnce = CVI_FALSE; \
	} else { \
		CVI_ISPD2_ResetBinaryInStructure(&(connectInfo->stSession.tBinaryInData)); \
	} \
}

// -----------------------------------------------------------------------------
// fd ownership protocol (single-close guarantee):
// - a connection fd is owned by exactly one side at any time;
// - the reader thread unregisters its connect obj from the registry (under
//   stConnLock) BEFORE closing, and is the only side that ever close()s it;
// - DestoryService only shutdown()s fds of currently-registered objects while
//   holding stConnLock: an object found in the registry is guaranteed to still
//   own its fd (its reader cannot have closed it, since close only happens
//   after unregistering), so shutdown never hits a closed/reused fd;
// - shutdown wakes a reader blocked in select/recv with EOF but does not
//   invalidate the fd, leaving the close to the reader's normal exit path.
// -----------------------------------------------------------------------------

// ---------------------------- connection registry -----------------------------
static void CVI_ISPD2_ES_UnregisterConnection(TISPDaemon2Info *ptObject,
	TISPDaemon2ConnectInfo *ptConnectObj)
{
	pthread_mutex_lock(&(ptObject->stConnLock));
	for (CVI_U32 u32Idx = 0; u32Idx < MAX_CLIENTS; ++u32Idx) {
		if (ptObject->aptConnections[u32Idx] == ptConnectObj) {
			ptObject->aptConnections[u32Idx] = NULL;
			break;
		}
	}
	pthread_mutex_unlock(&(ptObject->stConnLock));
}

// -----------------------------------------------------------------------------
static void CVI_ISPD2_ES_HandleMessageBuffer(char *pszBuf, CVI_U32 u32BufOffset, CVI_U32 u32RecvLen,
	TISPDaemon2ConnectInfo *ptConnectObj)
{
	TISPDaemon2Info		*ptObject = ptConnectObj->ptDaemonInfo;
	TBinaryData			*ptBinaryInData = &(ptConnectObj->stSession.tBinaryInData);
	CVI_U32				u32ContentTotalSize = u32BufOffset + (CVI_U32)u32RecvLen;
	CVI_U32				u32ContentTailPos = u32ContentTotalSize - 1;
	int					iFd = ptConnectObj->iFd;

	CVI_BOOL			bBinaryMode;

	bBinaryMode = (ptBinaryInData->eDataType != EBINARYDATA_NONE);
	bBinaryMode = bBinaryMode && (
		(ptBinaryInData->eDataState == EBINARYSTATE_INITIAL)
		|| (ptBinaryInData->eDataState == EBINARYSTATE_RECV));
	bBinaryMode = bBinaryMode && (ptBinaryInData->u32Size > 0);

	if (CVI_ISPD2_Message_ResetRecvCommandChecker(pszBuf + u32BufOffset)) {
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Recv. reset command Content is BINARY content");

		CONNECTINFO_RESET_RECV_BUFFER_STATUS(ptConnectObj);
		CONNECTINFO_RESET_BINARY_MODE_STATUS(ptConnectObj);
		return;
	}

	if (!bBinaryMode) {
		// JSONRpc text mode
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Recv JSONRpc content mode");
		EPacketState eDataState;

		eDataState = CVI_ISPD2_Message_CommandChecker(&(ptConnectObj->stPacketInfo),
			pszBuf, u32BufOffset, u32ContentTailPos);
		if (eDataState == PACKET_RECEIVE_FINISH) {
			CVI_ISPD2_Message_HandleMessage(pszBuf, u32ContentTotalSize, iFd,
					&(ptObject->tHandlerInfo), &(ptObject->tDeviceInfo), ptConnectObj);
			CONNECTINFO_RESET_RECV_BUFFER_STATUS(ptConnectObj);
			CONNECTINFO_RESET_BINARY_MODE_STATUS(ptConnectObj);
		} else {
			ptConnectObj->u32RecvBufferOffset += u32RecvLen;
			ptConnectObj->eRecvBufferContentType = EPARTIAL_JSONRPC;
		}
	} else {
		// Binary mode
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Recv BINARY content mode");

		if (ptBinaryInData->pu8Buffer == CVI_NULL) {
			if (ptBinaryInData->u32Size == u32ContentTotalSize) {
				ptBinaryInData->eDataState = EBINARYSTATE_DONE;
				ptBinaryInData->pu8Buffer = (CVI_U8 *)pszBuf;
				ptBinaryInData->u32RecvSize = u32ContentTotalSize;

				CVI_ISPD2_Message_HandleBinary(pszBuf, u32ContentTotalSize, iFd,
					&(ptObject->tHandlerInfo), &(ptObject->tDeviceInfo), ptConnectObj);

				CONNECTINFO_RESET_RECV_BUFFER_STATUS(ptConnectObj);
				CONNECTINFO_RESET_BINARY_MODE_STATUS(ptConnectObj);
			} else if (ptBinaryInData->u32Size > u32ContentTotalSize) {
				ptBinaryInData->eDataState = EBINARYSTATE_RECV;
				ptBinaryInData->u32RecvSize = u32ContentTotalSize;
				ptConnectObj->u32RecvBufferOffset += u32RecvLen;
				ptConnectObj->eRecvBufferContentType = EPARTIAL_BINARY;
			} else {
				// ISP_DAEMON2_DEBUG(LOG_DEBUG, "Binary data size mismatch, reset");
				// over size
				ptBinaryInData->eDataState = EBINARYSTATE_ERROR;
				CONNECTINFO_RESET_RECV_BUFFER_STATUS(ptConnectObj);
				CONNECTINFO_RESET_BINARY_MODE_STATUS(ptConnectObj);
			}
		} else {
			if (ptBinaryInData->u32Size == (ptBinaryInData->u32RecvSize + u32ContentTotalSize)) {
				ptBinaryInData->eDataState = EBINARYSTATE_DONE;
				memcpy(ptBinaryInData->pu8Buffer + ptBinaryInData->u32RecvSize,
					pszBuf, ptBinaryInData->u32Size - ptBinaryInData->u32RecvSize);

				CVI_ISPD2_Message_HandleBinary((const char *) ptBinaryInData->pu8Buffer,
					ptBinaryInData->u32Size, iFd,
					&(ptObject->tHandlerInfo), &(ptObject->tDeviceInfo), ptConnectObj);

				CONNECTINFO_RESET_RECV_BUFFER_STATUS(ptConnectObj);
				CONNECTINFO_RESET_BINARY_MODE_STATUS(ptConnectObj);
			} else if (ptBinaryInData->u32Size > (ptBinaryInData->u32RecvSize + u32ContentTotalSize)) {
				ptBinaryInData->eDataState = EBINARYSTATE_RECV;
				memcpy(ptBinaryInData->pu8Buffer + ptBinaryInData->u32RecvSize,
					pszBuf, u32ContentTotalSize);
				ptBinaryInData->u32RecvSize += u32ContentTotalSize;
				ptConnectObj->u32RecvBufferOffset = 0;
				ptConnectObj->eRecvBufferContentType = EPARTIAL_BINARY;

			} else {
				// ISP_DAEMON2_DEBUG(LOG_DEBUG, "Binary data size mismatch, reset");
				// over size
				ptBinaryInData->eDataState = EBINARYSTATE_ERROR;
				CONNECTINFO_RESET_RECV_BUFFER_STATUS(ptConnectObj);
				CONNECTINFO_RESET_BINARY_MODE_STATUS(ptConnectObj);
			}
		}
	}
}

// -----------------------------------------------------------------------------
static void CVI_ISPD2_ES_HandleReceivedPacket(const char *pcBuffer, CVI_U32 u32BufferLen,
	TISPDaemon2ConnectInfo *ptConnectObj)
{
	TISPDaemon2Info			*ptObject = ptConnectObj->ptDaemonInfo;
	TBinaryData				*ptBinaryInData = &(ptConnectObj->stSession.tBinaryInData);

	struct timeval	tvCurrentTime;
	int interval_times = 1;

	if (ptObject->uart_fd >= 0) {
		interval_times = 10;
	}

	gettimeofday(&tvCurrentTime, NULL);

	if (
		(ptConnectObj->u32RecvBufferOffset > 0)
		&& (tvCurrentTime.tv_sec >= (ptConnectObj->tvLastRecvTime.tv_sec + TIME_INTERVAL_PACKET_RECV * interval_times))
	) {
		ISP_DAEMON2_DEBUG(LOG_DEBUG, "Reset receive buffer");
		CONNECTINFO_RESET_RECV_BUFFER_STATUS(ptConnectObj);
		CONNECTINFO_RESET_BINARY_MODE_STATUS(ptConnectObj);
	}
	ptConnectObj->tvLastRecvTime = tvCurrentTime;

	if ((ptBinaryInData->eDataState == EBINARYSTATE_INITIAL) && (ptBinaryInData->u32Size > 0)) {
		CONNECTINFO_RESET_RECV_BUFFER_STATUS(ptConnectObj);
	}

	CVI_U32			u32RecvBufOffset, u32RecvBufSize;

	u32RecvBufOffset	= ptConnectObj->u32RecvBufferOffset;
	u32RecvBufSize		= ptConnectObj->u32RecvBufferSize;

	if ((u32RecvBufSize - u32RecvBufOffset) < u32BufferLen) {
		char	*pszTemp = NULL;
		CVI_U32	u32AddedBufSize, u32ReallocBufSize;

		u32AddedBufSize = MAX(u32BufferLen, JRPC_SERVER_STEP_ADD_BUF_SIZE);
		u32AddedBufSize = (u32AddedBufSize + 3) >> 2 << 2;

		u32ReallocBufSize = u32RecvBufSize + u32AddedBufSize;

		pszTemp = (char *)realloc(ptConnectObj->pszRecvBuffer, u32ReallocBufSize * sizeof(char));
		if (pszTemp == NULL) {
			ISP_DAEMON2_DEBUG(LOG_ERR, "Reallocate receive buffer fail");
		} else {
			ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "Reallocate receive buffer from (%u) to (%u)",
				u32RecvBufSize, u32ReallocBufSize);
			ptConnectObj->pszRecvBuffer = pszTemp;
			ptConnectObj->u32RecvBufferSize = u32ReallocBufSize;
			u32RecvBufSize = ptConnectObj->u32RecvBufferSize;
		}
	}

	char		*pszBuf = ptConnectObj->pszRecvBuffer;
	CVI_U32		u32AvailableRecvBufSize = u32RecvBufSize - u32RecvBufOffset;

	if (u32AvailableRecvBufSize < u32BufferLen) {
		ISP_DAEMON2_DEBUG(LOG_WARNING, "No avaiable memory for socket command (Clean current buffer content)");
		CONNECTINFO_RESET_RECV_BUFFER_STATUS(ptConnectObj);
		CONNECTINFO_RESET_BINARY_MODE_STATUS(ptConnectObj);
		return;
	}

	memcpy((void *)pszBuf + u32RecvBufOffset, pcBuffer, sizeof(char) * u32BufferLen);

	CVI_ISPD2_ES_HandleMessageBuffer(pszBuf, u32RecvBufOffset, u32BufferLen, ptConnectObj);
}

// -----------------------------------------------------------------------------
static void CVI_ISPD2_ES_ReleaseConnectObj(TISPDaemon2ConnectInfo *ptConnectObj)
{
	CVI_ISPD2_ReleaseSession(&(ptConnectObj->stSession));
	SAFE_FREE(ptConnectObj->pszRecvBuffer);
	SAFE_FREE(ptConnectObj);
}

static void *CVI_ISPD2_ES_ReaderThread(void *hHandle);

// -----------------------------------------------------------------------------
/* AliOS posix pthread_create() with attr==NULL uses PTHREAD_DEFAULT_STACK_SIZE
 * (4 KiB unless CONFIG_PTHREAD_DEFAULT_STACK_SIZE is set).  The JSON-RPC
 * callbacks run on the reader thread and place whole ISP attribute structs on
 * the stack via CVI_ISP_GET_API/SET_API, e.g. ISP_MESH_SHADING_GAIN_LUT_ATTR_S
 * = 7 x (3 x 1369 x u16) ~= 57 KiB on cv190x -> "Task : CVI_ISPD2_ES_Rea
 * Stack Overflow!" as soon as PQtool pulls the mesh shading LUT (raw dump,
 * tuning sync).  Give every daemon thread an explicit, generous stack. */
#define ISPD2_READER_THREAD_STACK_SIZE   (128 * 1024)
#define ISPD2_SERVICE_THREAD_STACK_SIZE  (32 * 1024)

static int CVI_ISPD2_ES_CreateThread(pthread_t *pthId, size_t stackSize,
	void *(*pfnEntry)(void *), void *pArg)
{
	pthread_attr_t attr;
	int ret;

	pthread_attr_init(&attr);
	pthread_attr_setstacksize(&attr, stackSize);
	ret = pthread_create(pthId, &attr, pfnEntry, pArg);
	pthread_attr_destroy(&attr);
	return ret;
}

// -----------------------------------------------------------------------------
// accept-side connection setup, runs in the service (listen) thread
static CVI_BOOL CVI_ISPD2_ES_SetupConnection(TISPDaemon2Info *ptObject, int iNewFd)
{
	TISPDaemon2ConnectInfo	*ptConnectObj = NULL;
	pthread_t				thReaderId;

	ptConnectObj = (TISPDaemon2ConnectInfo *)calloc(1, sizeof(TISPDaemon2ConnectInfo));
	if (ptConnectObj == NULL) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Allocate client watcher fail");

		close(iNewFd);
		return CVI_FALSE;
	}

	ptConnectObj->pszRecvBuffer = (char *)calloc(JRPC_SERVER_DEFAULT_BUF_SIZE, sizeof(char));
	if (ptConnectObj->pszRecvBuffer == NULL) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Allocate client recv buffer fail");

		SAFE_FREE(ptConnectObj);
		close(iNewFd);
		return CVI_FALSE;
	}

	ptConnectObj->u32RecvBufferOffset = 0;
	ptConnectObj->u32RecvBufferSize = JRPC_SERVER_DEFAULT_BUF_SIZE;
	ptConnectObj->eRecvBufferContentType = EEMPTY;
	gettimeofday(&(ptConnectObj->tvLastRecvTime), NULL);
	ptConnectObj->ptDaemonInfo = ptObject;
	ptConnectObj->stPacketInfo.u32SquareBracketNum = 0;
	ptConnectObj->stPacketInfo.u32BracketNum = 0;
	ptConnectObj->iFd = iNewFd;

	// seed read must not race the auto-adopt write-back in Set/GetTopInfo
	pthread_mutex_lock(&(ptObject->stDefaultLock));
	CVI_ISPD2_InitialSession(&(ptConnectObj->stSession), &(ptObject->stDefaultSession));
	pthread_mutex_unlock(&(ptObject->stDefaultLock));
	ptConnectObj->stSession.ptDaemonInfo = ptObject;

	pthread_mutex_lock(&(ptObject->stConnLock));
	if (ptObject->u8ClientCount >= MAX_CLIENTS) {
		pthread_mutex_unlock(&(ptObject->stConnLock));

		ISP_DAEMON2_DEBUG(LOG_ERR, "Connection over limit");

		CVI_ISPD2_ES_ReleaseConnectObj(ptConnectObj);
		close(iNewFd);
		return CVI_FALSE;
	}
	ptObject->u8ClientCount++;
	for (CVI_U32 u32Idx = 0; u32Idx < MAX_CLIENTS; ++u32Idx) {
		if (ptObject->aptConnections[u32Idx] == NULL) {
			ptObject->aptConnections[u32Idx] = ptConnectObj;
			break;
		}
	}
	pthread_mutex_unlock(&(ptObject->stConnLock));

	if (CVI_ISPD2_ES_CreateThread(&thReaderId, ISPD2_READER_THREAD_STACK_SIZE,
			CVI_ISPD2_ES_ReaderThread, (void *)ptConnectObj) != 0) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Create reader thread fail");

		// roll back the registration and client count, tear down inline
		pthread_mutex_lock(&(ptObject->stConnLock));
		ptObject->u8ClientCount--;
		for (CVI_U32 u32Idx = 0; u32Idx < MAX_CLIENTS; ++u32Idx) {
			if (ptObject->aptConnections[u32Idx] == ptConnectObj) {
				ptObject->aptConnections[u32Idx] = NULL;
				break;
			}
		}
		pthread_mutex_unlock(&(ptObject->stConnLock));

		CVI_ISPD2_ES_ReleaseConnectObj(ptConnectObj);
		close(iNewFd);
		return CVI_FALSE;
	}
	pthread_detach(thReaderId);

	return CVI_TRUE;
}

// -----------------------------------------------------------------------------
// per-connection reader thread: select + recv loop, owns the connection fd
// from spawn to its own close (see fd ownership protocol above)
static void *CVI_ISPD2_ES_ReaderThread(void *hHandle)
{
	TISPDaemon2ConnectInfo	*ptConnectObj = (TISPDaemon2ConnectInfo *)hHandle;
	TISPDaemon2Info			*ptObject = ptConnectObj->ptDaemonInfo;
	char					*pszBuf = (char *)malloc(READER_BUFFER_SIZE);
	int						iFd = ptConnectObj->iFd;
	fd_set					stReadFd;
	struct timeval			tvTimeout;
	ssize_t					lReadLen;
	int						iSelRet;

	prctl(PR_SET_NAME, "CVI_ISPD2_ES_Reader", 0, 0, 0);

	if (pszBuf != NULL) {
		while (ptObject->bServiceThreadRunning) {
			FD_ZERO(&stReadFd);
			FD_SET(iFd, &stReadFd);
			tvTimeout.tv_sec = 1;
			tvTimeout.tv_usec = 0;

			iSelRet = select(iFd + 1, &stReadFd, NULL, NULL, &tvTimeout);

			if (iSelRet < 0) {
				if (errno == EINTR) {
					ISP_DAEMON2_DEBUG(LOG_DEBUG, "EINTR be caught");
					continue;
				}
				ISP_DAEMON2_DEBUG_EX(LOG_ERR, "Select fail (%d)\"%s\"", errno, strerror(errno));
				break;
			}
			if (iSelRet == 0) {
				// timeout: re-check the running flag so shutdown is honored
				continue;
			}

			lReadLen = recv(iFd, pszBuf, READER_BUFFER_SIZE, 0);
			if (lReadLen > 0) {
				CVI_ISPD2_ES_HandleReceivedPacket(pszBuf, (CVI_U32)lReadLen, ptConnectObj);
			} else if (lReadLen == 0) {
				ISP_DAEMON2_DEBUG(LOG_DEBUG, "Client close");
				break;
			} else {
				if (errno == EINTR) {
					ISP_DAEMON2_DEBUG(LOG_DEBUG, "EINTR be caught");
					continue;
				}
				ISP_DAEMON2_DEBUG_EX(LOG_ERR, "Read error (%d)\"%s\"", errno, strerror(errno));
				break;
			}
		}
	}

	// unregister first: past this point DestoryService will no longer touch
	// this fd, so this thread is the only one that may close it
	CVI_ISPD2_ES_UnregisterConnection(ptObject, ptConnectObj);

	pthread_mutex_lock(&(ptObject->stConnLock));
	ptObject->u8ClientCount--;
	pthread_mutex_unlock(&(ptObject->stConnLock));

	CVI_ISPD2_ES_ReleaseConnectObj(ptConnectObj);
	close(iFd);

	SAFE_FREE(pszBuf);

	pthread_exit(NULL);

	return 0;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_ES_CreateService(TISPDaemon2Info *ptObject, uint16_t u16ServicePort)
{
	struct sockaddr_in	stSockAddr;
	int					iListenFd;
	int					on = 1;

	memset(&stSockAddr, 0, sizeof(stSockAddr));
	stSockAddr.sin_family = AF_INET;
	stSockAddr.sin_port = htons(u16ServicePort);
	stSockAddr.sin_addr.s_addr = htonl(INADDR_ANY);

	iListenFd = socket(AF_INET, SOCK_STREAM, 0);
	if (iListenFd < 0) {
		ISP_DAEMON2_DEBUG_EX(LOG_ERR, "Create listen socket fail (%d)\"%s\"",
			errno, strerror(errno));
		return CVI_FAILURE;
	}

	if (setsockopt(iListenFd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(int)) != 0) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Set SO_REUSEADDR fail");

		close(iListenFd);
		return CVI_FAILURE;
	}

	if (bind(iListenFd, (struct sockaddr *)&stSockAddr, sizeof(struct sockaddr_in)) != 0) {
		ISP_DAEMON2_DEBUG_EX(LOG_ERR, "Bind port %u fail (%d)\"%s\"",
			u16ServicePort, errno, strerror(errno));

		close(iListenFd);
		return CVI_FAILURE;
	}

	if (listen(iListenFd, DEFAULT_BACKLOG) != 0) {
		ISP_DAEMON2_DEBUG_EX(LOG_ERR, "Listen fail (%d)\"%s\"", errno, strerror(errno));

		close(iListenFd);
		return CVI_FAILURE;
	}

	ptObject->iListenFd = iListenFd;

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
static void *CVI_ISPD2_ES_ServiceThread(void *hHandle)
{
	prctl(PR_SET_NAME, "CVI_ISPD2_ES_Service", 0, 0, 0);
	TISPDaemon2Info *ptObject = (TISPDaemon2Info *)hHandle;

	ptObject->bServiceThreadRunning = CVI_TRUE;

	while (ptObject->bServiceThreadRunning) {
		struct pollfd		stPollFd;
		struct sockaddr_in	stConnAddr;
		socklen_t			u32AddrLen = sizeof(struct sockaddr_in);
		int					iNewFd;

		stPollFd.fd = ptObject->iListenFd;
		stPollFd.events = POLLIN;

		// bounded poll so a shutdown flag flip is always seen; close() of the
		// listening socket happens only after this thread is joined
		if (poll(&stPollFd, 1, TIME_INTERVAL_ACCEPT_POLL_MS) < 0) {
			if (errno != EINTR) {
				ISP_DAEMON2_DEBUG_EX(LOG_ERR, "Poll listen socket fail (%d)\"%s\"",
					errno, strerror(errno));
				break;
			}
			continue;
		}

		if (stPollFd.revents & POLLNVAL) {
			// listen fd invalid (CreateService failed / already closed):
			// exiting beats spinning on a dead fd
			ISP_DAEMON2_DEBUG(LOG_ERR, "Listen socket invalid, stop accept loop");
			break;
		}

		if (!(stPollFd.revents & POLLIN)) {
			continue;
		}

		iNewFd = accept(ptObject->iListenFd, (struct sockaddr *)&stConnAddr, &u32AddrLen);
		if (iNewFd < 0) {
			if (errno != EINTR) {
				ISP_DAEMON2_DEBUG_EX(LOG_ERR, "Accept fail (%d)\"%s\"", errno, strerror(errno));
			}
			continue;
		}

		CVI_ISPD2_ES_SetupConnection(ptObject, iNewFd);
	}

	pthread_exit(NULL);

	return 0;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_ES_RunService(TISPDaemon2Info *ptObject)
{
	if (ptObject->bServiceThreadRunning == CVI_TRUE) {
		return CVI_FAILURE;
	}

	if (CVI_ISPD2_ES_CreateThread(&(ptObject->thDaemonThreadId), ISPD2_SERVICE_THREAD_STACK_SIZE,
			CVI_ISPD2_ES_ServiceThread, (void *)ptObject) != 0) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Create service thread fail");
		return CVI_FAILURE;
	}

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_ES_DestoryService(TISPDaemon2Info *ptObject)
{
	if (ptObject->bServiceThreadRunning != CVI_TRUE) {
		return CVI_FAILURE;
	}
	ptObject->bServiceThreadRunning = CVI_FALSE;

	// wake every live reader so its select/recv returns and it walks the
	// normal exit path (unregister -> release -> close) on its own
	pthread_mutex_lock(&(ptObject->stConnLock));
	for (CVI_U32 u32Idx = 0; u32Idx < MAX_CLIENTS; ++u32Idx) {
		TISPDaemon2ConnectInfo *ptConnectObj = ptObject->aptConnections[u32Idx];

		if (ptConnectObj != NULL) {
			shutdown(ptConnectObj->iFd, SHUT_RDWR);
		}
	}
	pthread_mutex_unlock(&(ptObject->stConnLock));

	// no new accepts past this point
	pthread_join(ptObject->thDaemonThreadId, NULL);
	ptObject->thDaemonThreadId = 0;

	close(ptObject->iListenFd);
	ptObject->iListenFd = -1;

	// readers are detached: wait (bounded) for them to finish their cleanup
	// instead of joining unjoinable threads
	for (int i = 0; (i < DESTORY_WAIT_ROUND) && (ptObject->u8ClientCount > 0); ++i) {
		usleep(100 * 1000);
	}

	CVI_ISPD2_Dump_Stop();

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------

// ---------------------------- uart service API -------------------------------
static void cvi_uart_run(TISPDaemon2ConnectInfo	*ptConnectObj)
{
	TISPDaemon2Info *ptObject = ptConnectObj->ptDaemonInfo;
	char *pBuf = malloc(MAX_CVI_UART_ALLOCATE_BUFFER_SIZE);

	if (pBuf == NULL) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Allocate uart read buffer fail");
		return;
	}

	int len = MAX_CVI_UART_ALLOCATE_BUFFER_SIZE;

	memset(pBuf, 0, len);

	int recv_len = uart_recv(ptObject->uart_fd, pBuf, len);
	// int recv_len = read(ptObject->uart_fd, pBuf, len);

	if (strncmp(pBuf, "q", 1) == 0) { // forced stop by typing 'q' when use uart tool
		ptObject->bServiceThreadRunning = CVI_FALSE;
	}
	// printf("total_len:%d\n", recv_len);
	if (recv_len > 0) {
		// printf("%s\n\n", pBuf);
		CVI_ISPD2_ES_HandleReceivedPacket(pBuf, recv_len, ptConnectObj);
	}
	free(pBuf);
}

// -----------------------------------------------------------------------------
static void *CVI_ISPD2_ES_ServiceThread_Uart(void *hHandle)
{
	TISPDaemon2Info *ptObject = (TISPDaemon2Info *)hHandle;
	TISPDaemon2ConnectInfo	*ptConnectObj = NULL;

	prctl(PR_SET_NAME, "ISPD2_ES_Service_uart", 0, 0, 0);

	ptConnectObj = (TISPDaemon2ConnectInfo *)calloc(1, sizeof(TISPDaemon2ConnectInfo));
	if (ptConnectObj == NULL) {
		return 0;
	}

	ptConnectObj->pszRecvBuffer = (char *)calloc(JRPC_SERVER_DEFAULT_BUF_SIZE, sizeof(char));
	if (ptConnectObj->pszRecvBuffer == NULL) {
		SAFE_FREE(ptConnectObj);
		return 0;
	}

	ptConnectObj->u32RecvBufferOffset = 0;
	ptConnectObj->u32RecvBufferSize = JRPC_SERVER_DEFAULT_BUF_SIZE;
	ptConnectObj->eRecvBufferContentType = EEMPTY;
	gettimeofday(&(ptConnectObj->tvLastRecvTime), NULL);
	ptConnectObj->ptDaemonInfo = ptObject;
	ptConnectObj->iFd = ptObject->uart_fd;
	memset(&(ptConnectObj->stPacketInfo), 0, sizeof(TPACKETINFO));
	pthread_mutex_lock(&(ptObject->stDefaultLock));
	CVI_ISPD2_InitialSession(&(ptConnectObj->stSession), &(ptObject->stDefaultSession));
	pthread_mutex_unlock(&(ptObject->stDefaultLock));
	ptConnectObj->stSession.ptDaemonInfo = ptObject;

	ptObject->bServiceThreadRunning = CVI_TRUE;
	ptObject->u8ClientCount = 1;

	while (ptObject->bServiceThreadRunning) {
		cvi_uart_run(ptConnectObj);
		usleep(TIME_INTERVAL_CVI_UART_RUN * 1000);
	}

	ptObject->u8ClientCount = 0;
	isp_daemon2_set_uart_run_state(CVI_FALSE);
	ISP_DAEMON2_DEBUG(LOG_INFO, "exit from pqtool of uart.");
	CVI_ISPD2_ReleaseSession(&(ptConnectObj->stSession));
	SAFE_FREE(ptConnectObj->pszRecvBuffer);
	SAFE_FREE(ptConnectObj);
	pthread_exit(NULL);

	return 0;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_ES_RunService_Uart(TISPDaemon2Info *ptObject)
{
	if (ptObject->bServiceThreadRunning == CVI_TRUE) {
		return CVI_FAILURE;
	}

	if (CVI_ISPD2_ES_CreateThread(&(ptObject->thDaemonThreadId), ISPD2_READER_THREAD_STACK_SIZE,
			CVI_ISPD2_ES_ServiceThread_Uart, (void *)ptObject) != 0) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "Create uart service thread fail");
		return CVI_FAILURE;
	}

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_ES_DestoryService_Uart(TISPDaemon2Info *ptObject)
{
	if (ptObject->bServiceThreadRunning != CVI_TRUE) {
		return CVI_FAILURE;
	}
	ptObject->bServiceThreadRunning = CVI_FALSE;

	pthread_join(ptObject->thDaemonThreadId, NULL);
	ptObject->thDaemonThreadId = 0;

	// no dump stop here: the dump job lives on the daemon instance that
	// Dump_Init was called with (the TCP one), the uart instance never owns it

	return CVI_SUCCESS;
}
