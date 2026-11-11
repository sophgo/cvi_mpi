#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>
#include <sys/prctl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <linux/rpmsg.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <stdatomic.h>
#include <errno.h>
#include <poll.h>
#include <semaphore.h>
#include <inttypes.h>

#include "cvi_type.h"
#include "list.h"
#include "cvi_ipcmsg.h"


#define MSG_MAGIC 0x9472
#define SERVICE_NAME_MAX_LEN 32
#define MSG_MAX_LEN 4080

#define IPCMSG_EPT_NAME  "rpmsg-ipcmsg"

#ifndef RPMSG_ADDR_ANY
#define RPMSG_ADDR_ANY		0xFFFFFFFF
#endif
#define RPMSG_MAX_NUM		8

#if 1
#include "cvi_debug.h"
#else
#define CVI_TRACE_IPCMSG(level, fmt, ...)                         \
do {                                                              \
	printf("[%s-%d] " fmt, __func__, __LINE__,  ##__VA_ARGS__);   \
} while (0)
#endif

#define IPCMSG_CHECK_NULL_PTR(ptr)  \
	do {  \
		if (!(ptr)) {  \
			CVI_TRACE_IPCMSG(CVI_DBG_ERR, "NULL pointer.\n");  \
			return CVI_IPCMSG_ENULL_PTR;  \
		}  \
	} while (0)


struct ipcmsg_service {
	CVI_IPCMSG_CONNECT_S stConnect;
	CVI_CHAR aszServiceName[SERVICE_NAME_MAX_LEN];
	CVI_S32 s32ServiceId;
	CVI_BOOL isConnected;
	CVI_BOOL isRun;
	CVI_BOOL isLive;
	CVI_IPCMSG_HANDLE_FN_PTR pfnMessageHandle;
	sem_t cbMsgSem;
	pthread_mutex_t cbMsgLock;
	pthread_mutex_t req_lock;
	struct list_head cbMsgList;
	struct list_head reqList;
	struct list_head node;
};

struct msg_item {
	CVI_IPCMSG_MESSAGE_S *pstRespMsg;
	CVI_IPCMSG_RESPHANDLE_FN_PTR pfnRespHandle;
	pthread_cond_t cond;
	pthread_mutex_t lock;
	CVI_U64 u64Id;
	CVI_U64 u64PtsUs;
	CVI_U64 u64PtsTmp;
	CVI_BOOL isSync;
	struct list_head node;
};

struct msg_head {
	CVI_U16 u16Magic;
	CVI_U16 u16MsgLen;
	CVI_CHAR aszServiceName[SERVICE_NAME_MAX_LEN];
};

struct msg_queue_item {
	CVI_IPCMSG_MESSAGE_S *pstMsg;
	uint32_t remote_addr;    /* sender's rpmsg address, for sendto reply */
	struct list_head node;
};


static atomic_uint s_msg_id = ATOMIC_VAR_INIT(0);
static pthread_mutex_t s_Service_lock = PTHREAD_MUTEX_INITIALIZER;
static atomic_uint s_service_id = ATOMIC_VAR_INIT(0);
LIST_HEAD(s_ServiceList);

/* Shared rpmsg endpoint fd — all services multiplex over one device node.
 * Created once on the first AddService call; never closed. */
static CVI_S32 g_shared_fd = -1;
static CVI_S32 g_shared_fd_inited;

static CVI_S32 g_shared_thread_run;
static pthread_t g_shared_thread;
static CVI_CHAR g_recv_buf[MSG_MAX_LEN];


static struct ipcmsg_service *_find_service_by_id(CVI_S32 s32Id)
{
	struct ipcmsg_service *pstService = NULL;

	pthread_mutex_lock(&s_Service_lock);
	list_for_each_entry(pstService, &s_ServiceList, node) {
		if (s32Id == pstService->s32ServiceId) {
			pthread_mutex_unlock(&s_Service_lock);
			return pstService;
		}
	}
	pthread_mutex_unlock(&s_Service_lock);

	return NULL;
}

static struct ipcmsg_service *_find_service_by_name(const CVI_CHAR *name)
{
	struct ipcmsg_service *pstService = NULL;

	pthread_mutex_lock(&s_Service_lock);
	list_for_each_entry(pstService, &s_ServiceList, node) {
		if (!strcmp(name, pstService->aszServiceName)) {
			pthread_mutex_unlock(&s_Service_lock);
			return pstService;
		}
	}
	pthread_mutex_unlock(&s_Service_lock);

	return NULL;
}

CVI_U64 _GetCurUsPTS(CVI_VOID)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec*1000000 + ts.tv_nsec/1000;
}

