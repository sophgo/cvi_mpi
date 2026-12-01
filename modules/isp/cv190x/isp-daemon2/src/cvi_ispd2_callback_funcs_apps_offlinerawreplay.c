#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <dlfcn.h>

#include "cvi_ispd2_callback_funcs_local.h"
#include "isp_json_struct_local.h"
#include "raw_replay_offline.h"

#define OFFLINE_REPLAY_SO "libraw_replay_offline.so"

// shell metacharacters that turn a "cmd_args" string into command injection
static const char gc_szCmdRejectChars[] = ";|&$`><\n\r()'\"\\";

static CVI_BOOL CVI_ISPD2_OfflineValidateCmdArgs(const char *pszCmd)
{
	if ((pszCmd == NULL) || (pszCmd[0] == '\0')) {
		return CVI_FALSE;
	}

	for (const char *p = pszCmd; *p != '\0'; ++p) {
		if (strchr(gc_szCmdRejectChars, *p) != NULL) {
			return CVI_FALSE;
		}
	}

	return CVI_TRUE;
}

static CVI_S32 (*get_cmd_ctrl)(OFFLINE_CTRL_CMD **);

#define GET_SO_FUNC(p_func, func_name) \
{\
	if (!p_func) {\
		char *error = NULL;\
		void *so_handle;\
		dlerror();\
		so_handle = dlopen(OFFLINE_REPLAY_SO, RTLD_LAZY);\
		error = dlerror();\
		if (error != NULL) {\
			ISP_DAEMON2_DEBUG_EX(LOG_ERR, "dlopen %s error : %s", OFFLINE_REPLAY_SO, error);\
		}\
		if (so_handle == NULL) {\
			return CVI_FAILURE;\
		}\
		dlerror();\
		p_func = dlsym(so_handle, func_name);\
		error = dlerror();\
		if (error != NULL) {\
			p_func = NULL;\
			return CVI_FAILURE;\
		}\
	}\
}

static int array_true_2_str(char *arr, int arr_len, char *dst, int dst_len)
{
	int anchor_begin = -1;
	int anchor_end = -1;

	char *p = dst;
	char tmp[24] = { 0 };

	bool front;
	bool cur;
	bool back;

	for (int i = 0; i < arr_len; ++i) {
		cur = arr[i];
		front = i > 0 && arr[i - 1];
		back = i < arr_len - 1 && arr[i + 1];

		if (cur) {
			if (!front && !back) {
				snprintf(tmp, sizeof(tmp), "%d,", i);
			} else if (front) {
				anchor_end = i;
				snprintf(tmp, sizeof(tmp), "%d-%d,", anchor_begin,
					 anchor_end);
			} else if (back) {
				anchor_begin = i;
			}

			if (!back) {
				// snprintf returns the *untruncated* length; the
				// 32-byte dst overruns quickly, and a negative
				// dst_len left unchecked is UB for snprintf
				if (dst_len <= 1) {
					break;
				}
				int n = snprintf(p, dst_len, "%s", tmp);
				if (n < 0) {
					break;
				}
				if (n >= dst_len) {
					n = dst_len - 1;
				}
				p += n;
				dst_len -= n;
			}
		}
	}

	return 0;
}

CVI_S32 CVI_ISPD2_CBFunc_RawReplayOffline_Start(TJSONRpcContentIn *ptIn,
						TJSONRpcContentOut *ptOut,
						JSONObject *pJsonRes)
{
	UNUSED(ptIn);
	UNUSED(ptOut);
	UNUSED(pJsonRes);

	OFFLINE_CTRL_CMD *p_offline_ctrl_cmd;

	GET_SO_FUNC(get_cmd_ctrl, "raw_replay_offline_getCmdCtrl");
	get_cmd_ctrl(&p_offline_ctrl_cmd);

	p_offline_ctrl_cmd->raw_replay_start = 1;

	printf("Start the raw replay !\n");

	return 0;
}

