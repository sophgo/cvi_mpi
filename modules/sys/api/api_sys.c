#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <linux/genetlink.h>
#include <linux/socket.h>
#include <linux/thermal.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/types.h>

#include "cvi_debug.h"
#include "cvi_errno.h"
#include "cvi_sys.h"
#include "platform_sys.h"

CVI_S32 CVI_SYS_Init(CVI_VOID)
{
	return platform_sys_init();
}

CVI_S32 CVI_SYS_Exit(CVI_VOID)
{
	return platform_sys_exit();
}

CVI_S32 CVI_SYS_Bind(const MMF_CHN_S *pstSrcChn, const MMF_CHN_S *pstDestChn)
{
	return platform_sys_bind(pstSrcChn, pstDestChn);
}

CVI_S32 CVI_SYS_UnBind(const MMF_CHN_S *pstSrcChn, const MMF_CHN_S *pstDestChn)
{
	return platform_sys_unbind(pstSrcChn, pstDestChn);
}

CVI_S32 CVI_SYS_GetBindbyDest(const MMF_CHN_S *pstDestChn, MMF_CHN_S *pstSrcChn)
{
	return platform_sys_getbindbydest(pstDestChn, pstSrcChn);
}

CVI_S32 CVI_SYS_GetBindbySrc(const MMF_CHN_S *pstSrcChn, MMF_BIND_DEST_S *pstBindDest)
{
	return platform_sys_getbindbysrc(pstSrcChn, pstBindDest);
}

CVI_S32 CVI_SYS_GetVersion(MMF_VERSION_S *pstVersion)
{
	return platform_sys_getversion(pstVersion);
}

CVI_S32 CVI_SYS_GetChipId(CVI_U32 *pu32ChipId)
{
	return platform_sys_getchipid(pu32ChipId);
}

CVI_S32 CVI_SYS_GetPowerOnReason(CVI_U32 *pu32PowerOnReason)
{
	return platform_sys_getpoweronreason(pu32PowerOnReason);
}

CVI_S32 CVI_SYS_GetChipVersion(CVI_U32 *pu32ChipVersion)
{
	return platform_sys_getchipversion(pu32ChipVersion);
}

CVI_VOID *CVI_SYS_Mmap(CVI_U64 u64PhyAddr, CVI_U32 u32Size)
{
	return platform_sys_mmap(u64PhyAddr, u32Size);
}

CVI_VOID *CVI_SYS_MmapCache(CVI_U64 u64PhyAddr, CVI_U32 u32Size)
{
	return platform_sys_mmapcache(u64PhyAddr, u32Size);
}

CVI_S32 CVI_SYS_Munmap(void *pVirAddr, CVI_U32 u32Size)
{
	return platform_sys_munmap(pVirAddr, u32Size);
}

CVI_S32 CVI_SYS_IonAlloc(CVI_U64 *pu64PhyAddr, CVI_VOID **ppVirAddr, const CVI_CHAR *strName, CVI_U32 u32Len)
{
	return platform_sys_ionalloc(pu64PhyAddr, ppVirAddr, strName, u32Len);
}

CVI_S32 CVI_SYS_IonAlloc_Cached(CVI_U64 *pu64PhyAddr, CVI_VOID **ppVirAddr,
				 const CVI_CHAR *strName, CVI_U32 u32Len)
{
	return platform_sys_ionalloc_cached(pu64PhyAddr, ppVirAddr, strName, u32Len);
}

CVI_S32 CVI_SYS_IonFree(CVI_U64 u64PhyAddr, CVI_VOID *pVirAddr)
{
	return platform_sys_ionfree(u64PhyAddr, pVirAddr);
}

CVI_S32 CVI_SYS_IonFlushCache(CVI_U64 u64PhyAddr, CVI_VOID *pVirAddr, CVI_U32 u32Len)
{
	return platform_sys_ionflushcache(u64PhyAddr, pVirAddr, u32Len);
}

CVI_S32 CVI_SYS_IonInvalidateCache(CVI_U64 u64PhyAddr, CVI_VOID *pVirAddr, CVI_U32 u32Len)
{
	return platform_sys_ioninvalidatecache(u64PhyAddr, pVirAddr, u32Len);
}

CVI_S32 CVI_SYS_SetVIVPSSMode(const VI_VPSS_MODE_S *pstVIVPSSMode)
{
	return platform_sys_setvivpssmode(pstVIVPSSMode);
}

CVI_S32 CVI_SYS_GetVIVPSSMode(VI_VPSS_MODE_S *pstVIVPSSMode)
{
	return platform_sys_getvivpssmode(pstVIVPSSMode);
}

const CVI_CHAR *CVI_SYS_GetModName(MOD_ID_E id)
{
	return CVI_GET_MOD_NAME(id);
}