static int _build_msg_head(struct msg_head *head, const CVI_CHAR *svc_name, CVI_U16 msgLen)
{
	memset(head, 0, sizeof(*head));
	head->u16Magic = MSG_MAGIC;
	head->u16MsgLen = msgLen;
	snprintf(head->aszServiceName, SERVICE_NAME_MAX_LEN, "%s", svc_name);
	return 0;
}

static CVI_S32 _send_msg(CVI_IPCMSG_MESSAGE_S *pstMsg, struct ipcmsg_service *pstService)
{
	struct msg_head stHead;
	CVI_VOID *p = NULL;
	CVI_U32 u32MsgLen = sizeof(*pstMsg) + pstMsg->u32BodyLen;
	CVI_U32 u32HeadLen = sizeof(stHead);
	CVI_U32 u32TotalLen = u32HeadLen + u32MsgLen;
	CVI_U32 u32SendLen;

	if (u32TotalLen > MSG_MAX_LEN) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "Message len(%d), exceeds the maximum value(%d)\n", u32TotalLen, MSG_MAX_LEN);
		return CVI_FAILURE;
	}

	CVI_TRACE_IPCMSG(CVI_DBG_DEBUG, "[send] resp(%d) ID(%lu) mod(%x) cmd(%d).\n",
		pstMsg->bIsResp, (unsigned long)pstMsg->u64Id, pstMsg->u32Module, pstMsg->u32CMD);

	_build_msg_head(&stHead, pstService->aszServiceName, u32MsgLen);

	/* Send message via shared endpoint device */
	p = malloc(u32TotalLen);
	if (!p) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "calloc failed, size(%d)\n", u32TotalLen);
		return CVI_FAILURE;
	}
	memcpy(p, &stHead, u32HeadLen);
	memcpy(p + u32HeadLen, pstMsg, u32MsgLen);
	u32SendLen = write(g_shared_fd, p, u32TotalLen);
	if (u32SendLen != u32TotalLen) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "write to rpmsg failed, len(%d) errno(%d)\n", u32TotalLen, errno);
		free(p);
		return CVI_FAILURE;
	}
	free(p);
	return CVI_SUCCESS;
}


static CVI_S32 _resp_proc(CVI_IPCMSG_MESSAGE_S *pstMsg, struct ipcmsg_service *pstService)
{
	struct msg_item *item, *tmp;

	pthread_mutex_lock(&pstService->req_lock);
	if (list_empty(&pstService->reqList)) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "reqList empty, msg id(%lu).\n", (unsigned long)pstMsg->u64Id);
		goto empty_err;
	}

	list_for_each_entry_safe(item, tmp, &pstService->reqList, node) {
		if (item->u64Id == pstMsg->u64Id) {
			pthread_mutex_unlock(&pstService->req_lock);

			if (item->isSync) {
				pthread_mutex_lock(&item->lock);
				item->pstRespMsg = pstMsg;
				item->u64PtsTmp = _GetCurUsPTS();
				pthread_cond_signal(&item->cond);
				pthread_mutex_unlock(&item->lock);
			} else {
				item->pfnRespHandle(pstMsg);
				pthread_mutex_lock(&pstService->req_lock);
				list_del(&item->node);
				pthread_mutex_unlock(&pstService->req_lock);
				free(item);
				CVI_IPCMSG_DestroyMessage(pstMsg);
			}
			return CVI_SUCCESS;
		}
	}

empty_err:
	pthread_mutex_unlock(&pstService->req_lock);
	CVI_IPCMSG_DestroyMessage(pstMsg);

	return CVI_FAILURE;
}

static void _rx_msg_handle(CVI_IPCMSG_MESSAGE_S *pstMsg, struct ipcmsg_service *pstService)
{
	if (pstMsg->bIsResp) {
		if ( _resp_proc(pstMsg, pstService)) {
			CVI_TRACE_IPCMSG(CVI_DBG_ERR, "No corresponding message sender was found.\n");
		}
	} else {
		pstService->pfnMessageHandle(pstService->s32ServiceId, pstMsg);
	}
}

/* Read and dispatch a single message from the shared fd.
 * Handles heartbeats (msgLen=0) and data messages.
 * Returns: 1 if a message was processed, 0 if nothing, -1 on error. */