CVI_S32 CVI_ISPD2_CBFunc_RawReplayOffline_Stop(TJSONRpcContentIn *ptIn,
					       TJSONRpcContentOut *ptOut,
					       JSONObject *pJsonRes)
{
	UNUSED(ptIn);
	UNUSED(ptOut);
	UNUSED(pJsonRes);

	OFFLINE_CTRL_CMD *p_offline_ctrl_cmd;

	GET_SO_FUNC(get_cmd_ctrl, "raw_replay_offline_getCmdCtrl");
	get_cmd_ctrl(&p_offline_ctrl_cmd);

	p_offline_ctrl_cmd->raw_replay_stop = 1;

	printf("stop the raw replay !\n");

	return 0;
}

CVI_S32 CVI_ISPD2_CBFunc_RawReplayOffline_Reset(TJSONRpcContentIn *ptIn,
						TJSONRpcContentOut *ptOut,
						JSONObject *pJsonRes)
{
	UNUSED(ptIn);
	UNUSED(ptOut);
	UNUSED(pJsonRes);

	OFFLINE_CTRL_CMD *p_offline_ctrl_cmd;

	GET_SO_FUNC(get_cmd_ctrl, "raw_replay_offline_getCmdCtrl");
	get_cmd_ctrl(&p_offline_ctrl_cmd);

	p_offline_ctrl_cmd->raw_replay_reset = 1;

	printf("reset the raw replay !\n");

	return 0;
}

CVI_S32 CVI_ISPD2_CBFunc_RawReplayOffline_WaitContinue(TJSONRpcContentIn *ptIn,
					       TJSONRpcContentOut *ptOut,
					       JSONObject *pJsonRes)
{
	UNUSED(ptIn);
	UNUSED(ptOut);
	UNUSED(pJsonRes);

	OFFLINE_CTRL_CMD *p_offline_ctrl_cmd;

	GET_SO_FUNC(get_cmd_ctrl, "raw_replay_offline_getCmdCtrl");
	get_cmd_ctrl(&p_offline_ctrl_cmd);

	p_offline_ctrl_cmd->raw_replay_wait_continue = 1;

	printf("wait continue the raw replay !\n");

	return 0;
}

CVI_S32 CVI_ISPD2_CBFunc_RawReplayOffline_Update(TJSONRpcContentIn *ptIn,
						 TJSONRpcContentOut *ptOut,
						 JSONObject *pJsonRes)
{
	UNUSED(ptIn);
	UNUSED(ptOut);
	UNUSED(pJsonRes);

	printf("Update the raw replay !\n");

	OFFLINE_CTRL_CMD *p_offline_ctrl_cmd;
	JSONObject *js_content = ISPD2_json_object_new_object();

	GET_SO_FUNC(get_cmd_ctrl, "raw_replay_offline_getCmdCtrl");
	get_cmd_ctrl(&p_offline_ctrl_cmd);

#define STR_LEN 32
	char run_mode_str[STR_LEN] = { 0 };
	char frame_idx_str[STR_LEN] = { 0 };
	char yuv_save_idx_str[STR_LEN] = { 0 };
	char stop_wait_idx_str[STR_LEN] = { 0 };

	snprintf(run_mode_str, STR_LEN, "%d",
		 p_offline_ctrl_cmd->raw_replay_run_mode);
	snprintf(frame_idx_str, STR_LEN, "%d,%d",
		 p_offline_ctrl_cmd->raw_replay_start_idx,
		 p_offline_ctrl_cmd->raw_replay_end_idx);

	array_true_2_str(p_offline_ctrl_cmd->yuv_save_idx, 1024, yuv_save_idx_str,
			 STR_LEN);
	array_true_2_str(p_offline_ctrl_cmd->stop_wait_idx, 1024,
			 stop_wait_idx_str, STR_LEN);

	printf("run mode str: %s\n", run_mode_str);
	printf("frame_idx_str: %s\n", frame_idx_str);
	printf("yuv_save_idx_str: %s\n", yuv_save_idx_str);
	printf("stop_wait_idx_str: %s\n", stop_wait_idx_str);

	ISPD2_json_object_object_add(
		js_content, "method",
		ISPD2_json_object_new_string("CVI_RawReplay_Update"));
	ISPD2_json_object_object_add(
		js_content, "run_mode",
		ISPD2_json_object_new_string(run_mode_str));
	ISPD2_json_object_object_add(
		js_content, "frame_idx",
		ISPD2_json_object_new_string(frame_idx_str));
	ISPD2_json_object_object_add(
		js_content, "yuv_save_idx",
		ISPD2_json_object_new_string(yuv_save_idx_str));
	ISPD2_json_object_object_add(
		js_content, "stop_wait_idx",
		ISPD2_json_object_new_string(stop_wait_idx_str));
	ISPD2_json_object_object_add(pJsonRes, "Content", js_content);

	return 0;
}

