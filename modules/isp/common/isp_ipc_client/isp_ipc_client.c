
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <pthread.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <errno.h>

#define CLOG_OUTPUT_LVL CLOG_LVL_WARN
#define CLOG_TAG "ISP_IPC"
#include "clog.h"
#include "isp_mgr_buf.h"
#include "3A_internal.h"
#include "isp_ipc_common.h"
#include "isp_ipc_server_cmd.h"

#ifndef UNUSED
#define UNUSED(x) ((void)(x))
#endif

extern void isp_dbg_init(void);
extern void isp_dbg_deinit(void);

#if ENABLE_ISP_IPC
static int __write_data(int fd, const void *buf, int len)
{
	int written = 0;
	while (written < len) {
		int ret = write(fd, (const char *)buf + written, len - written);
		if (ret < 0) {
			if (errno == EINTR) {
				continue; // Interrupted by signal, retry
			}
			if (errno == EAGAIN || errno == EWOULDBLOCK) {
				continue; // Non-blocking mode, retry
			}
			return -1; // Write error
		}
		written += ret;
	}
	return written; // Success
}

static int __read_data(int fd, void *buf, int len)
{
	int read_bytes = 0;
	while (read_bytes < len) {
		int ret = read(fd, (char *)buf + read_bytes, len - read_bytes);
		if (ret < 0) {
			if (errno == EINTR) {
				continue; // Interrupted by signal, retry
			}
			if (errno == EAGAIN || errno == EWOULDBLOCK) {
				continue; // Non-blocking mode, retry
			}
			return -1; // Read error
		} else if (ret == 0) { // client disconnected
			return 0;
		}
		read_bytes += ret;
	}
	return read_bytes; // Success
}

CVI_S32 client_send_cmd_to_server(ISP_IPC_MSG_S *msg, CVI_U8 *arg, CVI_U8 *res)
{
	int ret;
	int sockfd;
	struct sockaddr_un addr;

	sockfd = socket(AF_UNIX, SOCK_STREAM, 0);
	if (sockfd < 0) {
		clog_e("socket error: %s\n", strerror(errno));
		return CVI_FAILURE;
	}
	memset(&addr, 0, sizeof(addr));
	addr.sun_family = AF_UNIX;
	strncpy(addr.sun_path, ISP_IPC_SOCKET_PATH, sizeof(addr.sun_path) - 1);
	ret = connect(sockfd, (struct sockaddr*)&addr, sizeof(addr));
	if (ret < 0) {
		clog_e("connect error: %s\n", strerror(errno));
		close(sockfd);
		return CVI_FAILURE;
	}
	msg->magic = ISP_IPC_MAGIC_NUMBER;
	clog_i("Sending command: %d, arg_len: %u, res_len: %u\n", msg->cmd, msg->arg_len, msg->res_len);
	ret = __write_data(sockfd, msg, sizeof(*msg));
	if (ret < 0) {
		clog_e("Failed to send message header: %s\n", strerror(errno));
		close(sockfd);
		return CVI_FAILURE;
	}
	if (arg && msg->arg_len > 0) {
		ret = __write_data(sockfd, arg, msg->arg_len);
		if (ret < 0) {
			clog_e("Failed to send argument data: %s\n", strerror(errno));
			close(sockfd);
			return CVI_FAILURE;
		}
	}
	if (res && msg->res_len > 0) {
		ret = __read_data(sockfd, res, msg->res_len);
		if (ret <= 0) {
			clog_e("Failed to read response data: %s\n", strerror(errno));
			close(sockfd);
			return CVI_FAILURE;
		}
	}
	close(sockfd);
	return CVI_SUCCESS;
}

static CVI_S32 __get_server_buf(VI_PIPE ViPipe, CVI_U64 *pu64PhyAddr)
{
	ISP_IPC_MSG_S msg;
	CVI_S32 ret = CVI_SUCCESS;
	CVI_U64 u64PhyAddr = 0x00;

	memset(&msg, 0, sizeof(ISP_IPC_MSG_S));

	msg.cmd = ISP_IPC_INIT;
	msg.arg_len = sizeof(VI_PIPE);
	msg.res_len = sizeof(CVI_U64);

	ret = client_send_cmd_to_server(&msg, (CVI_U8 *) &ViPipe, (CVI_U8 *) &u64PhyAddr);

	*pu64PhyAddr = u64PhyAddr;

	return ret;
}

CVI_S32 CVI_ISP_Client_Init(VI_PIPE ViPipe)
{
	CVI_U64 u64PhyAddr = 0x00;

	__get_server_buf(ViPipe, &u64PhyAddr);
	isp_mgr_buf_init(ViPipe, u64PhyAddr);
	isp_dbg_init();

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_Client_Exit(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;

	isp_dbg_deinit();
	ret = isp_mgr_buf_uninit(ViPipe);

	return ret;
}
#else
#include "cvi_sys.h"
#include "cvi_isp.h"
CVI_S32 CVI_ISP_Client_Init(VI_PIPE ViPipe)
{
	CVI_SYS_Init();
	CVI_ISP_MemInit(ViPipe);
	isp_dbg_init();
	return CVI_SUCCESS;
}

CVI_S32 CVI_ISP_Client_Exit(VI_PIPE ViPipe)
{
	UNUSED(ViPipe);
	isp_dbg_deinit();
	CVI_SYS_Exit();
	return CVI_SUCCESS;
}
#endif