static int _read_and_dispatch(void)
{
	CVI_VOID *p = g_recv_buf;
	struct msg_head *pstHead;
	CVI_IPCMSG_MESSAGE_S *pstMsg;
	struct ipcmsg_service *pstService;
	CVI_U32 u32HeadLen = sizeof(struct msg_head);
	CVI_U32 u32MsgLen;
	CVI_S32 u32RecvLen;
	CVI_U8 *buf;

	u32RecvLen = read(g_shared_fd, p, MSG_MAX_LEN);
	if (u32RecvLen < (CVI_S32)u32HeadLen) {
		if (u32RecvLen >= 0)
			CVI_TRACE_IPCMSG(CVI_DBG_ERR, "read msg too short, recv_len(%d)\n", u32RecvLen);
		return -1;
	}

	pstHead = (struct msg_head *)p;
	if (pstHead->u16Magic != MSG_MAGIC) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "magic error, magic(%d), recv magic(%d).\n",
			MSG_MAGIC, pstHead->u16Magic);
		return -1;
	}
	pstService = _find_service_by_name(pstHead->aszServiceName);
	if (!pstService) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "service name(%s) not registered, dropping.\n",
			pstHead->aszServiceName);
		return -1;
	}
	/* Ensure null-termination */
	pstHead->aszServiceName[SERVICE_NAME_MAX_LEN - 1] = '\0';

	/* Handle heartbeat */
	if (pstHead->u16MsgLen == 0) {
		CVI_TRACE_IPCMSG(CVI_DBG_DEBUG, "name(%s), heartbeat.\n", pstHead->aszServiceName);
		pstService->isLive = CVI_TRUE;
		/* Echo the heartbeat back */
		//write(g_shared_fd, p, u32RecvLen);
		return 0;
	}

	/* Validate data message */
	if (pstHead->u16MsgLen > (MSG_MAX_LEN - u32HeadLen)) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "len error, len(%d).\n", pstHead->u16MsgLen);
		return -1;
	}

	if (!pstService->isConnected || !pstService->pfnMessageHandle) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "service name(%s) not connected, dropping.\n",
			pstHead->aszServiceName);
		return -1;
	}

	u32MsgLen = pstHead->u16MsgLen;
	buf = calloc(u32MsgLen, 1);
	if (!buf) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "calloc failed, size(%d)\n", u32MsgLen);
		return -1;
	}
	memcpy(buf, p + u32HeadLen, u32MsgLen);
	pstMsg = (CVI_IPCMSG_MESSAGE_S *)buf;

	CVI_TRACE_IPCMSG(CVI_DBG_DEBUG, "[recv] resp(%d) ID(%lu) mod(%x) cmd(%d).\n",
		pstMsg->bIsResp, (unsigned long)pstMsg->u64Id, pstMsg->u32Module, pstMsg->u32CMD);

	if (pstMsg->u32BodyLen > u32MsgLen) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "u32BodyLen(%d) error.\n", pstMsg->u32BodyLen);
		free(buf);
		return -1;
	}
	pstMsg->pBody = buf + sizeof(CVI_IPCMSG_MESSAGE_S);

	if (pstService->isRun) {
		/* 将收到的消息放入服务消息队列，由用户RUN处理线程消费 */
		struct msg_queue_item *qitem = (struct msg_queue_item *)calloc(sizeof(*qitem), 1);
		if (!qitem) {
			CVI_TRACE_IPCMSG(CVI_DBG_ERR, "calloc msg_queue_item failed.\n");
			free(buf);
			return 0;
		}
		qitem->pstMsg = pstMsg;
		pthread_mutex_lock(&pstService->cbMsgLock);
		list_add_tail(&qitem->node, &pstService->cbMsgList);
		pthread_mutex_unlock(&pstService->cbMsgLock);
		sem_post(&pstService->cbMsgSem);
	} else {
		/*直接在回调中处理消息*/
		_rx_msg_handle(pstMsg, pstService);
	}

	return 0;
}

static CVI_S32 _check_heartbeat(struct ipcmsg_service *pstService, CVI_BOOL isBlock)
{
	struct msg_head stHead;
	CVI_U32 u32HeadLen = sizeof(stHead);
	CVI_U32 u32SendLen;

	pstService->isLive = CVI_FALSE;
	_build_msg_head(&stHead, pstService->aszServiceName, 0);

	u32SendLen = write(g_shared_fd, &stHead, u32HeadLen);
	if (u32SendLen != u32HeadLen) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "heartbeat write failed, len(%d)\n", u32HeadLen);
		return CVI_FAILURE;
	}

	if (isBlock) {
		while (!pstService->isLive) {
			usleep(1000);
		}
	} else {
		usleep(1000);
	}

	return pstService->isLive ? CVI_SUCCESS : CVI_FAILURE;
}