CVI_S32 CVI_SYS_SetAOVMode(CVI_BOOL bMode)
{
	return platform_sys_setaovmode(bMode);
}

CVI_BOOL CVI_SYS_GetAOVMode(CVI_VOID)
{
	return platform_sys_getaovmode();
}

CVI_S32 CVI_LOG_SetLevelConf(LOG_LEVEL_CONF_S *pstConf)
{
	return platform_sys_setlevelconf(pstConf);
}

CVI_S32 CVI_LOG_GetLevelConf(LOG_LEVEL_CONF_S *pstConf)
{
	return platform_sys_getlevelconf(pstConf);
}

CVI_S32 CVI_SYS_GetCurPTS(CVI_U64 *pu64CurPTS)
{
	if (!pu64CurPTS) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "NULL pointer\n");
		return CVI_ERR_SYS_NULL_PTR;
	}

	return platform_sys_gettimestamp(pu64CurPTS);
}

#define GENLMSG_DATA(glh) ((void *)(NLMSG_DATA(glh) + GENL_HDRLEN))
#define GENLMSG_PAYLOAD(glh) (NLMSG_PAYLOAD(glh, 0) - GENL_HDRLEN)
#define NLA_DATA(na) ((void *)((char *)(na) + NLA_HDRLEN))
#ifndef SOL_NETLINK
#define SOL_NETLINK 270
#endif

//Netlink request/response message layout (headers included)
struct nl_msg_buf {
	struct nlmsghdr n;
	struct genlmsghdr g;
	char buf[256];
};

struct thermal_event {
	int orig;
	unsigned short up_down;
	unsigned short trip_id;
};

typedef void (*event_cb_t)(int fps);

#define THERMAL_FPS_LEVEL_MAX 4

static pthread_mutex_t g_thermal_lock = PTHREAD_MUTEX_INITIALIZER;
//Separate lock for the FPS config so Stop() joining the worker cannot deadlock
//with a callback that calls CVI_SYS_SetThermalFpsCfg().
static pthread_mutex_t g_thermal_cfg_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_t thermal_thread;
static volatile CVI_BOOL g_is_thermal_running = CVI_FALSE;
static event_cb_t callbackFunc;
static int therm_sockets[2] = {-1, -1};
static int g_thermal_fps_cfg[THERMAL_FPS_LEVEL_MAX];
static int g_thermal_fps_cfg_num; //0 means not configured, fall back to default/env
static int g_thermal_fps_active[THERMAL_FPS_LEVEL_MAX];
static int g_thermal_fps_active_num;

static int _init_bind_genl_socket(void)
{
	struct sockaddr_nl nl_address;

	//Step 1: Open the socket. Note that protocol = NETLINK_GENERIC
	int nl_fd = socket(AF_NETLINK, SOCK_RAW, NETLINK_GENERIC);

	if (nl_fd < 0) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "socket() failed: %s\n", strerror(errno));
		return -1;
	}

	//Step 2: Bind the socket.
	memset(&nl_address, 0, sizeof(nl_address));
	nl_address.nl_family = AF_NETLINK;
	nl_address.nl_groups = 0;

	if (bind(nl_fd, (struct sockaddr *) &nl_address, sizeof(nl_address)) < 0) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "bind() failed: %s\n", strerror(errno));
		close(nl_fd);
		return -1;
	}
	return nl_fd;
}

//Validate that a netlink attribute header and its payload stay inside [na, end).
static int _nl_attr_ok(const struct nlattr *na, const char *end)
{
	const char *p = (const char *)na;

	if (p > end)
		return 0;
	if ((size_t)(end - p) < NLA_HDRLEN)
		return 0;
	if (na->nla_len < NLA_HDRLEN)
		return 0;
	if ((size_t)(end - p) < (size_t)NLA_ALIGN(na->nla_len))
		return 0;
	return 1;
}