CVI_S32 CVI_ISPD2_CBFunc_RawReplayOffline_SetRunMode(TJSONRpcContentIn *ptIn,
						     TJSONRpcContentOut *ptOut,
						     JSONObject *pJsonRes)
{
	printf("Raw replay set the run mode!\n");
	UNUSED(ptOut);
	UNUSED(pJsonRes);

	char run_mode_str[16] = { 0 };
	JSONObject *run_mode_jso = NULL;
	OFFLINE_CTRL_CMD *p_offline_ctrl_cmd;

	if (ptIn->pParams == NULL ||
		ISPD2_json_object_object_get_ex(ptIn->pParams, "run_mode", &run_mode_jso) == 0 ||
		run_mode_jso == NULL) {
		CVI_ISPD2_Utils_ComposeMissParameterErrorMessage(ptOut);
		return CVI_FAILURE;
	}
	snprintf(run_mode_str, 16, "%s",
		 ISPD2_json_object_get_string(run_mode_jso));

	printf("run mode: %s\n", run_mode_str);

	char *p = run_mode_str;

	while (*p && *p == ' ') {
		p++;
	}

	if (*p && (*p == '#' || !isdigit((unsigned char)(*p)))) {
		return 0;
	}

	GET_SO_FUNC(get_cmd_ctrl, "raw_replay_offline_getCmdCtrl");
	get_cmd_ctrl(&p_offline_ctrl_cmd);

	p_offline_ctrl_cmd->raw_replay_run_mode = atoi(p);
	return 0;
}

CVI_S32 CVI_ISPD2_CBFunc_RawReplayOffline_SetFrame(TJSONRpcContentIn *ptIn,
						   TJSONRpcContentOut *ptOut,
						   JSONObject *pJsonRes)
{
	printf("Raw replay set the frame!\n");
	UNUSED(ptOut);
	UNUSED(pJsonRes);

	char frame_idx_str[64] = { 0 };
	JSONObject *frame_set_jso = NULL;
	OFFLINE_CTRL_CMD *p_offline_ctrl_cmd;

	if (ptIn->pParams == NULL ||
		ISPD2_json_object_object_get_ex(ptIn->pParams, "frame_set", &frame_set_jso) == 0 ||
		frame_set_jso == NULL) {
		CVI_ISPD2_Utils_ComposeMissParameterErrorMessage(ptOut);
		return CVI_FAILURE;
	}
	snprintf(frame_idx_str, 64, "%s",
		 ISPD2_json_object_get_string(frame_set_jso));

	printf("frame set: %s\n", frame_idx_str);

	char *p = frame_idx_str;

	int frame_start = -1;
	int frame_end = -1;

	while (*p && *p == ' ') {
		p++;
	}

	if (*p && *p == '#') {
		return 0;
	}

	// frame start
	if (*p && isdigit((unsigned char)(*p))) {
		frame_start = atoi(p);
		while (*p && isdigit((unsigned char)(*p))) {
			p++;
		}
	}

	while (*p && !isdigit((unsigned char)(*p))) {
		p++;
	}

	// frame end
	if (*p && isdigit((unsigned char)(*p))) {
		frame_end = atoi(p);
	}

	printf("frame start: %d, frame end: %d\n", frame_start, frame_end);

	GET_SO_FUNC(get_cmd_ctrl, "raw_replay_offline_getCmdCtrl");
	get_cmd_ctrl(&p_offline_ctrl_cmd);

	if (frame_start != -1) {
		p_offline_ctrl_cmd->raw_replay_start_idx = frame_start;
	}

	if (frame_end != -1) {
		p_offline_ctrl_cmd->raw_replay_end_idx = frame_end;
		if (p_offline_ctrl_cmd->raw_replay_end_idx >
		    p_offline_ctrl_cmd->raw_replay_max_frame_id) {
			p_offline_ctrl_cmd->raw_replay_end_idx =
				p_offline_ctrl_cmd->raw_replay_max_frame_id;
		}
	}

	return 0;
}