static void *_PubRecvMsg(void *data)
{
	CVI_S32 s32Ret;
	struct pollfd pfd;

	pfd.fd = g_shared_fd;
	pfd.events = POLLIN;
	(void)data;
	prctl(PR_SET_NAME, "PubRecvMsg", 0, 0, 0);

	while (g_shared_thread_run) {
		s32Ret = poll(&pfd, 1, 1000);
		if (s32Ret < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		if (s32Ret == 0)
			continue;

		_read_and_dispatch();
	}
	return NULL;
}

static int _run_shared_thread(void)
{
	CVI_S32 s32Ret;
	pthread_attr_t attr;
	struct sched_param tsk;

	if (g_shared_thread_run)
		return 0;

	g_shared_thread_run = 1;
	tsk.sched_priority = 80;
	pthread_attr_init(&attr);
	pthread_attr_setschedpolicy(&attr, SCHED_RR);
	pthread_attr_setschedparam(&attr, &tsk);
	pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
	s32Ret = pthread_create(&g_shared_thread, &attr, _PubRecvMsg, CVI_NULL);
	if (s32Ret != CVI_SUCCESS) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "pthread_create MediaMsgReceiveThread fail\n");
		g_shared_thread_run = 0;
		return -1;
	}
	pthread_attr_destroy(&attr);

	return 0;
}

static int _read_sysfs_attr(const char *path, char *buf, size_t buflen)
{
	int fd;
	ssize_t len;

	fd = open(path, O_RDONLY);
	if (fd < 0)
		return -1;

	len = read(fd, buf, buflen - 1);
	close(fd);

	if (len <= 0)
		return -1;

	buf[len] = '\0';
	if (len > 0 && buf[len - 1] == '\n')
		buf[len - 1] = '\0';

	return 0;
}

static int _read_sysfs_name(int rpmsg_idx, char *buf, size_t buflen)
{
	char path[64];

	snprintf(path, sizeof(path),
		 "/sys/class/rpmsg/rpmsg%d/name", rpmsg_idx);

	return _read_sysfs_attr(path, buf, buflen);
}

static int _find_rpmsg_ept_by_name(const char *target_name)
{
	char path[64];
	char sysfs_name[64];
	int fd;
	int i;

	for (i = 0; i < RPMSG_MAX_NUM; i++) {
		if (_read_sysfs_name(i, sysfs_name, sizeof(sysfs_name)) < 0)
			continue;

		if (strcmp(sysfs_name, target_name) != 0)
			continue;

		snprintf(path, sizeof(path), "/dev/rpmsg%d", i);
		fd = open(path, O_RDWR);
		if (fd >= 0)
			return fd;
	}

	return -1;
}

static int _find_rpmsg_ctrl_dev(const char *target_name)
{
	char path[96];
	char sysfs_name[64];
	int fd;
	int i;

	for (i = 0; i < RPMSG_MAX_NUM; i++) {
		snprintf(path, sizeof(path),
			 "/sys/class/rpmsg/rpmsg_ctrl%d/device/name", i);
		if (_read_sysfs_attr(path, sysfs_name, sizeof(sysfs_name)) < 0)
			continue;
		if (strcmp(sysfs_name, target_name) != 0)
			continue;

		snprintf(path, sizeof(path), "/dev/rpmsg_ctrl%d", i);
		fd = open(path, O_RDWR);
		if (fd >= 0) 
			return fd;
	}
	return -1;
}


static int _open_shared_rpmsg_ept(void)
{
	int ctrl_fd;
	int ret;
	struct rpmsg_endpoint_info ept_info;
	const char *ept_name = IPCMSG_EPT_NAME;

	if (g_shared_fd >= 0 && g_shared_fd_inited)
		return 0;

	ctrl_fd = _find_rpmsg_ctrl_dev(ept_name);
	if (ctrl_fd < 0) { 
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "open rpmsg control device(%s) fail, errno=%d.\n",
			ept_name, errno);
		return -1;
	}

	memset(&ept_info, 0, sizeof(ept_info));
	strncpy(ept_info.name, ept_name, sizeof(ept_info.name) - 1);
	ept_info.src = RPMSG_ADDR_ANY;
	ept_info.dst = RPMSG_ADDR_ANY;

	ret = ioctl(ctrl_fd, RPMSG_CREATE_EPT_IOCTL, &ept_info);
	if (ret < 0) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "RPMSG_CREATE_EPT_IOCTL(%s) failed: %s\n",
			ept_name, strerror(errno));
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "(AliOS may not have announced \"%s\")\n", ept_name);
		close(ctrl_fd);
		return -1;
	}
	close(ctrl_fd);

	g_shared_fd = _find_rpmsg_ept_by_name(ept_name);
	if (g_shared_fd < 0) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "find rpmsg ept device for %s failed.\n", ept_name);
		return -1;
	}

	g_shared_fd_inited = 1;
	CVI_TRACE_IPCMSG(CVI_DBG_INFO, "shared rpmsg fd=%d created, name=%s.\n", g_shared_fd, ept_name);
	return 0;
}