static int _get_mcast_grpid_genl_socket(int nl_fd, const char *family_name)
{
	struct sockaddr_nl nl_address;
	struct nl_msg_buf nl_request_msg, nl_response_msg;
	struct nlattr *nl_na;
	int nl_group_id = 0;
	int nl_rxtx_length;

	memset(&nl_request_msg, 0, sizeof(nl_request_msg));
	memset(&nl_response_msg, 0, sizeof(nl_response_msg));

	//Step 3. Resolve the family ID corresponding to the string "thermal_event"
	//Populate the netlink header
	nl_request_msg.n.nlmsg_type = GENL_ID_CTRL;
	nl_request_msg.n.nlmsg_flags = NLM_F_REQUEST;
	nl_request_msg.n.nlmsg_seq = 0;
	nl_request_msg.n.nlmsg_pid = getpid();
	nl_request_msg.n.nlmsg_len = NLMSG_LENGTH(GENL_HDRLEN);
	//Populate the payload's "family header" : which in our case is genlmsghdr
	nl_request_msg.g.cmd = CTRL_CMD_GETFAMILY;
	nl_request_msg.g.version = 0x1;
	//Populate the payload's "netlink attributes"
	nl_na = (struct nlattr *) GENLMSG_DATA(&nl_request_msg);
	nl_na->nla_type = CTRL_ATTR_FAMILY_NAME;
	nl_na->nla_len = strlen(family_name) + 1 + NLA_HDRLEN;
	strcpy(NLA_DATA(nl_na), family_name); //Family name length can be upto 16 chars including \0

	nl_request_msg.n.nlmsg_len += NLMSG_ALIGN(nl_na->nla_len);

	memset(&nl_address, 0, sizeof(nl_address));
	nl_address.nl_family = AF_NETLINK;

	//Send the family ID request message to the netlink controller
	nl_rxtx_length = sendto(nl_fd, (char *) &nl_request_msg, nl_request_msg.n.nlmsg_len,
	0, (struct sockaddr *) &nl_address, sizeof(nl_address));
	if (nl_rxtx_length != (int) nl_request_msg.n.nlmsg_len) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "sendto() failed: %s\n", strerror(errno));
		return -1;
	}
	//Wait for the response message
	nl_rxtx_length = recv(nl_fd, &nl_response_msg, sizeof(nl_response_msg), 0);
	if (nl_rxtx_length < 0) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "recv() failed: %s\n", strerror(errno));
		return -1;
	}

	//Validate response message
	if (!NLMSG_OK((&nl_response_msg.n), (unsigned int) nl_rxtx_length)) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "family ID request : invalid message\n");
		return -1;
	}
	if (nl_response_msg.n.nlmsg_type == NLMSG_ERROR) { //error
		CVI_TRACE_SYS(CVI_DBG_ERR, "family ID request : receive error\n");
		return -1;
	}

	//Extract family ID
	char *nl_end = (char *) &nl_response_msg + nl_rxtx_length;

	nl_na = (struct nlattr *) GENLMSG_DATA(&nl_response_msg);
	if (!_nl_attr_ok(nl_na, nl_end))
		return -1;
	nl_na = (struct nlattr *) ((char *) nl_na + NLA_ALIGN(nl_na->nla_len));

	do {
	//CTRL_ATTR_VERSION
	//CTRL_ATTR_HDRSIZE
	//CTRL_ATTR_MAXATTR
	//CTRL_ATTR_MCAST_GROUPS
		if (!_nl_attr_ok(nl_na, nl_end))
			return -1;
		nl_na = (struct nlattr *) ((char *) nl_na + NLA_ALIGN(nl_na->nla_len));
	} while ((char *) nl_na + NLA_HDRLEN <= nl_end && *((char *) nl_na) != 0
		&& nl_na->nla_type != CTRL_ATTR_MCAST_GROUPS);

	if ((char *) nl_na + NLA_HDRLEN > nl_end) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "mcast group attr not found in response\n");
		return 0;
	}
	if (!_nl_attr_ok(nl_na, nl_end))
		return -1;

	if (nl_na->nla_type == CTRL_ATTR_MCAST_GROUPS) {
		const char *groups_end = (const char *) nl_na + NLA_ALIGN(nl_na->nla_len);
		const char *grp_end;

		//First multicast group (sampling on old kernels).
		nl_na = (struct nlattr *) NLA_DATA(nl_na);
		if (!_nl_attr_ok(nl_na, groups_end))
			return -1;
		grp_end = (const char *) nl_na + NLA_ALIGN(nl_na->nla_len);

		nl_na = (struct nlattr *) NLA_DATA(nl_na);
		if (!_nl_attr_ok(nl_na, grp_end))
			return -1;
		if (nl_na->nla_type == CTRL_ATTR_MCAST_GRP_ID) {
			if (nl_na->nla_len < NLA_HDRLEN + sizeof(__u32))
				return -1;
			nl_group_id = *(__u32 *) NLA_DATA(nl_na);
			nl_na = (struct nlattr *) ((char *) nl_na + NLA_ALIGN(nl_na->nla_len));
			if (!_nl_attr_ok(nl_na, grp_end))
				return -1;
		}
		if (nl_na->nla_type == CTRL_ATTR_MCAST_GRP_NAME) {
			nl_na = (struct nlattr *) ((char *) nl_na + NLA_ALIGN(nl_na->nla_len));
		}
#ifdef THERMAL_GENL_EVENT_GROUP_NAME
		//Second multicast group (event) carries the trip notifications.
		if (_nl_attr_ok(nl_na, groups_end)) {
			grp_end = (const char *) nl_na + NLA_ALIGN(nl_na->nla_len);
			nl_na = (struct nlattr *) NLA_DATA(nl_na);
			if (_nl_attr_ok(nl_na, grp_end) &&
			    nl_na->nla_type == CTRL_ATTR_MCAST_GRP_ID &&
			    nl_na->nla_len >= NLA_HDRLEN + sizeof(__u32))
				nl_group_id = *(__u32 *) NLA_DATA(nl_na);
		}
#endif
	}
	return nl_group_id;
}