CVI_S32 CVI_ISPD2_CBFunc_RawReplayOffline_SetYuvSave(TJSONRpcContentIn *ptIn,
						     TJSONRpcContentOut *ptOut,
						     JSONObject *pJsonRes)
{
	UNUSED(ptOut);
	UNUSED(pJsonRes);

	printf("Raw replay set the yuv save!\n");

	char yuv_save_str[128] = { 0 };
	JSONObject *yuv_save_jso = NULL;
	OFFLINE_CTRL_CMD *p_offline_ctrl_cmd;

	if (ptIn->pParams == NULL ||
		ISPD2_json_object_object_get_ex(ptIn->pParams, "yuv_save_arr", &yuv_save_jso) == 0 ||
		yuv_save_jso == NULL) {
		CVI_ISPD2_Utils_ComposeMissParameterErrorMessage(ptOut);
		return CVI_FAILURE;
	}
	snprintf(yuv_save_str, 128, "%s",
		 ISPD2_json_object_get_string(yuv_save_jso));

	printf("yuv save arr: %s\n", yuv_save_str);

	char *p = yuv_save_str;

	int begin = -1;
	int end = -1;

	char tmp[1024] = { 0 };

	GET_SO_FUNC(get_cmd_ctrl, "raw_replay_offline_getCmdCtrl");
	get_cmd_ctrl(&p_offline_ctrl_cmd);

	while (*p && *p == ' ') {
		p++;
	}

	if (*p && *p == '#') {
		memcpy(p_offline_ctrl_cmd->yuv_save_idx, tmp, 1024);
		return 0;
	}

	while (*p) {
		if (isdigit((unsigned char)(*p))) {
			begin = atoi(p);
			while (*p && isdigit((unsigned char)(*p))) {
				p++;
			}
			if (*p == '-' && *(p + 1) && isdigit((unsigned char)(*(p + 1)))) {
				p++;
				end = atoi(p);
				while (*p && isdigit((unsigned char)(*p))) {
					p++;
				}
				if (begin < 1024 && begin >= 0 &&
				    begin <= end && end < 1024) {
					for (int i = begin; i <= end; ++i) {
						tmp[i] = 1;
					}
				}
			} else {
				if (begin < 1024 && begin >= 0) {
					tmp[begin] = 1;
				}
			}
		} else {
			if (*p == '*' || *p == '&' || *p == '!') {
				// max_frame_id is unvalidated input, keep it
				// inside the marker array bounds
				if (p_offline_ctrl_cmd->raw_replay_max_frame_id >= 0 &&
					p_offline_ctrl_cmd->raw_replay_max_frame_id < 1024) {
					tmp[p_offline_ctrl_cmd->raw_replay_max_frame_id] = 1;
				}
			}
			p++;
		}
	}

	memcpy(p_offline_ctrl_cmd->yuv_save_idx, tmp, 1024);

	printf("save yuv idx:\n");
	for (int i = 0; i < 1024; ++i) {
		if (p_offline_ctrl_cmd->yuv_save_idx[i]) {
			printf("%d, ", i);
		}
	}
	printf("\n");

	return 0;
}

