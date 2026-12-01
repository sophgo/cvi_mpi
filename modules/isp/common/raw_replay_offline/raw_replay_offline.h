#pragma once

#include "cvi_type.h"
#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

typedef enum _RAWPLAY_OP_MODE {
	RAW_OP_MODE_NORMAL = 0,
	RAW_OP_MODE_AE_SIM = 1,
	RAW_OP_MODE_AWB_SIM = 2,
	RAW_OP_MODE_AF_SIM = 3,
} RAWPLAY_OP_MODE;

typedef enum {
	BB,
	GB,
	GR,
	RR,
	BAYER_CHANNEL_SIZE,
} BAYER_CHANNEL;

typedef struct _OFFLINE_CTRL_CMD {
	int raw_replay_start;
	int raw_replay_stop;
	int raw_replay_reset;
	int raw_replay_start_idx;
	int raw_replay_end_idx;
	int raw_replay_run_mode; // 0: loop; 1: loop and reset
	char yuv_save_idx[1024];
	char stop_wait_idx[1024];
	int raw_replay_wait_continue;
	int raw_replay_max_frame_id;
} OFFLINE_CTRL_CMD;

#define DISABLE_AWB_UPDATE_CTRL       (1 << 0)

CVI_S32 raw_replay_offline_init(char *boardPath);
void raw_replay_offline_uninit(void);
CVI_S32 start_raw_replay_offline(VI_PIPE ViPipe);
CVI_S32 stop_raw_replay_offline(void);
CVI_S32 raw_replay_offline_getCmdCtrl(OFFLINE_CTRL_CMD **pp_offline_ctrl_cmd);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