static int _get_notify_genl_socket(int nl_fd, int *trip_id, int *up_down)
{
	struct nl_msg_buf nl_response_msg;
	struct nlattr *nl_na;
	int nl_rxtx_length; //Number of bytes sent or received via send() or recv()

	memset(&nl_response_msg, 0, sizeof(nl_response_msg));

	//Receive reply from kernel
	nl_rxtx_length = recv(nl_fd, &nl_response_msg, sizeof(nl_response_msg), 0);
	if (nl_rxtx_length < 0) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "recv() failed: %s\n", strerror(errno));
		return -1;
	}

	//Validate response message
	if (nl_response_msg.n.nlmsg_type == NLMSG_ERROR) { //Error
		CVI_TRACE_SYS(CVI_DBG_ERR, "Error while receiving reply from kernel: NACK Received\n");
		return -1;
	}
	if (!NLMSG_OK((&nl_response_msg.n), (unsigned int) nl_rxtx_length)) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "Error while receiving reply from kernel: Invalid Message\n");
		return -1;
	}

	//Parse the reply message
	const char *nl_end = (const char *) &nl_response_msg + nl_rxtx_length;

	if (nl_rxtx_length < (int)(NLMSG_HDRLEN + GENL_HDRLEN + NLA_HDRLEN))
		return -1;
	nl_na = (struct nlattr *) GENLMSG_DATA(&nl_response_msg);
	if (!_nl_attr_ok(nl_na, nl_end))
		return -1;

#ifdef THERMAL_GENL_EVENT_GROUP_NAME
	int have_trip_id = 0;

	if ((nl_response_msg.g.cmd != THERMAL_GENL_EVENT_TZ_TRIP_UP) &&
		(nl_response_msg.g.cmd != THERMAL_GENL_EVENT_TZ_TRIP_DOWN))
		return -1;

	//Walk the attributes by type instead of assuming their position.
	while ((const char *) nl_na + NLA_HDRLEN <= nl_end) {
		if (!_nl_attr_ok(nl_na, nl_end))
			return -1;
		if (nl_na->nla_type == THERMAL_GENL_ATTR_TZ_TRIP_ID &&
		    nl_na->nla_len >= NLA_HDRLEN + sizeof(__u32)) {
			*trip_id = *(__u32 *) NLA_DATA(nl_na);
			have_trip_id = 1;
		}
		nl_na = (struct nlattr *) ((char *) nl_na + NLA_ALIGN(nl_na->nla_len));
	}
	if (!have_trip_id)
		return -1;

	*up_down = (nl_response_msg.g.cmd == THERMAL_GENL_EVENT_TZ_TRIP_UP) ? 0 : 1;
#else
	struct thermal_event *tz_evt;

	if (nl_na->nla_len < NLA_HDRLEN + sizeof(struct thermal_event))
		return -1;

	tz_evt = (struct thermal_event *) NLA_DATA(nl_na);
	*trip_id = tz_evt->trip_id;
	*up_down = tz_evt->up_down;
#endif
	return 0;
}

//Read a sysfs attribute into buf as a NUL-terminated string. Returns 0 on success.
static int _read_sysfs(const char *path, char *buf, size_t buf_size)
{
	int fd = open(path, O_RDONLY);
	ssize_t n;

	if (fd < 0) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "open %s failed: %s\n", path, strerror(errno));
		return -1;
	}

	n = read(fd, buf, buf_size - 1);
	close(fd);
	if (n < 0) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "read %s failed: %s\n", path, strerror(errno));
		return -1;
	}
	buf[n] = '\0';
	return 0;
}

//Write a NUL-terminated string to a sysfs attribute. Returns 0 on success.
static int _write_sysfs(const char *path, const char *buf)
{
	int fd = open(path, O_WRONLY);
	ssize_t n;

	if (fd < 0) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "open %s failed: %s\n", path, strerror(errno));
		return -1;
	}

	n = write(fd, buf, strlen(buf));
	close(fd);
	if (n < 0) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "write %s failed: %s\n", path, strerror(errno));
		return -1;
	}
	return 0;
}