CVI_S32 CVI_ISPD2_CBFunc_RawReplayOffline_SetStopWait(TJSONRpcContentIn *ptIn,
						      TJSONRpcContentOut *ptOut,
						      JSONObject *pJsonRes)
{
	UNUSED(ptOut);
	UNUSED(pJsonRes);

	printf("Raw replay set the stop wait!\n");

	char stop_wait_str[128] = { 0 };
	JSONObject *stop_wait_jso = NULL;

	if (ptIn->pParams == NULL ||
		ISPD2_json_object_object_get_ex(ptIn->pParams, "stop_wait", &stop_wait_jso) == 0 ||
		stop_wait_jso == NULL) {
		CVI_ISPD2_Utils_ComposeMissParameterErrorMessage(ptOut);
		return CVI_FAILURE;
	}

	OFFLINE_CTRL_CMD *p_offline_ctrl_cmd;

	GET_SO_FUNC(get_cmd_ctrl, "raw_replay_offline_getCmdCtrl");
	get_cmd_ctrl(&p_offline_ctrl_cmd);

	snprintf(stop_wait_str, 128, "%s",
		 ISPD2_json_object_get_string(stop_wait_jso));

	printf("stop wait arr: %s\n", stop_wait_str);

	char *p = stop_wait_str;

	int begin = -1;
	int end = -1;

	char tmp[1024] = { 0 };

	while (*p && *p == ' ') {
		p++;
	}

	if (*p && *p == '#') {
		memcpy(p_offline_ctrl_cmd->stop_wait_idx, tmp, 1024);
		return 0;
	}

	while (*p) {
		if (isdigit((unsigned char)(*p))) {
			begin = atoi(p);
			while (*p && isdigit((unsigned char)(*p))) {
				p++;
			}
			if (*p && *p == '-' && *(p + 1) && isdigit((unsigned char)(*(p + 1)))) {
				p++;
				end = atoi(p);
				while (*p && isdigit((unsigned char)(*p))) {
					p++;
				}
				if (begin < 1024 && begin >= 0 &&
				    begin <= end && end < 1024) {
					for (int i = begin; i <= end; ++i) {
						tmp[i] = 1;
					}
				}
			} else {
				if (begin < 1024 && begin >= 0) {
					tmp[begin] = 1;
				}
			}
		} else {
			if (*p == '*' || *p == '&' || *p == '!') {
				// max_frame_id is unvalidated input, keep it
				// inside the marker array bounds
				if (p_offline_ctrl_cmd->raw_replay_max_frame_id >= 0 &&
					p_offline_ctrl_cmd->raw_replay_max_frame_id < 1024) {
					tmp[p_offline_ctrl_cmd->raw_replay_max_frame_id] =
						1;
				}
			}
			p++;
		}
	}

	memcpy(p_offline_ctrl_cmd->stop_wait_idx, tmp, 1024);

	// debug:
	printf("stop wait idx:\n");
	for (int i = 0; i < 1024; ++i) {
		if (p_offline_ctrl_cmd->stop_wait_idx[i]) {
			printf("%d, ", i);
		}
	}
	printf("\n");

	return 0;
}

CVI_S32 CVI_ISPD2_CBFunc_RawReplayOffline_SetCmdArgs(TJSONRpcContentIn *ptIn,
						     TJSONRpcContentOut *ptOut,
						     JSONObject *pJsonRes)
{
	UNUSED(ptIn);
	UNUSED(ptOut);
	UNUSED(pJsonRes);

	printf("Raw replay set the cmd args!\n");

	char cmd_args[256] = { 0 };
	JSONObject *cmd_jso = NULL;

	if (ptIn->pParams == NULL ||
		ISPD2_json_object_object_get_ex(ptIn->pParams, "cmd_args", &cmd_jso) == 0 ||
		cmd_jso == NULL) {
		CVI_ISPD2_Utils_ComposeMissParameterErrorMessage(ptOut);
		return CVI_FAILURE;
	}
	snprintf(cmd_args, 256, "%s", ISPD2_json_object_get_string(cmd_jso));

	if (!CVI_ISPD2_OfflineValidateCmdArgs(cmd_args)) {
		ISP_DAEMON2_DEBUG(LOG_ERR, "cmd_args rejected: shell metacharacter or empty");
		CVI_ISPD2_Utils_ComposeMessage(ptOut, JSONRPC_CODE_INVALID_PARAMS,
			"cmd_args contains rejected characters");
		return CVI_FAILURE;
	}

	printf("cmd args: %s\n", cmd_args);

	system(cmd_args);

	return 0;
}