CVI_S32 CVI_IPCMSG_AddService(const CVI_CHAR *pszServiceName, const CVI_IPCMSG_CONNECT_S *pstConnectAttr)
{
	struct ipcmsg_service *pstService;

	IPCMSG_CHECK_NULL_PTR(pszServiceName);
	IPCMSG_CHECK_NULL_PTR(pstConnectAttr);

	pthread_mutex_lock(&s_Service_lock);
	list_for_each_entry(pstService, &s_ServiceList, node) {
		if (!strcmp(pstService->aszServiceName, pszServiceName)) {
			CVI_TRACE_IPCMSG(CVI_DBG_ERR, "The name is occupied, name(%s)\n", pszServiceName);
			pthread_mutex_unlock(&s_Service_lock);
			return CVI_IPCMSG_EINVAL;
		}
	}
	pthread_mutex_unlock(&s_Service_lock);

	pstService = (struct ipcmsg_service *)calloc(sizeof(*pstService), 1);
	if (!pstService) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "calloc failed, size(%zu)\n", sizeof(*pstService));
		return CVI_FAILURE;
	}

	pstService->s32ServiceId = atomic_fetch_add(&s_service_id, 1);
	pstService->stConnect = *pstConnectAttr;
	snprintf(pstService->aszServiceName, SERVICE_NAME_MAX_LEN, "%s", pszServiceName);
	INIT_LIST_HEAD(&pstService->reqList);
	pthread_mutex_init(&pstService->req_lock, NULL);
	sem_init(&pstService->cbMsgSem, 0, 0);
	pthread_mutex_init(&pstService->cbMsgLock, NULL);
	INIT_LIST_HEAD(&pstService->cbMsgList);

	/* Lazy-init the shared rpmsg endpoint on the first AddService */
	if (!g_shared_fd_inited) {
		if (_open_shared_rpmsg_ept() < 0) {
			CVI_TRACE_IPCMSG(CVI_DBG_ERR, "_open_shared_rpmsg_ept failed.\n");
			pthread_mutex_destroy(&pstService->req_lock);
			free(pstService);
			return CVI_FAILURE;
		}
	}
	if (!g_shared_thread_run) {
		if (_run_shared_thread() < 0) {
			CVI_TRACE_IPCMSG(CVI_DBG_ERR, "_run_shared_thread failed.\n");
			pthread_mutex_destroy(&pstService->req_lock);
			free(pstService);
			return CVI_FAILURE;
		}
	}

	pthread_mutex_lock(&s_Service_lock);
	list_add_tail(&pstService->node, &s_ServiceList);
	pthread_mutex_unlock(&s_Service_lock);
	CVI_TRACE_IPCMSG(CVI_DBG_DEBUG, "name(%s) service created, id=%d.\n", pszServiceName, pstService->s32ServiceId);

	return CVI_SUCCESS;
}

CVI_S32 CVI_IPCMSG_DelService(const CVI_CHAR *pszServiceName)
{
	struct ipcmsg_service *pstService, *tmp;

	IPCMSG_CHECK_NULL_PTR(pszServiceName);

	pthread_mutex_lock(&s_Service_lock);
	list_for_each_entry_safe(pstService, tmp, &s_ServiceList, node) {
		if (!strcmp(pszServiceName, pstService->aszServiceName)) {
			list_del(&pstService->node);
			/* Clean up remaining messages in cbMsgList */
			pthread_mutex_lock(&pstService->cbMsgLock);
			while (!list_empty(&pstService->cbMsgList)) {
				struct msg_queue_item *qitem = list_first_entry(&pstService->cbMsgList,
					struct msg_queue_item, node);
				list_del(&qitem->node);
				CVI_IPCMSG_DestroyMessage(qitem->pstMsg);
				free(qitem);
			}
			pthread_mutex_unlock(&pstService->cbMsgLock);
			pthread_mutex_destroy(&pstService->cbMsgLock);
			sem_destroy(&pstService->cbMsgSem);
			pthread_mutex_destroy(&pstService->req_lock);
			free(pstService);
			break;
		}
	}
	pthread_mutex_unlock(&s_Service_lock);
	CVI_TRACE_IPCMSG(CVI_DBG_DEBUG, "name(%s) service destroy.\n", pszServiceName);
	return CVI_SUCCESS;
}

