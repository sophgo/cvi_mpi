#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>

#include "cvi_buffer.h"
#include "cvi_comm_vb.h"
#include "cvi_comm_video.h"
#include "cvi_comm_isp.h"
#include "cvi_comm_3a.h"
#include "cvi_vi.h"
#include "cvi_sys.h"
#include "cvi_vb.h"
#include "cvi_ae.h"
#include "cvi_awb.h"
#include "cvi_isp.h"

#include "3A_internal.h"
#include "raw_replay_offline.h"

#define LOGOUT(fmt, arg...) printf("%s,%d: " fmt, __func__, __LINE__, ##arg)

#define ERROR_IF(EXP)                  \
	do {                               \
		if (EXP) {                     \
			LOGOUT("error: "#EXP"\n"); \
		}                              \
	} while (0)

#define PATH_MAX_LEN 256
#define SEC_TO_USEC 1000000

#define START_PATH "/mnt/data/raw_replay_start"
#define RESET_PATH "/mnt/data/raw_replay_reset"
#define SET_PATH "/mnt/data/raw_replay_set"
#define SAVE_PATH "/mnt/data/raw_replay_save_start"
#define CMD_RM "rm -rf "
#define CMD_TOUCH "touch "
#define OFFLINE_CTRL_CMD_PATH "/mnt/data/offline_ctrl_cmd.bin"
#define YUV_DIR "/mnt/data/yuv_dir"
#define LOAD_FRAME (20)

typedef struct _RAW_REPLAY_INFO {
	CVI_S32 isValid;
	CVI_S32 numFrame;
	CVI_S32 curFrame;
	CVI_S32 width;
	CVI_S32 height;
	CVI_S32 bayerID;
	CVI_S32 enWDR;
	CVI_S32 ISO;
	CVI_FLOAT lightValue;
	CVI_S32 colorTemp;
	CVI_S32 ispDGain;
	CVI_S32 exposureRatio;
	CVI_S32 exposureAGain;
	CVI_S32 exposureDGain;
	CVI_S32 longExposure;
	CVI_S32 shortExposure;
	CVI_S32 WB_RGain;
	CVI_S32 WB_GGain;
	CVI_S32 WB_BGain;
	CVI_S32 CCM[9];
	CVI_S32 BLC_Offset[4];
	CVI_S32 BLC_Gain[4];
	CVI_S32 size;

	CVI_S32 roiFrameNum;
	RECT_S stRoiRect;
	CVI_S32 roiFrameSize;

	CVI_S32 op_mode;
	CVI_S32 AGainSF;
	CVI_S32 DGainSF;
	CVI_S32 ispDGainSF;

	CVI_S32 pixFormat;
	CVI_S32 is_dpcm;
} RAW_REPLAY_INFO;

typedef struct _ISP_ALGO_RESULT_S {
	CVI_U32 u32FrameIdx;
	CVI_U32 u32IspPostDgain;
	CVI_U32 u32IspPreDgain;
	CVI_U32 u32IspPostDgainSE;
	CVI_U32 u32IspPreDgainSE;
	CVI_FLOAT afAEEVRatio[ISP_CHANNEL_MAX_NUM];
	CVI_U32 u32PreIso;
	CVI_U32 u32PostIso;
	CVI_U32 u32PreBlcIso;
	CVI_U32 u32PostBlcIso;
	CVI_U32 u32PostNpIso;
	CVI_U32 u32PreNpIso;
	CVI_U32 au32ExpRatio[3];
	CVI_S16  currentLV;
	CVI_U32  u32AvgLuma;
	WDR_MODE_E enFSWDRMode;
	CVI_U32 u32ColorTemp;
	CVI_U32 au32WhiteBalanceGain[ISP_BAYER_CHN_NUM];
	CVI_U32 au32WhiteBalanceGainPre[ISP_BAYER_CHN_NUM];
} ISP_ALGO_RESULT_S;
typedef enum {
	RAW_REPLAY_INIT,
	RAW_REPLAY_RELOAD,
	RAW_REPLAY_UPDATE,
	RAW_REPLAY_SLEEP,
	RAW_REPLAY_STOP,
} RAW_REPLAY_OFFLINE_STATUS;

typedef struct {
	RAW_REPLAY_INFO *pRawHeader;
	CVI_U16 *leSe;
	CVI_U8 *le;
	CVI_U8 *se;
	CVI_S32 mSz16b;
	CVI_U32 sz16b;
	CVI_U32 sz12b;
	FILE *rawFp;

	CVI_U8 *rawLeVir;
	CVI_U8 *rawSeVir;
	FILE *le12Fd;
	FILE *se12Fd;
	CVI_S32 rawBlockFrameStartId;
	CVI_S32 rawBlockFrameEndId;
	CVI_S32 blockMaxFrame;

	VI_PIPE ViPipe;
	VB_POOL poolId;
	VB_BLK blk[2];
	CVI_U32 u32BlkSize;
	CVI_U64 u64PhyAddr[2];
	CVI_VOID *pu8VirAddr[2];

	pthread_t rawReplayTid;
	CVI_BOOL bRawReplayThreadEnabled;

	CVI_BOOL isRawReplayReady;
	RAW_REPLAY_OFFLINE_STATUS rawReplayStatus;
	VI_DEV_TIMING_ATTR_S timingAttr;
} RAW_REPLAY_BOARD_CTX_S;

static RAW_REPLAY_BOARD_CTX_S *pRawReplayBoardCtx;

static CVI_S32 load_rawFileName_from_path(CVI_CHAR *path, CVI_CHAR *rawFileName, CVI_S32 maxFileNameLen);
static CVI_S32 load_raw_info_from_file(CVI_CHAR *boardPath, CVI_CHAR *rawFileName, RAW_REPLAY_INFO *pRawInfo);
static CVI_VOID *raw_replay_offline_thread(CVI_VOID *arg);
static CVI_S32 isp_get_chn_frame(CVI_U8 chn, CVI_U32 curFrame, CVI_U32 loopNum);
static CVI_S32 save_yuv2file(const CVI_CHAR *filename, VIDEO_FRAME_INFO_S *pstVideoFrame);

//static CVI_U32 frameCnt;
static CVI_S32 isReset;

OFFLINE_CTRL_CMD offlineCtrlCmd;

CVI_S32 raw_replay_offline_getCmdCtrl(OFFLINE_CTRL_CMD **pp_offline_ctrl_cmd)
{
	*pp_offline_ctrl_cmd = &offlineCtrlCmd;

	return CVI_SUCCESS;
}

CVI_S32 raw_replay_offline_init(CVI_CHAR *boardPath)
{
	CVI_CHAR rawFileName[PATH_MAX_LEN];
	CVI_CHAR rawFilePath[PATH_MAX_LEN];

	// Calloc and Reset Raw_Replay_Ctx
	pRawReplayBoardCtx = (RAW_REPLAY_BOARD_CTX_S *) calloc(1, sizeof(RAW_REPLAY_BOARD_CTX_S));
	if (pRawReplayBoardCtx == NULL) {
		LOGOUT("pRawReplayBoardCtx calloc fail!!!\n");
		return CVI_FAILURE;
	}
	memset(pRawReplayBoardCtx, 0, sizeof(RAW_REPLAY_BOARD_CTX_S));
	pRawReplayBoardCtx->rawReplayStatus = RAW_REPLAY_INIT;
	pRawReplayBoardCtx->poolId = VB_INVALID_POOLID;

	// Calloc and Reset Raw Info
	pRawReplayBoardCtx->pRawHeader = (RAW_REPLAY_INFO *) calloc(1, sizeof(RAW_REPLAY_INFO));
	if (pRawReplayBoardCtx->pRawHeader == NULL) {
		LOGOUT("pRawReplayBoardCtx->pRawHeader calloc failed!\n");
		return CVI_FAILURE;
	}
	memset(pRawReplayBoardCtx->pRawHeader, 0, sizeof(RAW_REPLAY_INFO));

	// Load Raw Info from path
	load_rawFileName_from_path(boardPath, rawFileName, PATH_MAX_LEN);
	LOGOUT("Loading Raw FileName:%s\n", rawFileName);
	load_raw_info_from_file(boardPath, rawFileName, pRawReplayBoardCtx->pRawHeader);
	RAW_REPLAY_INFO *pRawInfo = (RAW_REPLAY_INFO *) pRawReplayBoardCtx->pRawHeader;

	LOGOUT("RawFileInfo: %dX%d, numFrame=%d, WDR=%d, bayer=%d, size=%dX%d\n", pRawInfo->width,
					pRawInfo->height, pRawInfo->numFrame, pRawInfo->enWDR,
					pRawInfo->bayerID, pRawReplayBoardCtx->mSz16b, pRawInfo->numFrame);

	// Calloc and Reset Raw Data(16bit&12bit) by Raw Info
	pRawReplayBoardCtx->leSe = (CVI_U16 *) calloc(1, pRawReplayBoardCtx->mSz16b);
	if (pRawReplayBoardCtx->leSe == NULL) {
		LOGOUT("pRawReplayBoardCtx->leSe calloc failed!\n");
		return CVI_FAILURE;
	}
	memset(pRawReplayBoardCtx->leSe, 0, sizeof(pRawReplayBoardCtx->mSz16b));

	pRawReplayBoardCtx->le = (CVI_U8 *) calloc(1, pRawReplayBoardCtx->sz12b);
	if (pRawReplayBoardCtx->le == NULL) {
		LOGOUT("pRawReplayBoardCtx->le calloc failed!\n");
		return CVI_FAILURE;
	}
	memset(pRawReplayBoardCtx->le, 0, sizeof(pRawReplayBoardCtx->sz12b));

	if (pRawInfo->enWDR) {
		pRawReplayBoardCtx->se = (CVI_U8 *) calloc(1, pRawReplayBoardCtx->sz12b);
		if (pRawReplayBoardCtx->se == NULL) {
			LOGOUT("pRawReplayBoardCtx->se calloc failed!\n");
			return CVI_FAILURE;
		}
		memset(pRawReplayBoardCtx->se, 0, sizeof(pRawReplayBoardCtx->sz12b));
	}

	// Open RawFile to Load Data
	snprintf(rawFilePath, PATH_MAX_LEN, "%s/%s.raw", boardPath, rawFileName);
	pRawReplayBoardCtx->rawFp = fopen(rawFilePath, "rb");
	if (pRawReplayBoardCtx->rawFp == NULL) {
		LOGOUT("fopen %s failed!\n", rawFilePath);
		return CVI_FAILURE;
	}

	// pRawReplayBoardCtx Init
	pRawReplayBoardCtx->bRawReplayThreadEnabled = CVI_FALSE;
	pRawReplayBoardCtx->isRawReplayReady = CVI_FALSE;
	pRawReplayBoardCtx->timingAttr.bEnable = CVI_FALSE;
	pRawReplayBoardCtx->timingAttr.s32FrmRate = 25;

	// init vb
	VB_POOL_CONFIG_S stVbConf = { 0 };

	stVbConf.u32BlkCnt = 2;

	pRawReplayBoardCtx->u32BlkSize = COMMON_GetPicBufferSize(pRawInfo->width,
									pRawInfo->height,
									VI_PIXEL_FORMAT, DATA_BITWIDTH_8,
									COMPRESS_MODE_NONE, DEFAULT_ALIGN
								);

	stVbConf.enRemapMode = VB_REMAP_MODE_CACHED;
	snprintf(stVbConf.acName, MAX_VB_POOL_NAME_LEN, "%s", "raw_replay_offline_vb");

	if (pRawReplayBoardCtx->poolId == 0) {
		pRawReplayBoardCtx->poolId = CVI_VB_CreatePool(&stVbConf);
		if (pRawReplayBoardCtx->poolId == VB_INVALID_POOLID) {
			LOGOUT("CVI_VB_SetConf failed!\n");
			return CVI_FAILURE;
		}
	}

	for (CVI_U32 i = 0; i < stVbConf.u32BlkCnt; i++) {
		pRawReplayBoardCtx->blk[i] = CVI_VB_GetBlock(pRawReplayBoardCtx->poolId,
					pRawReplayBoardCtx->u32BlkSize);
		if (pRawReplayBoardCtx->blk[i] == VB_INVALID_HANDLE) {
			LOGOUT("get VB blk failed\n");
			goto destoryPool;
		}

		pRawReplayBoardCtx->u64PhyAddr[i] = CVI_VB_Handle2PhysAddr(pRawReplayBoardCtx->blk[i]);
		pRawReplayBoardCtx->pu8VirAddr[i] = CVI_SYS_Mmap(pRawReplayBoardCtx->u64PhyAddr[i], pRawReplayBoardCtx->u32BlkSize);
	}

	offlineCtrlCmd.raw_replay_max_frame_id = pRawInfo->numFrame - 1;
	offlineCtrlCmd.raw_replay_end_idx = pRawInfo->numFrame - 1;
	offlineCtrlCmd.raw_replay_reset = 1;

	return CVI_SUCCESS;

destoryPool:
	CVI_VB_DestroyPool(pRawReplayBoardCtx->poolId);

	return CVI_FAILURE;
}

CVI_VOID raw_replay_offline_uninit(CVI_VOID)
{
	if (pRawReplayBoardCtx->pRawHeader != NULL) {
		free(pRawReplayBoardCtx->pRawHeader);
	}
	if (pRawReplayBoardCtx->leSe != NULL) {
		free(pRawReplayBoardCtx->leSe);
	}
	if (pRawReplayBoardCtx->le != NULL) {
		free(pRawReplayBoardCtx->le);
	}
	if (pRawReplayBoardCtx->se != NULL) {
		free(pRawReplayBoardCtx->se);
	}
	if (pRawReplayBoardCtx->rawLeVir != NULL) {
		free(pRawReplayBoardCtx->rawSeVir);
	}
	if (pRawReplayBoardCtx->rawSeVir != NULL) {
		free(pRawReplayBoardCtx->rawSeVir);
	}
	if (pRawReplayBoardCtx->rawFp != NULL) {
		fclose(pRawReplayBoardCtx->rawFp);
	}
	if (pRawReplayBoardCtx->le12Fd) {
		fclose(pRawReplayBoardCtx->le12Fd);
	}
	if (pRawReplayBoardCtx->se12Fd) {
		fclose(pRawReplayBoardCtx->se12Fd);
	}

	for (int i = 0; i < 2; ++i) {
		if (pRawReplayBoardCtx->blk[i]) {
			CVI_VB_ReleaseBlock(pRawReplayBoardCtx->blk[i]);
		}
	}

	if (pRawReplayBoardCtx->poolId) {
		CVI_VB_DestroyPool(pRawReplayBoardCtx->poolId);
	}

	free(pRawReplayBoardCtx);
}

CVI_S32 start_raw_replay_offline(VI_PIPE ViPipe)
{
	if (pRawReplayBoardCtx == NULL) {
		LOGOUT("pRawReplayBoardCtx == NULL\n");
		return CVI_FAILURE;
	}

	CVI_ISP_AESetRawReplayMode(0, CVI_TRUE);

	if (!pRawReplayBoardCtx->bRawReplayThreadEnabled) {
		pRawReplayBoardCtx->ViPipe = ViPipe;
		pRawReplayBoardCtx->bRawReplayThreadEnabled = CVI_TRUE;

		if (pthread_create(&pRawReplayBoardCtx->rawReplayTid, NULL, raw_replay_offline_thread,
									pRawReplayBoardCtx->pRawHeader) != 0) {
			LOGOUT("pthread_create failed!\n");
			return CVI_FAILURE;
		}
	}

	return CVI_SUCCESS;
}

CVI_S32 stop_raw_replay_offline(CVI_VOID)
{
	CVI_ISP_AESetRawReplayMode(0, CVI_FALSE);

	if (pRawReplayBoardCtx->bRawReplayThreadEnabled) {

		pRawReplayBoardCtx->bRawReplayThreadEnabled = CVI_FALSE;

		pthread_join(pRawReplayBoardCtx->rawReplayTid, NULL);

		pRawReplayBoardCtx->rawReplayStatus = RAW_REPLAY_STOP;
	}

	system(CMD_RM RESET_PATH);
	system(CMD_RM SET_PATH);
	system(CMD_RM START_PATH);
	system(CMD_RM SAVE_PATH);
	system(CMD_RM YUV_DIR);

	return CVI_SUCCESS;
}

// load rawFileName from filePath
static CVI_S32 load_rawFileName_from_path(CVI_CHAR *path, CVI_CHAR *rawFileName, CVI_S32 maxFileNameLen)
{
	DIR *dirPtr = NULL;
	struct dirent *ptrDir = NULL;
	CVI_S32 fileNameLen = 0;

	dirPtr = opendir(path);
	if (dirPtr == NULL) {
		perror("Failed to open directory");
		return CVI_FAILURE;
	}
	while ((ptrDir = readdir(dirPtr)) != NULL) {
		if (strcmp(ptrDir->d_name, "..") == 0) {
			continue;
		}
		// Load file name from .raw
		if (ptrDir->d_type == DT_REG) {
			if (strstr(ptrDir->d_name, ".raw") != 0) {
				fileNameLen = strlen(ptrDir->d_name);
				if (fileNameLen > maxFileNameLen) {
					LOGOUT("file name is too long!\n");
					return CVI_FAILURE;
				}
				snprintf(rawFileName, fileNameLen - 3, "%s", ptrDir->d_name);
				break;
			}
		}
	}
	closedir(dirPtr);
	return CVI_SUCCESS;
}

static CVI_S32 Bayer_16bit_2_12bit(CVI_U16 *buffer16bit, CVI_U8 *le, CVI_U8 *se,
						CVI_U16 width, CVI_U16 height)
{
	CVI_U32 rowIdx, colIdx;
	CVI_U16 pixel1, pixel2;
	CVI_U8 *ptrLe, *ptrSe;
	CVI_U16 frameWidth = width;

	if (se) {
		frameWidth = 2 * width;
	} else {
	}

	if (buffer16bit == NULL || le == NULL) {
		LOGOUT("pointer is NULL\n");
		return CVI_FAILURE;
	}

	ptrLe = le;
	ptrSe = se;

	for (rowIdx = 0; rowIdx < height; rowIdx++) {
		for (colIdx = 0; colIdx < width; colIdx += 2) {
			pixel1 = *buffer16bit;
			pixel2 = *(buffer16bit + 1);

			*ptrLe = (pixel1 >> 4) & 0xFF;
			*(ptrLe + 1) = (pixel2 >> 4) & 0xFF;
			*(ptrLe + 2) = (pixel1 & 0x0F) | ((pixel2 & 0x0F) << 4);
			buffer16bit += 2;
			ptrLe += 3;
		}

		for (colIdx = width; colIdx < frameWidth; colIdx += 2) {
			pixel1 = *buffer16bit;
			pixel2 = *(buffer16bit + 1);

			*ptrSe = (pixel1 >> 4) & 0xFF;
			*(ptrSe + 1) = (pixel2 >> 4) & 0xFF;
			*(ptrSe + 2) = (pixel1 & 0x0F) | ((pixel2 & 0x0F) << 4);
			buffer16bit += 2;
			ptrSe += 3;
		}
	}

	return CVI_SUCCESS;
}

static CVI_S32 load_one_frame_data_from_file(FILE *fp, RAW_REPLAY_INFO *pRawInfo, CVI_S32 curFrame)
{
	static CVI_S32 preFrame = -1;

	if (preFrame == curFrame) {
		return CVI_SUCCESS;
	}
	preFrame = curFrame;

	long offsetBytes = (long)curFrame * pRawReplayBoardCtx->mSz16b;
	CVI_U64 frameRead;

	fseek(fp, offsetBytes, SEEK_SET);

	// Read and Transform 16bit Data to 12bit
	frameRead = fread(pRawReplayBoardCtx->leSe, 1, pRawReplayBoardCtx->mSz16b, fp);
	if (frameRead < (CVI_U64) pRawReplayBoardCtx->mSz16b) {
		// return failure if rearch the end of file
		if (feof(fp)) {
			LOGOUT("End of file reached prematurely after %d frames[%" PRIu64 "/%d].\n",
						curFrame+1, frameRead, pRawReplayBoardCtx->mSz16b);
		} else {
			LOGOUT("File read error after %d frames[%" PRIu64 "/%d].\n", curFrame+1,
						frameRead, pRawReplayBoardCtx->mSz16b);
		}
		return CVI_FAILURE;
	}

	Bayer_16bit_2_12bit(pRawReplayBoardCtx->leSe, pRawReplayBoardCtx->le,
							pRawReplayBoardCtx->se, pRawInfo->width, pRawInfo->height);
	return CVI_SUCCESS;
}

static CVI_CHAR *get_str_value(const CVI_CHAR *src, const CVI_CHAR *str)
{
	CVI_S32 idx = 0;
	CVI_CHAR *temp = NULL;
	static CVI_CHAR value[PATH_MAX_LEN] = {0};

	temp = strstr(src, str);
	if (temp == NULL) {
		goto FAIL;
	}
	temp = strchr(temp, '=');
	if (temp == NULL) {
		goto FAIL;
	}
	temp = strchr(temp, ' ');
	if (temp == NULL) {
		goto FAIL;
	}
	temp++;

	memset(value, '\0', PATH_MAX_LEN);
	for (idx = 0; idx < PATH_MAX_LEN; idx++) {
		value[idx] = *temp;
		temp++;
		if (*temp == '\r' || *temp == '\n') {
			break;
		}
	}
	return value;

FAIL:
	LOGOUT("get %s value fail!\n", str);
	return NULL;
}

// load raw info from TXT file
static CVI_S32 load_raw_info_from_file(CVI_CHAR *boardPath, CVI_CHAR *rawFileName, RAW_REPLAY_INFO *pRawInfo)
{
	FILE *fp = NULL;
	CVI_CHAR *src = NULL;
	CVI_CHAR *value = NULL;
	struct stat statBuf;
	CVI_CHAR rawInfoFile[PATH_MAX_LEN] = {0};
	CVI_CHAR bayerFormat[20], wdrFormat[20];
	CVI_CHAR *bayerAndWdr = NULL;

	LOGOUT("raw info:\n");
	// Load Raw Info from RawFile Name
	// e.g:2560X1440_GRBG_Linear_-color=2_-bits=12_-frame=15_-hdr=1_ISO=100_20241029101706
	if (sscanf(rawFileName, "%dX%d", &pRawInfo->width, &pRawInfo->height) != 2) {
		LOGOUT("Failed to load Raw W*H.\n");
		goto FAIL;
	}
	bayerAndWdr = strchr(rawFileName, '_') + 1;
	if (sscanf(bayerAndWdr, "%16[^_]_%16[^_-]", bayerFormat, wdrFormat) != 2) {
		LOGOUT("Failed to load Raw Format.\n");
		goto FAIL;
	}
	if (strcmp(bayerFormat, "BGGR") == 0) {
		pRawInfo->bayerID = 0;
	} else if (strcmp(bayerFormat, "GBRG") == 0) {
		pRawInfo->bayerID = 1;
	} else if (strcmp(bayerFormat, "GRBG") == 0) {
		pRawInfo->bayerID = 2;
	} else if (strcmp(bayerFormat, "RGGB") == 0) {
		pRawInfo->bayerID = 3;
	} else {
		LOGOUT("bayerFormat(%s) is wrong! Please recheck.\n", bayerFormat);
		goto FAIL;
	}
	if (strcmp(wdrFormat, "Linear") == 0) {
		pRawInfo->enWDR = 0;
	} else if (strcmp(wdrFormat, "WDR") == 0) {
		pRawInfo->enWDR = 1;
	} else {
		LOGOUT("wdrFormat(%s) is wrong! Please recheck.\n", wdrFormat);
		goto FAIL;
	}
	sscanf(strstr(rawFileName, "-frame="), "-frame=%d", &pRawInfo->numFrame);

	// deal the wdr
	if (pRawInfo->enWDR) {
		pRawInfo->width /= 2;
	}

	pRawInfo->curFrame = 0;
	pRawInfo->pixFormat = 0;		// PixelFormat: 0 raw, !0 yuv(22 yuyv422,...)
	pRawReplayBoardCtx->sz16b = (CVI_U32) pRawInfo->width * pRawInfo->height * 2;		// 16bit RawSize
	pRawReplayBoardCtx->sz12b = (CVI_U32) pRawInfo->width * pRawInfo->height * 1.5;	// 12bit RawSize

	if (pRawInfo->enWDR) {
		pRawReplayBoardCtx->mSz16b = 2 * pRawReplayBoardCtx->sz16b;
	} else {
		pRawReplayBoardCtx->mSz16b = pRawReplayBoardCtx->sz16b;
	}

	// Load Raw Info from TXT File
	snprintf(rawInfoFile, PATH_MAX_LEN, "%s/%s.txt", boardPath, rawFileName);
	fp = fopen(rawInfoFile, "rb");
	if (fp == NULL) {
		LOGOUT("fopen(%s) failed!\n", rawInfoFile);
		goto FAIL;
	}

	stat(rawInfoFile, &statBuf);
	src = (CVI_CHAR *) calloc(statBuf.st_size + 1, 1);
	if (src == NULL) {
		LOGOUT("src == NULL\n");
		goto FAIL;
	}
	fread(src, statBuf.st_size, 1, fp);
	fclose(fp);
	fp = NULL;

	value = get_str_value(src, "ISO");
	if (value != NULL) {
		pRawInfo->ISO = atoi(value);
		LOGOUT("ISO = %d\n", pRawInfo->ISO);
	}

	value = get_str_value(src, "Light Value");
	if (value != NULL) {
		pRawInfo->lightValue = atof(value);
		LOGOUT("Light value = %f\n", pRawInfo->lightValue);
	}

	value = get_str_value(src, "Color Temp.");
	if (value != NULL) {
		pRawInfo->colorTemp = atoi(value);
		LOGOUT("Color Temp. = %d\n", pRawInfo->colorTemp);
	}

	value = get_str_value(src, "ISP DGain");
	if (value != NULL) {
		pRawInfo->ispDGain = atoi(value);
		LOGOUT("ISP DGain = %d\n", pRawInfo->ispDGain);
	}

	value = get_str_value(src, "Exposure Time");
	if (value != NULL) {
		pRawInfo->longExposure = atoi(value);
		LOGOUT("Exposure Time = %d\n", pRawInfo->longExposure);
	}

	value = get_str_value(src, "Short Exposure");
	if (value != NULL) {
		pRawInfo->shortExposure = atoi(value);
		LOGOUT("Short Exposure = %d\n", pRawInfo->shortExposure);
	}

	value = get_str_value(src, "Exposure Ratio");
	if (value != NULL) {
		pRawInfo->exposureRatio = atoi(value);
		LOGOUT("Exposure Ratio = %d\n", pRawInfo->exposureRatio);
	}

	value = get_str_value(src, "Exposure AGain");
	if (value != NULL) {
		pRawInfo->exposureAGain = atoi(value);
		LOGOUT("Exposure AGain = %d\n", pRawInfo->exposureAGain);
	}

	value = get_str_value(src, "Exposure DGain");
	if (value != NULL) {
		pRawInfo->exposureDGain = atoi(value);
		LOGOUT("Exposure DGain = %d\n", pRawInfo->exposureDGain);
	}

	value = get_str_value(src, "reg_wbg_rgain");
	if (value != NULL) {
		pRawInfo->WB_RGain = atoi(value);
		LOGOUT("reg_wbg_rgain = %d\n", pRawInfo->WB_RGain);
	}

	value = get_str_value(src, "reg_wbg_bgain");
	if (value != NULL) {
		pRawInfo->WB_BGain = atoi(value);
		LOGOUT("reg_wbg_bgain = %d\n", pRawInfo->WB_BGain);
	}

	value = get_str_value(src, "reg_wbg_grgain");
	if (value != NULL) {
		pRawInfo->WB_GGain = atoi(value);
		LOGOUT("reg_wbg_ggain = %d\n", pRawInfo->WB_GGain);
	}

	value = get_str_value(src, "reg_ccm_00");
	if (value != NULL) {
		pRawInfo->CCM[0] = atoi(value);
	}
	value = get_str_value(src, "reg_ccm_01");
	if (value != NULL) {
		pRawInfo->CCM[1] = atoi(value);
	}
	value = get_str_value(src, "reg_ccm_02");
	if (value != NULL) {
		pRawInfo->CCM[2] = atoi(value);
	}
	value = get_str_value(src, "reg_ccm_10");
	if (value != NULL) {
		pRawInfo->CCM[3] = atoi(value);
	}
	value = get_str_value(src, "reg_ccm_11");
	if (value != NULL) {
		pRawInfo->CCM[4] = atoi(value);
	}
	value = get_str_value(src, "reg_ccm_12");
	if (value != NULL) {
		pRawInfo->CCM[5] = atoi(value);
	}
	value = get_str_value(src, "reg_ccm_20");
	if (value != NULL) {
		pRawInfo->CCM[6] = atoi(value);
	}
	value = get_str_value(src, "reg_ccm_21");
	if (value != NULL) {
		pRawInfo->CCM[7] = atoi(value);
	}
	value = get_str_value(src, "reg_ccm_22");
	if (value != NULL) {
		pRawInfo->CCM[8] = atoi(value);
		LOGOUT("reg_ccm = \t%d, %d, %d\n\t\t%d, %d, %d\n\t\t%d, %d, %d\n",
						pRawInfo->CCM[0], pRawInfo->CCM[1], pRawInfo->CCM[2],
						pRawInfo->CCM[3], pRawInfo->CCM[4], pRawInfo->CCM[5],
						pRawInfo->CCM[6], pRawInfo->CCM[7], pRawInfo->CCM[8]);
	}

	value = get_str_value(src, "reg_blc_offset_r");
	if (value != NULL) {
		pRawInfo->BLC_Offset[0] = atoi(value);
	}
	value = get_str_value(src, "reg_blc_offset_gr");
	if (value != NULL) {
		pRawInfo->BLC_Offset[1] = atoi(value);
	}
	value = get_str_value(src, "reg_blc_offset_gb");
	if (value != NULL) {
		pRawInfo->BLC_Offset[2] = atoi(value);
	}
	value = get_str_value(src, "reg_blc_offset_b");
	if (value != NULL) {
		pRawInfo->BLC_Offset[3] = atoi(value);
		LOGOUT("reg_blc_offset = %d, %d, %d, %d\n",
						pRawInfo->BLC_Offset[0], pRawInfo->BLC_Offset[1],
						pRawInfo->BLC_Offset[2], pRawInfo->BLC_Offset[3]);
	}

	value = get_str_value(src, "reg_blc_gain_r");
	if (value != NULL) {
		pRawInfo->BLC_Gain[0] = atoi(value);
	}
	value = get_str_value(src, "reg_blc_gain_gr");
	if (value != NULL) {
		pRawInfo->BLC_Gain[1] = atoi(value);
	}
	value = get_str_value(src, "reg_blc_gain_gb");
	if (value != NULL) {
		pRawInfo->BLC_Gain[2] = atoi(value);
	}
	value = get_str_value(src, "reg_blc_gain_b");
	if (value != NULL) {
		pRawInfo->BLC_Gain[3] = atoi(value);
		LOGOUT("reg_blc_gain = %d, %d, %d, %d\n",
						pRawInfo->BLC_Gain[0], pRawInfo->BLC_Gain[1],
						pRawInfo->BLC_Gain[2], pRawInfo->BLC_Gain[3]);
	}

	free(src);
	src = NULL;

	return CVI_SUCCESS;

FAIL:
	if (fp != NULL) {
		fclose(fp);
		fp = NULL;
	}
	if (src != NULL) {
		free(src);
		src = NULL;
	}

	return CVI_FAILURE;
}

// put one frame raw data into vbpool
static CVI_S32 set_1_frame_raw_data_into_vbpool(RAW_REPLAY_INFO *pRawInfo, CVI_S32 curFrame)
{
	if (curFrame < pRawInfo->numFrame) {
		memcpy(pRawReplayBoardCtx->pu8VirAddr[0], pRawReplayBoardCtx->le, pRawReplayBoardCtx->sz12b);

		if (pRawReplayBoardCtx->se) {
			memcpy(pRawReplayBoardCtx->pu8VirAddr[1], pRawReplayBoardCtx->se, pRawReplayBoardCtx->sz12b);
		}
	} else {
		LOGOUT("curFrame[%u] >= TotalFrame[%u]!\n", curFrame, pRawInfo->numFrame);
		return CVI_FAILURE;
	}
	return CVI_SUCCESS;
}

static CVI_VOID get_current_awb_info(ISP_MWB_ATTR_S *pstMwbAttr)
{
	CVI_S32 s32Ret = CVI_SUCCESS;
	ISP_WB_INFO_S stWBInfo;

	memset(&stWBInfo, 0, sizeof(ISP_WB_INFO_S));
	s32Ret = CVI_ISP_QueryWBInfo(pRawReplayBoardCtx->ViPipe, &stWBInfo);
	if (s32Ret != CVI_SUCCESS) {
		LOGOUT("Error: CVI_ISP_QueryWBInfo Failed!\n");
	}

	pstMwbAttr->u16Rgain = stWBInfo.u16Rgain;
	pstMwbAttr->u16Grgain = stWBInfo.u16Grgain;
	pstMwbAttr->u16Gbgain = stWBInfo.u16Gbgain;
	pstMwbAttr->u16Bgain = stWBInfo.u16Bgain;
}

static void update_awb_config(const ISP_MWB_ATTR_S *pstMwbAttr, ISP_OP_TYPE_E eType)
{
	CVI_S32 s32Ret = CVI_SUCCESS;
	ISP_WB_ATTR_S stWbAttr;

	memset(&stWbAttr, 0, sizeof(ISP_WB_ATTR_S));

	s32Ret = CVI_ISP_GetWBAttr(pRawReplayBoardCtx->ViPipe, &stWbAttr);
	ERROR_IF(s32Ret != CVI_SUCCESS);

	if (eType == OP_TYPE_MANUAL) {
		stWbAttr.enOpType = OP_TYPE_MANUAL;
		stWbAttr.stManual = *pstMwbAttr;
	} else {
		stWbAttr.enOpType = OP_TYPE_AUTO;
	}

	s32Ret = CVI_ISP_SetWBAttr(pRawReplayBoardCtx->ViPipe, &stWbAttr);
	ERROR_IF(s32Ret != CVI_SUCCESS);
}

static CVI_VOID get_current_ae_info(ISP_EXP_INFO_S *pstExpInfo)
{
	CVI_S32 s32Ret = CVI_SUCCESS;

	LOGOUT("get current ae info\n");

	s32Ret = CVI_ISP_QueryExposureInfo(pRawReplayBoardCtx->ViPipe, pstExpInfo);
	if (s32Ret != CVI_SUCCESS) {
		LOGOUT("Error: CVI_ISP_QueryExposureInfo Failed!\n");
	}
}

static void update_ae_config(const ISP_EXP_INFO_S *pstExpInfo, ISP_OP_TYPE_E eType)
{
	CVI_S32 s32Ret = CVI_SUCCESS;

	ISP_EXPOSURE_ATTR_S stAEAttr;
	ISP_WDR_EXPOSURE_ATTR_S stWdrExpAttr;

	memset(&stAEAttr, 0, sizeof(ISP_EXPOSURE_ATTR_S));
	memset(&stWdrExpAttr, 0, sizeof(ISP_WDR_EXPOSURE_ATTR_S));

	s32Ret = CVI_ISP_GetExposureAttr(pRawReplayBoardCtx->ViPipe, &stAEAttr);
	ERROR_IF(s32Ret != CVI_SUCCESS);

	s32Ret = CVI_ISP_GetWDRExposureAttr(pRawReplayBoardCtx->ViPipe, &stWdrExpAttr);
	ERROR_IF(s32Ret != CVI_SUCCESS);

	if (eType == OP_TYPE_MANUAL) {
		stAEAttr.enOpType = OP_TYPE_MANUAL;

		stAEAttr.stManual.enExpTimeOpType = OP_TYPE_MANUAL;
		stAEAttr.stManual.enAGainOpType = OP_TYPE_MANUAL;
		stAEAttr.stManual.enDGainOpType = OP_TYPE_MANUAL;
		stAEAttr.stManual.enISPDGainOpType = OP_TYPE_MANUAL;
		stAEAttr.stManual.enGainType = AE_TYPE_GAIN;

		stAEAttr.stManual.u32ExpTime = pstExpInfo->u32ExpTime;
		stAEAttr.stManual.u32AGain = pstExpInfo->u32AGain;
		stAEAttr.stManual.u32DGain = pstExpInfo->u32DGain;
		stAEAttr.stManual.u32ISPDGain = pstExpInfo->u32ISPDGain;

		if (pRawReplayBoardCtx->pRawHeader->numFrame == 1) {
			stWdrExpAttr.enExpRatioType = OP_TYPE_MANUAL;

			for (uint32_t i = 0; i < WDR_EXP_RATIO_NUM; i++) {
				stWdrExpAttr.au32ExpRatio[i] = pstExpInfo->u32WDRExpRatio;
			}
		}

		memcpy((CVI_U8 *)&stAEAttr.stAuto.au32Reserve[0],
			(CVI_U8 *)&pstExpInfo->fLightValue,
			sizeof(CVI_FLOAT));
	} else {
		stAEAttr.enOpType = OP_TYPE_AUTO;

		stAEAttr.stManual.enExpTimeOpType = OP_TYPE_AUTO;
		stAEAttr.stManual.enGainType = AE_TYPE_GAIN;
		stAEAttr.stManual.enISONumOpType = OP_TYPE_AUTO;

		stWdrExpAttr.enExpRatioType = OP_TYPE_AUTO;
	}

	s32Ret = CVI_ISP_SetExposureAttr(pRawReplayBoardCtx->ViPipe, &stAEAttr);
	ERROR_IF(s32Ret != CVI_SUCCESS);

	s32Ret = CVI_ISP_SetWDRExposureAttr(pRawReplayBoardCtx->ViPipe, &stWdrExpAttr);
	ERROR_IF(s32Ret != CVI_SUCCESS);

	if (eType == OP_TYPE_MANUAL)
		CVI_ISP_AESetRawReplayExposure(pRawReplayBoardCtx->ViPipe, pstExpInfo);
}

static CVI_VOID apply_raw_info(ISP_MWB_ATTR_S *pstMwbAttr, ISP_EXP_INFO_S *pstExpInfo, RAW_REPLAY_INFO *pRawInfo)
{
	pstMwbAttr->u16Rgain = pRawInfo->WB_RGain;
	pstMwbAttr->u16Grgain = pstMwbAttr->u16Gbgain = pRawInfo->WB_GGain;
	pstMwbAttr->u16Bgain = pRawInfo->WB_BGain;

	pstExpInfo->u32ShortExpTime = pRawInfo->shortExposure;
	pstExpInfo->u32ExpTime = pRawInfo->longExposure;
	pstExpInfo->u32AGain = pRawInfo->exposureAGain;
	pstExpInfo->u32DGain = pRawInfo->exposureDGain;
	pstExpInfo->u32ISPDGain = pRawInfo->ispDGain;

	pstExpInfo->u32ISO = pRawInfo->ISO;
	pstExpInfo->fLightValue = pRawInfo->lightValue;

	pstExpInfo->u32WDRExpRatio = pRawInfo->exposureRatio;
}

CVI_BOOL is_raw_replay_offline_ready(CVI_VOID)
{
	if (pRawReplayBoardCtx != NULL) {
		return pRawReplayBoardCtx->isRawReplayReady;
	} else {
		return CVI_FALSE;
	}
}

// Update Frame by RawInfo (Size\Addr\Format\...)
static CVI_VOID update_video_frame(VIDEO_FRAME_INFO_S *stVideoFrame, RAW_REPLAY_INFO *pRawInfo)
{
	//LOGOUT("wdrmode: %d, width: %d, height: %d\n", mode, pRawInfo->width, pRawInfo->height);

	stVideoFrame->stVFrame.u32Width = pRawInfo->width;
	stVideoFrame->stVFrame.u32Height = pRawInfo->height;

	stVideoFrame->stVFrame.s16OffsetLeft = stVideoFrame->stVFrame.s16OffsetTop =
		stVideoFrame->stVFrame.s16OffsetRight = stVideoFrame->stVFrame.s16OffsetBottom = 0;

	stVideoFrame->stVFrame.enBayerFormat = (BAYER_FORMAT_E) pRawInfo->bayerID;
	stVideoFrame->stVFrame.enPixelFormat = (PIXEL_FORMAT_E) 0;
	stVideoFrame->stVFrame.u64PhyAddr[0] = pRawReplayBoardCtx->u64PhyAddr[0];
	stVideoFrame->stVFrame.u64PhyAddr[1] = pRawReplayBoardCtx->u64PhyAddr[1];

	if (pRawInfo->enWDR) {
		stVideoFrame->stVFrame.enDynamicRange = DYNAMIC_RANGE_HDR10;
	} else {
		stVideoFrame->stVFrame.enDynamicRange = DYNAMIC_RANGE_SDR8;
	}
}

static CVI_VOID send_replay_frame_2_vi(CVI_U32 curFrame, ISP_MWB_ATTR_S *pstMwbAttr,
						ISP_EXP_INFO_S *pstExpInfo, VIDEO_FRAME_INFO_S *pstVideoFrame)
{
	CVI_S32 s32Ret = CVI_SUCCESS;
	VI_PIPE pipeId[] = {0};
	const VIDEO_FRAME_INFO_S *pstVideoFrameInfo[1];
	static CVI_U32 loopNum;

	pstVideoFrameInfo[0] = pstVideoFrame;

	if (!pRawReplayBoardCtx->pRawHeader->pixFormat) {
		apply_raw_info(pstMwbAttr, pstExpInfo, pRawReplayBoardCtx->pRawHeader);
		update_ae_config(pstExpInfo, OP_TYPE_MANUAL);
	}

	pstVideoFrame->stVFrame.u64PhyAddr[0] = pRawReplayBoardCtx->u64PhyAddr[0];
	pstVideoFrame->stVFrame.u64PhyAddr[1] = pRawReplayBoardCtx->u64PhyAddr[1];

	s32Ret = CVI_VI_SendPipeRaw(1, pipeId, pstVideoFrameInfo, 80);
	if (s32Ret != CVI_SUCCESS) {
		LOGOUT("Error: CVI_VI_SendPipeRaw Failed!\n");
	}

	//LOGOUT("raw replay: [%u] [%u] waiting ISP_VD_BE_END...\n", frameCnt++, curFrame);

	s32Ret = CVI_ISP_GetVDTimeOut(0, ISP_VD_BE_END, 500);
	if (s32Ret != CVI_SUCCESS) {
		LOGOUT("wait ISP_VD_BE_END timeout!\n");
	}

	if (curFrame == 0) {
		loopNum++;
	}

	if (isReset != 1 && offlineCtrlCmd.yuv_save_idx[curFrame] == 1) {
		s32Ret = isp_get_chn_frame(0, curFrame, loopNum);
	}
}

static CVI_VOID *raw_replay_offline_thread(CVI_VOID *arg)
{
	CVI_S32 retVal = CVI_SUCCESS;
	VIDEO_FRAME_INFO_S videoFrame;
	ISP_MWB_ATTR_S mwbAttr;
	ISP_EXP_INFO_S expInfo;
	VI_DEV_TIMING_ATTR_S timingAttr;
	RAW_REPLAY_INFO *pRawInfo = (RAW_REPLAY_INFO *)arg;
	struct timeval timeSend;
	CVI_U32 frameTime, frameRate;
	CVI_S32 curFrame = 0, step = 1;
	struct timeval timeStart;
	struct timeval timeEnd;

	// Get AE/AWB Info
	memset(&mwbAttr, 0, sizeof(ISP_MWB_ATTR_S));
	memset(&expInfo, 0, sizeof(ISP_EXP_INFO_S));
	get_current_awb_info(&mwbAttr);
	get_current_ae_info(&expInfo);
	LOGOUT("wbRGain:%d,wbGGain:%d,wbBGain:%d,exptime:%d,iso:%d,expratio:%d,LV:%f\n",
				pRawInfo->WB_RGain, pRawInfo->WB_GGain, pRawInfo->WB_BGain, pRawInfo->longExposure,
				pRawInfo->ISO, pRawInfo->exposureRatio, pRawInfo->lightValue);

	retVal = CVI_VI_GetDevTimingAttr(0, &timingAttr);
	if (retVal == CVI_SUCCESS) {
		pRawReplayBoardCtx->timingAttr.bEnable = timingAttr.bEnable;
		pRawReplayBoardCtx->timingAttr.s32FrmRate = timingAttr.s32FrmRate;
	}
	LOGOUT("\n\nstart raw replay, mode %d (0 manu, 1 auto), framerate %d...\n\n",
		pRawReplayBoardCtx->timingAttr.bEnable, pRawReplayBoardCtx->timingAttr.s32FrmRate);

	if (!pRawReplayBoardCtx->pRawHeader->pixFormat) {
		apply_raw_info(&mwbAttr, &expInfo, pRawReplayBoardCtx->pRawHeader);
		update_awb_config(&mwbAttr, OP_TYPE_MANUAL);
	}

	while (pRawReplayBoardCtx->bRawReplayThreadEnabled) {
		gettimeofday(&timeStart, NULL);
		if (!offlineCtrlCmd.raw_replay_start && access(START_PATH, F_OK) != 0) {
			LOGOUT("waiting for the raw replay start!\n");
			usleep(3 * 1000 * 1000);
			continue;
		}

		if (offlineCtrlCmd.raw_replay_stop) {
			offlineCtrlCmd.raw_replay_stop = 0;
			offlineCtrlCmd.raw_replay_start = 0;
			if (access(START_PATH, F_OK) == 0) {
				system(CMD_RM START_PATH);
			}
			LOGOUT("stop the raw replay run\n");
			continue;
		}

		if (offlineCtrlCmd.raw_replay_reset) {
			offlineCtrlCmd.raw_replay_reset = 0;
			curFrame = offlineCtrlCmd.raw_replay_start_idx;
			isReset = 1;
			LOGOUT("reset the raw replay run, cur frame: %d\n", curFrame);
		}

		if (isReset && curFrame > 3 + offlineCtrlCmd.raw_replay_start_idx) {
			isReset = 0;
			curFrame = offlineCtrlCmd.raw_replay_start_idx;
		}

		frameRate = pRawReplayBoardCtx->timingAttr.s32FrmRate;

		//Reload one Frame Data from Raw File
		pRawReplayBoardCtx->rawReplayStatus = RAW_REPLAY_RELOAD;

		load_one_frame_data_from_file(pRawReplayBoardCtx->rawFp,
						pRawReplayBoardCtx->pRawHeader, curFrame);
		set_1_frame_raw_data_into_vbpool(pRawReplayBoardCtx->pRawHeader, curFrame);

		// Update one Frame Data to VB
		pRawReplayBoardCtx->rawReplayStatus = RAW_REPLAY_UPDATE;
		update_video_frame(&videoFrame, pRawInfo);
		// check this !!!
		if (offlineCtrlCmd.raw_replay_run_mode == 0) {
			if (offlineCtrlCmd.raw_replay_reset) {
				videoFrame.stVFrame.u32TimeRef = (curFrame - offlineCtrlCmd.raw_replay_start_idx) + 2;
			} else {
				videoFrame.stVFrame.u32TimeRef = (curFrame - offlineCtrlCmd.raw_replay_start_idx) + 1;
			}
		} else {
			videoFrame.stVFrame.u32TimeRef = (curFrame - offlineCtrlCmd.raw_replay_start_idx) + 1;
		}
		pRawReplayBoardCtx->isRawReplayReady = CVI_TRUE;
		send_replay_frame_2_vi(curFrame, &mwbAttr, &expInfo, &videoFrame);
		pRawReplayBoardCtx->isRawReplayReady = CVI_FALSE;

		// Refresh one Frame per frameRate
		pRawReplayBoardCtx->rawReplayStatus = RAW_REPLAY_SLEEP;
		gettimeofday(&timeSend, NULL);

		UNUSED(frameRate);
		UNUSED(frameTime);

		// is stop wait
		if (offlineCtrlCmd.stop_wait_idx[curFrame]) {
			if (offlineCtrlCmd.raw_replay_wait_continue) {
				offlineCtrlCmd.raw_replay_wait_continue = 0;
			} else {
				continue;
			}
		}

		gettimeofday(&timeEnd, NULL);

		//LOGOUT(">> cur frame[%d], duration: %.2fs\n", curFrame, (timeEnd.tv_sec - timeStart.tv_sec)
		//				+ (timeEnd.tv_usec - timeStart.tv_usec) / (1.0 * 1000000));

		curFrame += step;

		if (curFrame > offlineCtrlCmd.raw_replay_end_idx) {
			if (offlineCtrlCmd.raw_replay_run_mode == 0) {
				curFrame = offlineCtrlCmd.raw_replay_end_idx - 1;
				step = -1;
			} else {
				curFrame = offlineCtrlCmd.raw_replay_start_idx;
				step = 1;
			}
		} else if (curFrame < offlineCtrlCmd.raw_replay_start_idx) {
			if (offlineCtrlCmd.raw_replay_run_mode == 0) {
				curFrame = offlineCtrlCmd.raw_replay_start_idx + 1;
				step = 1;
			} else {
				curFrame = offlineCtrlCmd.raw_replay_start_idx;
				step = 1;
			}
		}
	}
	LOGOUT("/*** raw replay therad end ***/\n");
	return NULL;
}

static CVI_S32 isp_get_chn_frame(CVI_U8 chn, CVI_U32 curFrame, CVI_U32 loopNum)
{
	CVI_S32 s32Ret = CVI_SUCCESS;
	VIDEO_FRAME_INFO_S stVideoFrame;

	memset(&stVideoFrame, 0, sizeof(stVideoFrame));

	s32Ret = CVI_VI_GetChnFrame(0, chn, &stVideoFrame, 3000);
	if (s32Ret == CVI_SUCCESS) {
		CVI_CHAR imgName[128] = {0, };
		struct timeval tv;

		gettimeofday(&tv, NULL);

		// read the save dir
		CVI_CHAR yuvSaveDir[64] = {0};

		if (access(YUV_DIR, F_OK) == 0) {
			FILE *fd = fopen(YUV_DIR, "r");
			if (fd != NULL) {
				fscanf(fd, "%s", yuvSaveDir);
				fclose(fd);
			}
		} else {
			snprintf(yuvSaveDir, 64, "%s", "yuv");
		}

		if (access(yuvSaveDir, F_OK) != 0) {
			CVI_CHAR cmd[128] = {0};

			snprintf(cmd, 128, "mkdir %s", yuvSaveDir);
			system(cmd);
		}

		snprintf(imgName, sizeof(imgName), "%s/frame_%u_%u_%ld_%ld.yuv",
				yuvSaveDir,
				curFrame, loopNum,
				(long int)tv.tv_sec,
				(long int)tv.tv_usec);

		save_yuv2file(imgName, &stVideoFrame);

		if (CVI_VI_ReleaseChnFrame(0, chn, &stVideoFrame) != 0)
			LOGOUT("CVI_VI_ReleaseChnFrame NG\n");

		return s32Ret;
	}

	return s32Ret;
}

static CVI_S32 save_yuv2file(const CVI_CHAR *filename, VIDEO_FRAME_INFO_S *pstVideoFrame)
{
	CVI_S32 ret = 0;

	UNUSED(filename);
	UNUSED(pstVideoFrame);

	return ret;
}

#if defined(__GNUC__) && defined(__riscv)
#pragma GCC diagnostic pop
#endif
