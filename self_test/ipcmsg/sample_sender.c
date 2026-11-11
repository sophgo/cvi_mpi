#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include "cvi_ipcmsg.h"
#include "cvi_sys.h"

static CVI_BOOL s_bStopSend = CVI_FALSE;
static CVI_U64 s_u64CurPTS1, s_u64CurPTS2;

void handle_message(CVI_S32 s32Id, CVI_IPCMSG_MESSAGE_S *msg)
{
	(void)s32Id;
	printf("receive msg: %s\n", (char *)msg->pBody);
}

void handle_resp(CVI_IPCMSG_MESSAGE_S *pResp)
{
	CVI_SYS_GetCurPTS(&s_u64CurPTS2);
	printf("async time:%lld\n", s_u64CurPTS2 - s_u64CurPTS1);

	printf("receive async resp: %s, return:%x\n\n", (char *)pResp->pBody, pResp->s32RetVal);
}

void *receive_thread(void *arg)
{
	CVI_S32 *pId = (CVI_S32 *)arg;

	printf("Run...\n");
	CVI_IPCMSG_Run(*pId);
	printf("after Run...\n");
	return NULL;
}



void *sendasync_thread(void *arg)
{
	CVI_S32 *ps32Id = (CVI_S32 *)arg;
	static CVI_U32 s_u32Index;
	char content[16];
	CVI_IPCMSG_MESSAGE_S *pReq;

	while (s_bStopSend == CVI_FALSE) {
		memset(content, 0, 16);
		snprintf(content, 16, "async %u", s_u32Index++);
		pReq = CVI_IPCMSG_CreateMessage(2, 5, content, 16);
		CVI_SYS_GetCurPTS(&s_u64CurPTS1);
		CVI_IPCMSG_SendAsync(*ps32Id, pReq, handle_resp);
		CVI_IPCMSG_DestroyMessage(pReq);

		sleep(1);
	}

	return NULL;
}

void *sendsync_thread(void *arg)
{
	CVI_S32 *ps32Id = (CVI_S32 *)arg;
	static CVI_U32 s_u32Index;
	char content[16];
	CVI_IPCMSG_MESSAGE_S *pReq = NULL;
	CVI_IPCMSG_MESSAGE_S *pResp = NULL;
	CVI_U64 u64CurPTS1, u64CurPTS2;
	CVI_S32 retVal;

	while (s_bStopSend == CVI_FALSE) {
		memset(content, 0, 16);
		snprintf(content, 16, "sync %u", s_u32Index++);
		pReq = CVI_IPCMSG_CreateMessage(1, 1, content, 16);
		if (pReq == NULL) {
			printf("CVI_IPCMSG_CreateMessage return null.\n");
			return NULL;
		}
		CVI_SYS_GetCurPTS(&u64CurPTS1);

		retVal = CVI_IPCMSG_SendSync(*ps32Id, pReq, &pResp, 2000);
		if (retVal == CVI_SUCCESS) {
			CVI_SYS_GetCurPTS(&u64CurPTS2);
			printf("sync time:%lld\n", u64CurPTS2 - u64CurPTS1);
			printf("receive sync resp: %s, return:%x\n\n", (char *)pResp->pBody, pResp->s32RetVal);
			CVI_IPCMSG_DestroyMessage(pResp);
		} else if (retVal == CVI_IPCMSG_ETIMEOUT) {
			printf("SendSync timeout\n");
		} else {
			printf("Send fail. Unknow Error\n");
		}

		CVI_IPCMSG_DestroyMessage(pReq);

		sleep(2);
	}

	return NULL;
}

int sample_send(int argc, char **argv)
{
	pthread_t receivePid;
	pthread_t sendPid0;
	pthread_t sendPid1;
	struct sched_param param;
	pthread_attr_t attr;
	CVI_S32 s32Id;

	(void)argc;
	(void)argv;

	if (CVI_IPCMSG_Connect(&s32Id, "Test", handle_message) != CVI_SUCCESS) {
		printf("Connect fail\n");
		return -1;
	}

	printf("-----Connect: %d\n", CVI_IPCMSG_IsConnected(s32Id));


	param.sched_priority = 85;

	pthread_attr_init(&attr);
	pthread_attr_setschedpolicy(&attr, SCHED_RR);
	pthread_attr_setschedparam(&attr, &param);
	pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);

	if (pthread_create(&receivePid, &attr, receive_thread, &s32Id) != 0) {
		printf("pthread_create receive_thread fail\n");
		return -1;
	}
	sleep(1);
	if (pthread_create(&sendPid0, &attr, sendsync_thread, &s32Id) != 0) {
		printf("pthread_create fun fail\n");
		return -1;
	}

	if (pthread_create(&sendPid1, &attr, sendasync_thread, &s32Id) != 0) {
		printf("pthread_create fun fail\n");
		return -1;
	}

	CVI_CHAR cmd[64];

	while (strncmp(fgets(cmd, 64, stdin), "q", 1) != 0) {
		printf("Enter q to exit\n");
	}

	s_bStopSend = CVI_TRUE;
	pthread_join(sendPid0, NULL);
	pthread_join(sendPid1, NULL);

	CVI_IPCMSG_Disconnect(s32Id);

	pthread_join(receivePid, NULL);

	printf("exit\n");

	return 0;
}


int main(int argc, char **argv)
{
	CVI_IPCMSG_CONNECT_S stConnectAttr;

	stConnectAttr.u32RemoteId = 1;
	stConnectAttr.u32Port = 201;
	stConnectAttr.u32Priority = 0;
	CVI_IPCMSG_AddService("Test", &stConnectAttr);

	sample_send(argc, argv);

	CVI_IPCMSG_DelService("Test");

	return 0;
}