CVI_S32 CVI_IPCMSG_TryConnect(CVI_S32 *ps32Id, const CVI_CHAR *pszServiceName,
		CVI_IPCMSG_HANDLE_FN_PTR pfnMessageHandle)
{
	CVI_S32 fd = -1;
	struct ipcmsg_service *pstService = NULL;

	IPCMSG_CHECK_NULL_PTR(ps32Id);
	IPCMSG_CHECK_NULL_PTR(pszServiceName);
	IPCMSG_CHECK_NULL_PTR(pfnMessageHandle);

	pthread_mutex_lock(&s_Service_lock);
	list_for_each_entry(pstService, &s_ServiceList, node) {
		if (!strcmp(pszServiceName, pstService->aszServiceName)) {
			fd = pstService->s32ServiceId;
			break;
		}
	}
	pthread_mutex_unlock(&s_Service_lock);

	if (fd < 0) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "%s, service not find.\n", pszServiceName);
		return CVI_IPCMSG_EINVAL;
	}

	//check heartbeat
	if (_check_heartbeat(pstService, CVI_FALSE))
		return CVI_IPCMSG_EINTER;

	pstService->pfnMessageHandle = pfnMessageHandle;
	pstService->isConnected = CVI_TRUE;
	*ps32Id = fd;
	CVI_TRACE_IPCMSG(CVI_DBG_DEBUG, "s32Id:%d, name(%s) connected.\n", fd, pszServiceName);

	return CVI_SUCCESS;
}

CVI_S32 CVI_IPCMSG_Connect(CVI_S32 *ps32Id, const CVI_CHAR *pszServiceName,
		CVI_IPCMSG_HANDLE_FN_PTR pfnMessageHandle)
{
	CVI_S32 fd = -1;
	struct ipcmsg_service *pstService = NULL;

	IPCMSG_CHECK_NULL_PTR(ps32Id);
	IPCMSG_CHECK_NULL_PTR(pszServiceName);
	IPCMSG_CHECK_NULL_PTR(pfnMessageHandle);

	pthread_mutex_lock(&s_Service_lock);
	list_for_each_entry(pstService, &s_ServiceList, node) {
		if (!strcmp(pszServiceName, pstService->aszServiceName)) {
			fd = pstService->s32ServiceId;
			break;
		}
	}
	pthread_mutex_unlock(&s_Service_lock);

	if (fd < 0) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "%s, service not find.\n", pszServiceName);
		return CVI_IPCMSG_EINVAL;
	}

	//check heartbeat
	if (_check_heartbeat(pstService, CVI_TRUE))
		return CVI_IPCMSG_EINTER;

	pstService->pfnMessageHandle = pfnMessageHandle;
	pstService->isConnected = CVI_TRUE;
	*ps32Id = fd;
	CVI_TRACE_IPCMSG(CVI_DBG_DEBUG, "s32Id:%d, name(%s) connected.\n", fd, pszServiceName);

	return CVI_SUCCESS;
}

CVI_S32 CVI_IPCMSG_Disconnect(CVI_S32 s32Id)
{
	struct ipcmsg_service *pstService = _find_service_by_id(s32Id);
	struct msg_item *item, *tmp;

	if (!pstService) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "service not find, ID(%d).\n", s32Id);
		return CVI_FAILURE;
	}

	pstService->isConnected = CVI_FALSE;
	pstService->pfnMessageHandle = NULL;
	sem_post(&pstService->cbMsgSem);

	while (pstService->isRun)
		usleep(2000);

	/* Clean up pending requests in reqList */
	pthread_mutex_lock(&pstService->req_lock);
	list_for_each_entry_safe(item, tmp, &pstService->reqList, node) {
		if (item->isSync) {
			pthread_mutex_lock(&item->lock);
			pthread_cond_signal(&item->cond);
			pthread_mutex_unlock(&item->lock);
			list_del(&item->node);
			INIT_LIST_HEAD(&item->node);
		} else {
			list_del(&item->node);
			free(item);
		}
	}
	pthread_mutex_unlock(&pstService->req_lock);
	CVI_TRACE_IPCMSG(CVI_DBG_DEBUG, "s32Id:%d, disconnected.\n", s32Id);

	return CVI_SUCCESS;
}

CVI_BOOL CVI_IPCMSG_IsConnected(CVI_S32 s32Id)
{
	struct ipcmsg_service *pstService = _find_service_by_id(s32Id);

	if (!pstService) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "service not find, ID(%d).\n", s32Id);
		return CVI_FALSE;
	}
	return pstService->isConnected;
}

CVI_IPCMSG_MESSAGE_S *CVI_IPCMSG_CreateMessage(CVI_U32 u32Module, CVI_U32 u32CMD,
		CVI_VOID *pBody, CVI_U32 u32BodyLen)
{
	CVI_IPCMSG_MESSAGE_S *pstMsg = NULL;
	CVI_U32 u32Len = u32BodyLen + sizeof(CVI_IPCMSG_MESSAGE_S);

	pstMsg = (CVI_IPCMSG_MESSAGE_S *)calloc(u32Len, 1);
	if (!pstMsg) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "calloc failed, size(%d)\n", u32Len);
		return NULL;
	}

	pstMsg->bIsResp = CVI_FALSE;
	pstMsg->u32Module = u32Module;
	pstMsg->u64Id = atomic_fetch_add(&s_msg_id, 1);
	pstMsg->u32CMD = u32CMD;
	pstMsg->s32RetVal = 0;
	pstMsg->u32BodyLen = u32BodyLen;
	if ((u32BodyLen > 0) && pBody) {
		pstMsg->pBody = (CVI_VOID *)pstMsg + sizeof(CVI_IPCMSG_MESSAGE_S);
		memcpy(pstMsg->pBody, pBody, u32BodyLen);
	}
	return pstMsg;
}