static int _read_cooling_maxstate(void)
{
	CVI_CHAR buf[32];

	if (_read_sysfs("/sys/class/thermal/cooling_device0/max_state", buf, sizeof(buf)) < 0)
		return -1;
	return atoi(buf);
}

static int _write_cooling_curstate(int cur_state)
{
	CVI_CHAR buf[32];

	snprintf(buf, sizeof(buf), "%d", cur_state);
	return _write_sysfs("/sys/class/thermal/cooling_device0/cur_state", buf);
}

static int _write_trip_pointers(int trip_id, int trip_temps, const char *target)
{
	CVI_CHAR buf[32];
	char temp_path[128];

	snprintf(temp_path, sizeof(temp_path),
		"/sys/class/thermal/thermal_zone0/trip_point_%d_%s", trip_id, target);
	snprintf(buf, sizeof(buf), "%d", trip_temps);
	return _write_sysfs(temp_path, buf);
}

static unsigned int _read_trip_pointers(int trip_temps[], unsigned int uplimit)
{
	CVI_CHAR buf[32];
	char temp_path[128];
	char type_path[128];
	unsigned int trip_id;

	for (trip_id = 0; trip_id < uplimit; trip_id++) {
		snprintf(temp_path, sizeof(temp_path),
			"/sys/class/thermal/thermal_zone0/trip_point_%u_temp", trip_id);
		snprintf(type_path, sizeof(type_path),
			"/sys/class/thermal/thermal_zone0/trip_point_%u_type", trip_id);

		if (_read_sysfs(temp_path, buf, sizeof(buf)) < 0)
			break;
		trip_temps[trip_id] = strtol(buf, NULL, 10);

		if (_read_sysfs(type_path, buf, sizeof(buf)) < 0)
			break;
		if (strncmp(buf, "critical", 8) == 0) {
			trip_temps[trip_id] = 0;
			break;
		}
	}

	return trip_id;
}

static int _read_chip_temp(CVI_S32 *temp)
{
	CVI_CHAR buf[32];

	if (_read_sysfs("/sys/class/thermal/thermal_zone0/temp", buf, sizeof(buf)) < 0)
		return -1;

	*temp = strtol(buf, NULL, 10);
	return 0;
}

static void _log_event(FILE *fpEvtlog, int trip_id, int up_down, int fps, int state)
{
	time_t rawtime;
	struct tm *info;
	char buffer[80];
	char str_buffer[128];
	int ret;
	CVI_S32 temp = 0;

	if (!fpEvtlog)
		return;

	_read_chip_temp(&temp);
	time(&rawtime);
	info = localtime(&rawtime);
	strftime(buffer, 80, "%y/%m/%d %X", info);
	if (trip_id < 0) {
		ret = snprintf(str_buffer, sizeof(str_buffer), "[%s] temp %d\n", buffer, temp);
	} else if (fps <= 0) {
		ret = snprintf(str_buffer, sizeof(str_buffer),
				"[%s] temp %d trip_id %d %s. %sCoolingState %d\n"
				, buffer, temp, trip_id, (up_down) ? "down" : "up"
				, (fps == 0) ? "Restore FPS, " : "", state);
	} else {
		ret = snprintf(str_buffer, sizeof(str_buffer),
				"[%s] temp %d trip_id %d %s. Set FPS:%d CoolingState %d\n"
				, buffer, temp, trip_id, (up_down) ? "down" : "up"
				, fps, state);
	}
	if (ret < 0)
		return;
	if (ret >= (int)sizeof(str_buffer))
		ret = sizeof(str_buffer) - 1;
	fwrite(str_buffer, ret, 1, fpEvtlog);
	fflush(fpEvtlog);
}

static void _dump_register(FILE *fpEvtlog)
{
	FILE *fpReadReg = NULL;

	if (!fpEvtlog)
		return;

	fpReadReg = fopen("/sys/class/cvi-base/base_efuse_shadow", "r");
	if (fpReadReg) {
		char str_buffer[128] = "dump register:\n";
		int ahead = 0, read;

		fwrite(str_buffer, strlen(str_buffer), 1, fpEvtlog);
		do {
			char out_buffer[128];
			int out = 0;

			read = fread(str_buffer, 1, sizeof(str_buffer), fpReadReg);
			for (int j = 0; j < read; j++) {
				int n;

				if ((j % 16) == 0) {
					n = snprintf(out_buffer + out, sizeof(out_buffer) - out,
						"%04X  ", j + ahead);
					if (n < 0 || n >= (int) sizeof(out_buffer) - out)
						break;
					out += n;
				}
				n = snprintf(out_buffer + out, sizeof(out_buffer) - out,
					"%02X ", (unsigned char) str_buffer[j]);
				if (n < 0 || n >= (int) sizeof(out_buffer) - out)
					break;
				out += n;
				//Flush on a full line, or on the last byte of a partial chunk.
				if ((j % 16) == 15 || j == read - 1) {
					n = snprintf(out_buffer + out, sizeof(out_buffer) - out, "\n");
					if (n < 0 || n >= (int) sizeof(out_buffer) - out)
						break;
					out += n;
					fwrite(out_buffer, out, 1, fpEvtlog);
					out = 0;
				}
			}
			ahead += read;
		} while (read == sizeof(str_buffer));
		fclose(fpReadReg);
		fflush(fpEvtlog);
	}
}