CVI_IPCMSG_MESSAGE_S *CVI_IPCMSG_CreateRespMessage(CVI_IPCMSG_MESSAGE_S *pstRequest,
		CVI_S32 s32RetVal, CVI_VOID *pBody, CVI_U32 u32BodyLen)
{
	CVI_IPCMSG_MESSAGE_S *pRespMsg = NULL;
	CVI_U32 u32Len = u32BodyLen + sizeof(CVI_IPCMSG_MESSAGE_S);

	if(!pstRequest) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "NULL pointer.\n");
		return NULL;
	}

	pRespMsg = (CVI_IPCMSG_MESSAGE_S *)calloc(u32Len, 1);
	if (!pRespMsg) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "calloc failed, size(%d)\n", u32Len);
		return NULL;
	}

	pRespMsg->bIsResp = CVI_TRUE;
	pRespMsg->u64Id = pstRequest->u64Id;
	pRespMsg->u32Module = pstRequest->u32Module;
	pRespMsg->u32CMD = pstRequest->u32CMD;
	pRespMsg->s32RetVal = s32RetVal;
	pRespMsg->u32BodyLen = u32BodyLen;
	if ((u32BodyLen > 0) && pBody) {
		pRespMsg->pBody = (CVI_VOID *)pRespMsg + sizeof(CVI_IPCMSG_MESSAGE_S);
		memcpy(pRespMsg->pBody, pBody, u32BodyLen);
	}
	return pRespMsg;
}

CVI_VOID CVI_IPCMSG_DestroyMessage(CVI_IPCMSG_MESSAGE_S *pstMsg)
{
	if (pstMsg)
		free(pstMsg);
}

CVI_S32 CVI_IPCMSG_SendOnly(CVI_S32 s32Id, CVI_IPCMSG_MESSAGE_S *pstRequest)
{
	struct ipcmsg_service *pstService = _find_service_by_id(s32Id);

	IPCMSG_CHECK_NULL_PTR(pstRequest);

	if (!pstService) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "Invalid s32Id(%d).\n", s32Id);
		return CVI_FAILURE;
	}

	if (!pstService->isConnected) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "Service not connected, s32Id(%d).\n", s32Id);
		return CVI_IPCMSG_ENOTCONN;
	}

	if (_send_msg(pstRequest, pstService)) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "_send_msg failed.");
		return CVI_FAILURE;
	}

	return CVI_SUCCESS;
}

CVI_S32 CVI_IPCMSG_SendAsync(CVI_S32 s32Id, CVI_IPCMSG_MESSAGE_S *pstMsg,
		CVI_IPCMSG_RESPHANDLE_FN_PTR pfnRespHandle)
{
	struct ipcmsg_service *pstService = _find_service_by_id(s32Id);
	struct msg_item *item = NULL;
	CVI_S32 s32Ret = CVI_FAILURE;

	IPCMSG_CHECK_NULL_PTR(pstMsg);

	if (!pstService) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "Invalid s32Id(%d).\n", s32Id);
		return CVI_FAILURE;
	}

	if (!pstService->isConnected) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "Service not connected, s32Id(%d).\n", s32Id);
		return CVI_IPCMSG_ENOTCONN;
	}

	if (pfnRespHandle) {
		item = (struct msg_item *)calloc(sizeof(*item), 1);
		if (!item) {
			CVI_TRACE_IPCMSG(CVI_DBG_ERR, "calloc failed, size(%zu)\n", sizeof(*item));
			return CVI_FAILURE;
		}

		item->u64Id = pstMsg->u64Id;
		item->isSync = CVI_FALSE;
		item->pfnRespHandle = pfnRespHandle;
		item->u64PtsUs = _GetCurUsPTS();

		pthread_mutex_lock(&pstService->req_lock);
		list_add_tail(&item->node, &pstService->reqList);
		pthread_mutex_unlock(&pstService->req_lock);
	}

	if (_send_msg(pstMsg, pstService)) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "_send_msg failed.");
		goto err;
	}

	return CVI_SUCCESS;
err:
	if (pfnRespHandle && item) {
		pthread_mutex_lock(&pstService->req_lock);
		list_del(&item->node);
		pthread_mutex_unlock(&pstService->req_lock);
		free(item);
	}
	return s32Ret;
}

CVI_S32 CVI_IPCMSG_SendSync(CVI_S32 s32Id, CVI_IPCMSG_MESSAGE_S *pstMsg,
		CVI_IPCMSG_MESSAGE_S **ppstMsg, CVI_S32 s32TimeoutMs)
{
	struct ipcmsg_service *pstService = _find_service_by_id(s32Id);
	struct msg_item *item;
	CVI_S32 s32Ret = CVI_FAILURE;
	CVI_U32 timeout_s = s32TimeoutMs / 1000;
	pthread_condattr_t condAttr;
	struct timespec abstime;

	IPCMSG_CHECK_NULL_PTR(pstMsg);
	IPCMSG_CHECK_NULL_PTR(ppstMsg);

	*ppstMsg = NULL;
	if (!pstService) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "Invalid s32Id(%d).\n", s32Id);
		return CVI_FAILURE;
	}

	if (!pstService->isConnected) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "Service not connected, s32Id(%d).\n", s32Id);
		return CVI_IPCMSG_ENOTCONN;
	}

	item = (struct msg_item *)calloc(sizeof(*item), 1);
	if (!item) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "calloc failed, size(%zu)\n", sizeof(*item));
		return CVI_FAILURE;
	}

	pthread_condattr_init(&condAttr);
	pthread_condattr_setclock(&condAttr, CLOCK_MONOTONIC);
	if (pthread_cond_init(&item->cond, &condAttr) != 0) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "cond init failed.");
		pthread_condattr_destroy(&condAttr);
		free(item);
		return CVI_FAILURE;
	}
	pthread_condattr_destroy(&condAttr);
	pthread_mutex_init(&item->lock, NULL);
	item->u64Id = pstMsg->u64Id;
	item->isSync = CVI_TRUE;
	item->u64PtsUs = _GetCurUsPTS();

	pthread_mutex_lock(&pstService->req_lock);
	list_add_tail(&item->node, &pstService->reqList);
	pthread_mutex_unlock(&pstService->req_lock);

	while (clock_gettime(CLOCK_MONOTONIC, &abstime) != 0)
		continue;

	pthread_mutex_lock(&item->lock);
	s32TimeoutMs %= 1000;
	abstime.tv_nsec += s32TimeoutMs * 1000000;
	abstime.tv_sec += (timeout_s + abstime.tv_nsec / 1000000000L);
	abstime.tv_nsec = abstime.tv_nsec % 1000000000L;

	if (_send_msg(pstMsg, pstService)) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "_send_msg failed.");
		pthread_mutex_unlock(&item->lock);
		goto err;
	}

	s32Ret = pthread_cond_timedwait(&item->cond, &item->lock, &abstime);
	pthread_mutex_unlock(&item->lock);

	if (s32Ret == 0)
		*ppstMsg = item->pstRespMsg;
	else
		s32Ret = CVI_FAILURE;

err:
	pthread_mutex_lock(&pstService->req_lock);
	list_del(&item->node);
	pthread_mutex_unlock(&pstService->req_lock);
	pthread_mutex_destroy(&item->lock);
	pthread_cond_destroy(&item->cond);
	free(item);
	return s32Ret;
}

CVI_VOID CVI_IPCMSG_Run(CVI_S32 s32Id)
{
	struct timespec abstime;
	CVI_S32 s32Timeout = 1; //1s
	struct ipcmsg_service *pstService = _find_service_by_id(s32Id);

	if (!pstService) {
		CVI_TRACE_IPCMSG(CVI_DBG_ERR, "Invalid s32Id(%d).\n", s32Id);
		return;
	}
	pstService->isRun = CVI_TRUE;

	while (pstService->isConnected) {
		clock_gettime(CLOCK_REALTIME, &abstime);
		abstime.tv_sec += s32Timeout;

		sem_timedwait(&pstService->cbMsgSem, &abstime);

		pthread_mutex_lock(&pstService->cbMsgLock);
		/* Drain all queued callback messages */
		while (!list_empty(&pstService->cbMsgList)) {
			struct msg_queue_item *qitem = list_first_entry(&pstService->cbMsgList,
				struct msg_queue_item, node);
			list_del(&qitem->node);
			pthread_mutex_unlock(&pstService->cbMsgLock);

			_rx_msg_handle(qitem->pstMsg, pstService);
			free(qitem);

			pthread_mutex_lock(&pstService->cbMsgLock);
		}
		pthread_mutex_unlock(&pstService->cbMsgLock);
	}

	pstService->isRun = CVI_FALSE;
}