void CVI_SYS_RegisterThermalCallback(void (*setFPS)(int))
{
	callbackFunc = setFPS;
}

//Set per-zone target FPS levels. Call before CVI_SYS_StartThermalThread.
//count <= 0 clears the config and falls back to the built-in default.
CVI_S32 CVI_SYS_SetThermalFpsCfg(const int *fps, int count)
{
	int i;

	pthread_mutex_lock(&g_thermal_cfg_lock);

	if (count > THERMAL_FPS_LEVEL_MAX)
		count = THERMAL_FPS_LEVEL_MAX;
	if (!fps || count <= 0) {
		g_thermal_fps_cfg_num = 0;
		pthread_mutex_unlock(&g_thermal_cfg_lock);
		return CVI_SUCCESS;
	}
	for (i = 0; i < count; i++)
		g_thermal_fps_cfg[i] = fps[i];
	g_thermal_fps_cfg_num = count;

	pthread_mutex_unlock(&g_thermal_cfg_lock);
	return CVI_SUCCESS;
}

static CVI_VOID *tz_event_handler(CVI_VOID *data)
{
	int nl_fd;  //netlink socket's file descriptor
	int nl_group_id;
	int err;
	int trip_temps[10];
	CVI_U32 trip_num;
	CVI_S32 init_temp = 0;
	int FPS_ARRAY[4] = {0, 15, 5, 1};
	int COOLING_ARRAY[4] = {0, 1, 2, 3};
	int FPS;
	CVI_U32 zone;
	CVI_U32 i;
	int max_state;
	char *CtrlEnv = getenv("cvitherm_ctl");
	char *EvtlogEnv = getenv("cvitherm_log");
	char *EvtlogInterval = getenv("cvitherm_interval");
	FILE *fpEvtlog = NULL;
	int iEvtlogInterval = (EvtlogInterval) ? atoi(EvtlogInterval) : 10;

	if (iEvtlogInterval < 1 || iEvtlogInterval > 3600)
		iEvtlogInterval = 10;

	prctl(PR_SET_NAME, "tz_event_handler");
	(void)(data);

	nl_fd = _init_bind_genl_socket();
	if (nl_fd < 0) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "init netlink socket fail\n");
		goto exit_loop;
	}

	nl_group_id = _get_mcast_grpid_genl_socket(nl_fd, THERMAL_GENL_FAMILY_NAME);
	if (nl_group_id <= 0) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "get mcast grp id fail\n");
		close(nl_fd);
		goto exit_loop;
	}

	err = setsockopt(nl_fd, SOL_NETLINK, NETLINK_ADD_MEMBERSHIP, &nl_group_id, sizeof(nl_group_id));
	if (err < 0) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "NETLINK_ADD_MEMBERSHIP fail\n");
		close(nl_fd);
		goto exit_loop;
	}

	if (_read_chip_temp(&init_temp) < 0) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "Read init temp fail\n");
		close(nl_fd);
		goto exit_loop;
	}

	max_state = _read_cooling_maxstate();
	trip_num = _read_trip_pointers(trip_temps, sizeof(trip_temps)/sizeof(int));

	if (EvtlogEnv) {
		fpEvtlog = fopen(EvtlogEnv, "a");
		_dump_register(fpEvtlog);
	}
	if (CtrlEnv) {
		char *colon = strchr(CtrlEnv, ':');
		char *newString = NULL, *newString2 = NULL;
		char *comma = CtrlEnv;

		if (colon) {
			newString = strndup(CtrlEnv, colon - CtrlEnv);
			comma = colon;
			colon = strchr(colon+1, ':');
			if (colon) {
				newString2 = strndup(comma, colon - comma);
				comma = colon+1;
				for (i = 1; comma && (*comma) && i < sizeof(COOLING_ARRAY)/sizeof(int); i++) {
					COOLING_ARRAY[i] = atoi(comma);
					comma = strchr(comma, ',');
					if (comma)
						comma++;
				}
				comma = newString2;
			}
			comma++;
			for (i = 1; comma && (*comma) && i < sizeof(FPS_ARRAY)/sizeof(int); i++) {
				FPS_ARRAY[i] = atoi(comma);
				comma = strchr(comma, ',');
				if (comma)
					comma++;
			}
			comma = newString;
		}
		for (i = 0; comma && (*comma) && i < trip_num; i++) {
			int hyst;

			trip_temps[i] = atoi(comma)*1000;
			_write_trip_pointers(i, trip_temps[i], "temp");
			comma = strchr(comma, ',');
			if (!comma)
				break;
			comma++;
			if (!(*comma))
				break;
			hyst = atoi(comma)*1000;
			_write_trip_pointers(i, hyst, "hyst");
			comma = strchr(comma, ',');
			if (!comma)
				break;
			comma++;
		}
		if (newString)
			free(newString);
		if (newString2)
			free(newString2);
	}
	//Program-supplied FPS config (via CVI_SYS_SetThermalFpsCfg) takes priority over the default.
	for (i = 0; i < (CVI_U32)g_thermal_fps_active_num && i < sizeof(FPS_ARRAY)/sizeof(int); i++)
		FPS_ARRAY[i] = g_thermal_fps_active[i];
	for (zone = 0; zone < trip_num; zone++) {
		if (init_temp < trip_temps[zone]) {
			break;
		}
	}
	if (zone >= sizeof(FPS_ARRAY)/sizeof(int))
		zone = sizeof(FPS_ARRAY)/sizeof(int) - 1;
	//Zone 0 means no frame drop; any active zone must drive both cooling and FPS.
	if (zone > 0) {
		FPS = FPS_ARRAY[zone];
		if (callbackFunc)
			callbackFunc(FPS);
	}
	if (max_state < 0) {
		//Without a cooling device only the FPS callback can still protect the chip.
		CVI_TRACE_SYS(CVI_DBG_WARN, "cooling_device0 max_state unavailable, cooling disabled\n");
	} else {
		_write_cooling_curstate((COOLING_ARRAY[zone] > max_state) ? max_state : COOLING_ARRAY[zone]);
	}
	CVI_TRACE_SYS(CVI_DBG_INFO, "Read init_temp %d max_state %d trip_point_num %d zone %d\n"
		, init_temp, max_state, trip_num, zone);

	while (g_is_thermal_running) {
		int trip_id, up_down;
		int up_check, down_check;
		CVI_U32 next_zone = zone;
		int r;
		int max_fd = nl_fd;
		fd_set readfds;
		struct timeval tv;

		FD_ZERO(&readfds);
		FD_SET(nl_fd, &readfds);
		FD_SET(therm_sockets[1], &readfds);
		tv.tv_sec = iEvtlogInterval;
		tv.tv_usec = 0;
		if (therm_sockets[1] > max_fd)
			max_fd = therm_sockets[1];
		r = select(max_fd + 1, &readfds, NULL, NULL, &tv);

		if (r == -1) {
			if (errno != EINTR) {
				CVI_TRACE_SYS(CVI_DBG_ERR, "select failed: %s\n", strerror(errno));
				usleep(100 * 1000);
			}
			continue;
		} else if (r == 0) {
			_log_event(fpEvtlog, -1, -1, -1, -1);
			continue;
		} else if (FD_ISSET(therm_sockets[1], &readfds)) {
			break;
		}

		if (_get_notify_genl_socket(nl_fd, &trip_id, &up_down) < 0) {
			CVI_TRACE_SYS(CVI_DBG_ERR, "_get_notify_genl_socket fail\n");
			continue;
		}
		CVI_TRACE_SYS(CVI_DBG_INFO, "Got trip %d %s\n", trip_id, (up_down) ? "down" : "up");
		down_check = zone - 1;
		up_check = zone;
		if (down_check == trip_id && up_down == 1) {
			next_zone = zone - 1;
		} else if (trip_id < down_check && up_down == 1) {
			next_zone = trip_id;
		} else if (up_check == trip_id && up_down == 0) {
			next_zone = zone + 1;
		} else if (trip_id > up_check && up_down == 0) {
			next_zone = trip_id + 1;
		}
		if (next_zone != zone && next_zone < sizeof(COOLING_ARRAY)/sizeof(int)) {
			int next_state = COOLING_ARRAY[next_zone];

			if (max_state < 0) {
				//Cooling device unavailable; keep FPS handling only.
				next_state = -1;
			} else {
				if (next_state > max_state)
					next_state = max_state;
				_write_cooling_curstate(next_state);
			}
			FPS = FPS_ARRAY[next_zone];
			if (callbackFunc) {
				callbackFunc(FPS);
				_log_event(fpEvtlog, trip_id, up_down, FPS, next_state);
			} else {
				_log_event(fpEvtlog, trip_id, up_down, -1, next_state);
			}
			zone = next_zone;
		}
	}
	if (fpEvtlog) {
		fclose(fpEvtlog);
		fpEvtlog = NULL;
	}
	close(nl_fd);

exit_loop:
	g_is_thermal_running = CVI_FALSE;
	pthread_exit(NULL);
}

CVI_S32 CVI_SYS_StartThermalThread(void)
{
	struct sched_param param;
	pthread_attr_t attr;
	int ret;
	int i;

	pthread_mutex_lock(&g_thermal_lock);

	if (g_is_thermal_running == CVI_TRUE) {
		CVI_TRACE_SYS(CVI_DBG_WARN, "already started\n");
		pthread_mutex_unlock(&g_thermal_lock);
		return CVI_FAILURE;
	}

	//Reap a thread that self-exited on an init error; it cleared
	//g_is_thermal_running but could not reset thermal_thread/fds.
	if (thermal_thread != 0) {
		pthread_join(thermal_thread, NULL);
		thermal_thread = 0;
		if (therm_sockets[0] >= 0) {
			close(therm_sockets[0]);
			therm_sockets[0] = -1;
		}
		if (therm_sockets[1] >= 0) {
			close(therm_sockets[1]);
			therm_sockets[1] = -1;
		}
	}

	if (socketpair(AF_UNIX, SOCK_SEQPACKET, 0, therm_sockets) < 0) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "socketpair failed: %s\n", strerror(errno));
		pthread_mutex_unlock(&g_thermal_lock);
		return CVI_FAILURE;
	}

	//Snapshot the FPS config so the worker never races with SetThermalFpsCfg.
	pthread_mutex_lock(&g_thermal_cfg_lock);
	for (i = 0; i < THERMAL_FPS_LEVEL_MAX; i++)
		g_thermal_fps_active[i] = g_thermal_fps_cfg[i];
	g_thermal_fps_active_num = g_thermal_fps_cfg_num;
	pthread_mutex_unlock(&g_thermal_cfg_lock);

	g_is_thermal_running = CVI_TRUE;
	param.sched_priority = 85;

	pthread_attr_init(&attr);
	pthread_attr_setschedpolicy(&attr, SCHED_RR);
	pthread_attr_setschedparam(&attr, &param);
	pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);

	ret = pthread_create(&thermal_thread, &attr, (void *)tz_event_handler, NULL);
	pthread_attr_destroy(&attr);
	if (ret != 0) {
		//Non-root processes may lack CAP_SYS_NICE; fall back to SCHED_OTHER.
		CVI_TRACE_SYS(CVI_DBG_WARN, "SCHED_RR create failed: %s, fallback to default\n",
			strerror(ret));
		ret = pthread_create(&thermal_thread, NULL, (void *)tz_event_handler, NULL);
	}
	if (ret != 0) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "pthread_create failed: %s\n", strerror(ret));
		g_is_thermal_running = CVI_FALSE;
		thermal_thread = 0;
		if (therm_sockets[0] >= 0) {
			close(therm_sockets[0]);
			therm_sockets[0] = -1;
		}
		if (therm_sockets[1] >= 0) {
			close(therm_sockets[1]);
			therm_sockets[1] = -1;
		}
		pthread_mutex_unlock(&g_thermal_lock);
		return CVI_FAILURE;
	}
	CVI_TRACE_SYS(CVI_DBG_INFO, "CVI_SYS_StartThermalThread\n");
	pthread_mutex_unlock(&g_thermal_lock);
	return CVI_SUCCESS;
}

CVI_S32 CVI_SYS_StopThermalThread(void)
{
	char buf[8] = {0};

	pthread_mutex_lock(&g_thermal_lock);

	//Note: the thread may have already self-exited (clearing g_is_thermal_running)
	//on an init error; still join it and release the socketpair to avoid fd leaks.
	if (thermal_thread == 0) {
		CVI_TRACE_SYS(CVI_DBG_WARN, "not start yet\n");
		pthread_mutex_unlock(&g_thermal_lock);
		return CVI_FAILURE;
	}

	g_is_thermal_running = CVI_FALSE;
	if (therm_sockets[0] >= 0)
		write(therm_sockets[0], buf, 8);
	pthread_join(thermal_thread, NULL);
	thermal_thread = 0;
	if (therm_sockets[0] >= 0) {
		close(therm_sockets[0]);
		therm_sockets[0] = -1;
	}
	if (therm_sockets[1] >= 0) {
		close(therm_sockets[1]);
		therm_sockets[1] = -1;
	}
	CVI_TRACE_SYS(CVI_DBG_INFO, "CVI_SYS_StopThermalThread\n");
	pthread_mutex_unlock(&g_thermal_lock);
	return CVI_SUCCESS;
}
