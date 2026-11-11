#include <sys/stat.h>
#include "stdlib.h"
#include "cvi_bin.h"
#include "cvi_vi.h"
#include <cvi_comm_sys.h>
#include <cvi_comm_vi.h>
#include "isp_bin.h"
#include "vpss_bin.h"
#include "md5.h"

#define MAGIC_NUMBER 0x1835 /*the macro is used as magic number and can't be modified!*/

//following info is V1.0 and V1.1 bin header field. difference of V1.0 and V1.1 is end of  V1.1's file that
//contains the whole file PQbin's md5 value.

/***The following macro comes from isp_bin.c***/
//CVI_BIN_EXTRA_S.Desc[624-1023] 400 bytes
//[pqbin md5 50] + [reserved 50]
//[tool version 40] + [isp commitId 10] + [sensorNum 9] + [sensorName1 27] + [sensorName2 27]
//[sensorName3 27]  + [sensorName4 27] + [sensorName5 27]  + [sensorName6 27]  + [sensorName7 27]  + [sensorName8 27]
//[isp branch 20] + [version 4] + [generate mode - A:auto M:Manual 1]

#define PQBIN_VERSION_CHECK "V2.0"	// The lowest version used for verification
									// v1.3 newly added index of pqbin, v1.4 Latest modify, v2.0 2D by-ISO LUT layout transposed ([LEN][16] -> [16][LEN])
#define DESC_SIZE 624
#define BIN_MD5_SIZE 50
#define PQBIN_RESERVE_SIZE 50
#define TOOLVERSION_SIZE 40
#define BIN_COMMIT_SIZE 10
#define SENSORNUM_SIZE 9
#define SENSORNAME_SIZE 27
#define BIN_GERRIT_SIZE 20
#define PQBINVERSION_SIZE 4
#define PQBINCREATE_MODE_SIZE 1
#define SUPPORT_VI_MAX_PIPE_NUM 8
/****************************************************************************/
struct BIN_BUF_INFO {
	CVI_U32 u32BlkSize[CVI_BIN_ID_MAX];
	CVI_U32 u32BinParaSize;
	CVI_U32 u32IndexParaSize;
	CVI_U32 u32ParaTotalSize;
	CVI_U32 u32SensorNumber;
	CVI_CHAR achBinVersion[PQBINVERSION_SIZE + 1];
	CVI_CHAR achBinMode[PQBINCREATE_MODE_SIZE + 1];
	CVI_CHAR achBinMD5Code[BIN_MD5_SIZE + 1];
	CVI_CHAR achTotalParaMD5Value[MD5_STRING_LEN];
};

enum INFO_MODE {
	BLOCK_SIZE_ERR,
	PARSE_SUCCESS_FROM_BIN_INDEX,
	IMPORT_FAIL
};

static char userBinName[WDR_MODE_MAX][BIN_FILE_LENGTH] = {
	"/mnt/cfg/param/cvi_sdr_bin", "/mnt/cfg/param/cvi_sdr_bin",
	"/mnt/cfg/param/cvi_sdr_bin", "/mnt/cfg/param/cvi_wdr_bin",
	"/mnt/cfg/param/cvi_wdr_bin", "/mnt/cfg/param/cvi_wdr_bin",
	"/mnt/cfg/param/cvi_wdr_bin", "/mnt/cfg/param/cvi_wdr_bin",
	"/mnt/cfg/param/cvi_wdr_bin", "/mnt/cfg/param/cvi_wdr_bin",
	"/mnt/cfg/param/cvi_wdr_bin", "/mnt/cfg/param/cvi_wdr_bin" };

static const CVI_CHAR *pchModuleName[] = {
	"Header",
	"Sensor_0",
	"Sensor_1",
	"Sensor_2",
	"Sensor_3",
	"Vpss",
	"VDec",
	"Venc",
	"Vo",
	"ALL" };

static pfn_cvi_bin_getbinsize getBinSizeFunc[CVI_BIN_ID_MAX] = {
	header_bin_getBinSize, /*CVI_BIN_ID_HEADER*/
	isp_bin_getBinSize, /*CVI_BIN_ID_ISP0*/
	isp_bin_getBinSize, /*CVI_BIN_ID_ISP1*/
	isp_bin_getBinSize, /*CVI_BIN_ID_ISP2*/
	isp_bin_getBinSize, /*CVI_BIN_ID_ISP3*/
	vpss_bin_getbinsize,	/*CVI_BIN_ID_VPSS*/
	NULL, /*CVI_BIN_ID_VDEC*/
	NULL, /*CVI_BIN_ID_VENC*/
	NULL, /*CVI_BIN_ID_VO*/
};
static pfn_cvi_bin_getparamfrombin getParamFromBinFunc[CVI_BIN_ID_MAX] = {
	header_bin_getBinParam, /*CVI_BIN_ID_HEADER*/
	isp_bin_getBinParam, /*CVI_BIN_ID_ISP0*/
	isp_bin_getBinParam, /*CVI_BIN_ID_ISP1*/
	isp_bin_getBinParam, /*CVI_BIN_ID_ISP2*/
	isp_bin_getBinParam, /*CVI_BIN_ID_ISP3*/
	vpss_bin_getparamfrombin, /*CVI_BIN_ID_VPSS*/
	NULL, /*CVI_BIN_ID_VDEC*/
	NULL, /*CVI_BIN_ID_VENC*/
	NULL, /*CVI_BIN_ID_VO*/
};
static pfn_cvi_bin_setparamtobuf setParamToBufFunc[CVI_BIN_ID_MAX] = {
	header_bin_setBinParambuf, /*CVI_BIN_ID_HEADER*/
	isp_bin_setBinParambuf, /*CVI_BIN_ID_ISP0*/
	isp_bin_setBinParambuf, /*CVI_BIN_ID_ISP1*/
	isp_bin_setBinParambuf, /*CVI_BIN_ID_ISP2*/
	isp_bin_setBinParambuf, /*CVI_BIN_ID_ISP3*/
	vpss_bin_setparamtobuf,	/*CVI_BIN_ID_VPSS*/
	NULL, /*CVI_BIN_ID_VDEC*/
	NULL, /*CVI_BIN_ID_VENC*/
	NULL, /*CVI_BIN_ID_VO*/
};

static pfn_cvi_bin_getparamfromindexbin getParamFromIndexBinFunc[CVI_BIN_ID_MAX] = {
	NULL, /*CVI_INDEX_BIN_ID_HEADER*/
	isp_bin_getparamfromindexbin,  /*CVI_BIN_ID_ISP0*/
	isp_bin_getparamfromindexbin,  /*CVI_BIN_ID_ISP1*/
	isp_bin_getparamfromindexbin,  /*CVI_BIN_ID_ISP2*/
	isp_bin_getparamfromindexbin,  /*CVI_BIN_ID_ISP3*/
	vpss_bin_getparamfromindexbin, /*CVI_BIN_ID_VPSS*/
	NULL, /*CVI_BIN_ID_VDEC*/
	NULL, /*CVI_BIN_ID_VENC*/
	NULL,   /*CVI_BIN_ID_VO*/
};

/* Static function */
static CVI_BOOL is_isp_id(enum CVI_BIN_SECTION_ID id)
{
	if ((id <= CVI_BIN_ID_ISP3) && (id >= CVI_BIN_ID_ISP0)) {
		return CVI_TRUE;
	}

	return CVI_FALSE;
}

static CVI_BOOL is_register_id(enum CVI_BIN_SECTION_ID id)
{
	// check section range
	if (id < CVI_BIN_ID_MIN || id >= CVI_BIN_ID_MAX) {
		return CVI_FALSE;
	}

	// check register func
	if (getBinSizeFunc[id] == NULL || getParamFromBinFunc[id] == NULL || setParamToBufFunc[id] == NULL) {
		return CVI_FALSE;
	}

	// check isp dev is alive
	if (is_isp_id(id)) {
		if (CVI_VI_QueryDevStatus(id - CVI_BIN_ID_ISP0) != CVI_SUCCESS) {
			return CVI_FALSE;
		}
	}

	return CVI_TRUE;
}

static CVI_BOOL is_target_id(enum CVI_BIN_SECTION_ID src_id, enum CVI_BIN_SECTION_ID dst_id)
{
	if (src_id != CVI_BIN_ID_MIN && (src_id != dst_id) && (dst_id != CVI_BIN_ID_MAX)) {
		return CVI_FALSE;
	}

	return CVI_TRUE;
}

static CVI_BOOL is_bin_new_version(CVI_CHAR *pchVersion)
{
	if (strncmp(pchVersion, PQBIN_VERSION_CHECK, strlen(PQBIN_VERSION_CHECK)) < 0) {
		return CVI_FALSE;
	}

	return CVI_TRUE;
}

static CVI_S32 get_bin_info_from_buf(CVI_U8 *buf, struct BIN_BUF_INFO *pstBufInfo, CVI_U32 u32DataLen)
{
	CVI_S32 ret = CVI_SUCCESS;
	CVI_BIN_HEADER *pstHeader = (CVI_BIN_HEADER *)buf;
	CVI_BIN_INDEX_HEADER *pstIdxHeader = NULL;
	CVI_CHAR *pchDesc = (CVI_CHAR *)pstHeader->extraInfo.Desc;
	CVI_U32 u32BinSize = 0;
	CVI_U32 u32IndexSize = 0;
	CVI_CHAR achSensorNum[SENSORNUM_SIZE] = { 0 };

	/*get sensor number, version and mode from buffer.*/
	pchDesc += DESC_SIZE;
	strncpy(pstBufInfo->achBinMD5Code, pchDesc, BIN_MD5_SIZE);
	pchDesc += BIN_MD5_SIZE;
	pchDesc += PQBIN_RESERVE_SIZE;
	pchDesc += TOOLVERSION_SIZE;
	pchDesc += BIN_COMMIT_SIZE;
	snprintf(achSensorNum, sizeof(achSensorNum), "%s", pchDesc);
	pstBufInfo->u32SensorNumber = (CVI_U32)atoi(achSensorNum);
	pchDesc += SENSORNUM_SIZE;
	pchDesc += SENSORNAME_SIZE * SUPPORT_VI_MAX_PIPE_NUM;
	pchDesc += BIN_GERRIT_SIZE;
	strncpy(pstBufInfo->achBinVersion, pchDesc, PQBINVERSION_SIZE);
	pchDesc += PQBINVERSION_SIZE;
	strncpy(pstBufInfo->achBinMode, pchDesc, PQBINCREATE_MODE_SIZE);
	// md5 value
	snprintf(pstBufInfo->achTotalParaMD5Value, MD5_STRING_LEN, "%s",
				(CVI_CHAR *)(buf + u32DataLen - MD5_STRING_LEN));
	/*get bin size total size.*/
	for (CVI_U32 idx = CVI_BIN_ID_MIN; idx < CVI_BIN_ID_MAX; idx++) {
		if (getBinSizeFunc[idx] != NULL) {
			pstBufInfo->u32BlkSize[idx] = pstHeader->size[idx];
			u32BinSize += pstHeader->size[idx];
		}
	}

	/*get index size total size.*/
	if (is_bin_new_version(pstBufInfo->achBinVersion)) {
		pstIdxHeader = (CVI_BIN_INDEX_HEADER *)(buf + u32BinSize);
		u32IndexSize = pstIdxHeader->size[0];
	}

	/*set bufinfo struct.*/
	pstBufInfo->u32BinParaSize = u32BinSize;
	pstBufInfo->u32IndexParaSize = u32IndexSize;
	pstBufInfo->u32ParaTotalSize = u32BinSize + u32IndexSize;
	pstBufInfo->u32ParaTotalSize += MD5_STRING_LEN;

	return ret;
}

static CVI_S32 is_bin_file_valid(CVI_U8 *buf, CVI_U32 u32DataLen)
{
	CVI_U8 au8Md5Value[MD5_STRING_LEN] = { 0 };
	CVI_BIN_HEADER *pstHeader = (CVI_BIN_HEADER *)buf;
	struct BIN_BUF_INFO stBufInfo = { 0 };

	if (pstHeader->chipId != MAGIC_NUMBER) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "PQbin file isn't valid!\n");
		return CVI_BIN_FILE_ERROR;
	}

	/*Get PQbin information from buf.*/
	get_bin_info_from_buf(buf, &stBufInfo, u32DataLen);

	/*calcute md5 of buf.*/
	if (is_bin_new_version(stBufInfo.achBinVersion)) {
		calcute_md5_value(buf, u32DataLen - MD5_STRING_LEN, au8Md5Value);
		if (strncmp((char *)au8Md5Value, (char *)stBufInfo.achTotalParaMD5Value,
			MD5_STRING_LEN) != 0) {
			CVI_TRACE_SYS(CVI_DBG_ERR, "Data of PQbin file isn't normal!\n");
			return CVI_BIN_DATA_ERR;
		}
	} else {
		CVI_TRACE_SYS(CVI_DBG_ERR,
			"The version of bin file is %s, cannot meet the minimum version %s!\n",
			stBufInfo.achBinVersion, PQBIN_VERSION_CHECK);
		return CVI_BIN_FILE_ERROR;
	}

	return CVI_SUCCESS;
}

static CVI_S32 set_bin_name(WDR_MODE_E wdrMode, const CVI_CHAR *binName)
{
	if (binName == NULL) {
		CVI_TRACE_SYS(CVI_DBG_WARN, "binName is NULL\n");
		return CVI_FAILURE;
	}

	CVI_U32 len = (CVI_U32)strlen(binName);

	if (len >= BIN_FILE_LENGTH) {
		CVI_TRACE_SYS(CVI_DBG_WARN, "Set bin name failed, strlen(%u) >= %d!\n", len, BIN_FILE_LENGTH);
		return CVI_FAILURE;
	}

	strncpy(userBinName[wdrMode], binName, BIN_FILE_LENGTH);

	return CVI_SUCCESS;
}

static CVI_S32 get_bin_name(CVI_CHAR *binName)
{
	if (binName == NULL) {
		CVI_TRACE_SYS(CVI_DBG_WARN, "binName is NULL\n");
		return CVI_FAILURE;
	}

	VI_DEV_ATTR_S pstDevAttr;
	WDR_MODE_E wdrMode;

	// TODO: check pipe
	if (CVI_VI_GetDevAttr(0, &pstDevAttr) != CVI_SUCCESS) {
		CVI_TRACE_SYS(CVI_DBG_WARN, "CVI_VI_GetDevAttr get pipe 0 attribute fail, get bin name fail!\n");
		return CVI_FAILURE;
	}
	wdrMode = pstDevAttr.stWDRAttr.enWDRMode;

	sprintf(binName, "%s", userBinName[wdrMode]);

	return CVI_SUCCESS;
}

static CVI_S32 get_param_from_indexbin_ex(enum CVI_BIN_SECTION_ID id, CVI_U8 *buf, CVI_U32 binSize)
{
	CVI_S32 ret = CVI_SUCCESS;
	CVI_U32 indexOffset = 0;

	// check id
	if (id == CVI_BIN_ID_HEADER) {
		return CVI_SUCCESS;
	} else if (id < CVI_BIN_ID_MIN || id >= CVI_BIN_ID_MAX) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "Invalid id(%d)\n", id);
		return CVI_BIN_ID_ERROR;
	} else if (getParamFromIndexBinFunc[id] == NULL) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "get index callback isn't registered!");
		return CVI_BIN_NULL_POINT;
	}

	// check buf
	if (buf == NULL) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "input buffer pointer is null!");
		return CVI_BIN_NULL_POINT;
	}

	/*get addr of bin header*/
	CVI_BIN_HEADER *header = (CVI_BIN_HEADER *)buf;

	for (CVI_U32 idx = CVI_BIN_ID_MIN; idx < CVI_BIN_ID_MAX; idx++) {
		indexOffset += header->size[idx];
	}

	/*load bin para to struct by index*/
	ret = getParamFromIndexBinFunc[id](buf, id, binSize, indexOffset);

	return ret;
}

static CVI_S32 write_md5_to_buf(CVI_U8 *buf, CVI_U32 u32BufSize)
{
	CVI_S32 ret = CVI_SUCCESS;
	CVI_U8 au8Md5Value[MD5_STRING_LEN] = { 0 };
	CVI_U32 u32ValidDataLen = u32BufSize - MD5_STRING_LEN;

	calcute_md5_value(buf, u32ValidDataLen, au8Md5Value);
	memcpy(buf + u32ValidDataLen, au8Md5Value, MD5_STRING_LEN);

	return ret;
}

static enum CVI_BIN_SECTION_ID get_existing_bin_id(enum CVI_BIN_SECTION_ID idx, CVI_BIN_HEADER *pstHeader)
{
	if (!is_isp_id(idx)) {
		return idx;
	}

	if (pstHeader->size[idx] == 0) {
		for (CVI_U32 id = CVI_BIN_ID_ISP0; id <= CVI_BIN_ID_ISP3; id++) {
			if (pstHeader->size[id] != 0) {
				return id;
			}
		}
	}

	return idx;
}

static CVI_S32 reset_bin_id_size(enum CVI_BIN_SECTION_ID src_id, enum CVI_BIN_SECTION_ID dst_id, const CVI_U8 *buf)
{
	CVI_BIN_HEADER *pstHeader = (CVI_BIN_HEADER *)buf;
	CVI_U8 *addr = (CVI_U8 *)buf;
	CVI_BIN_INDEX_HEADER *pheader_index = NULL;

	pstHeader->size[dst_id] = pstHeader->size[src_id];
	pstHeader->size[src_id] = 0;

	for (CVI_U32 idx = CVI_BIN_ID_MIN; idx < CVI_BIN_ID_MAX; idx++) {
		addr += pstHeader->size[idx];
	}
	pheader_index = (CVI_BIN_INDEX_HEADER *)(addr);
	pheader_index->size[dst_id] = pheader_index->size[src_id];
	pheader_index->size[src_id] = 0;

	CVI_U32 offsetData = pstHeader->size[CVI_BIN_ID_HEADER];

	for (CVI_U32 idx = CVI_BIN_ID_ISP0; idx < CVI_BIN_ID_MAX; idx++) {
		pheader_index->offsetData[idx] = offsetData;
		offsetData += pheader_index->size[idx];
	}

	return CVI_SUCCESS;
}

static CVI_S32 restore_bin_id_size(enum CVI_BIN_SECTION_ID src_id, enum CVI_BIN_SECTION_ID dst_id,
	const CVI_U8 *buf)
{
	CVI_BIN_HEADER *pstHeader = (CVI_BIN_HEADER *)buf;
	CVI_U8 *addr = (CVI_U8 *)buf;
	CVI_BIN_INDEX_HEADER *pheader_index = NULL;

	pstHeader->size[src_id] = pstHeader->size[dst_id];
	pstHeader->size[dst_id] = 0;

	for (CVI_U32 idx = CVI_BIN_ID_MIN; idx < CVI_BIN_ID_MAX; idx++) {
		addr += pstHeader->size[idx];
	}
	pheader_index = (CVI_BIN_INDEX_HEADER *)(addr);
	pheader_index->size[src_id] = pheader_index->size[dst_id];
	pheader_index->size[dst_id] = 0;

	CVI_U32 offsetData = pstHeader->size[CVI_BIN_ID_HEADER];

	for (CVI_U32 idx = CVI_BIN_ID_ISP0; idx < CVI_BIN_ID_MAX; idx++) {
		pheader_index->offsetData[idx] = offsetData;
		offsetData += pheader_index->size[idx];
	}

	return CVI_SUCCESS;
}

static CVI_S32 import_bin_header_data(enum CVI_BIN_SECTION_ID id, CVI_U8 *buf)
{
	CVI_TRACE_SYS(CVI_DBG_WARN, "import %s data, block_id: %d\n", pchModuleName[id], id);
	CVI_S32 ret;

	if (id != CVI_BIN_ID_HEADER || getParamFromBinFunc[id] == NULL) {
		return CVI_BIN_ID_ERROR;
	}

	CVI_BIN_HEADER *pstHeader = (CVI_BIN_HEADER *)buf;

	if (pstHeader->size[id] != 0) {
		ret = getParamFromBinFunc[id](id, buf, pstHeader->size[id]);
		if (ret != CVI_SUCCESS) {
			CVI_TRACE_SYS(CVI_DBG_WARN, "(ID:%d)%s get bin fail!\n", id, pchModuleName[id]);
		} else {
			CVI_TRACE_SYS(CVI_DBG_WARN, "(ID:%d)%s get bin success!\n", id, pchModuleName[id]);
			// show the  header size
			printf("Header block size: \n");
			for (CVI_U32 idx = 0; idx < CVI_BIN_ID_MAX; ++idx) {
				printf("(ID:%d)%s: %u; ", idx, pchModuleName[idx], pstHeader->size[idx]);
				if (idx == CVI_BIN_ID_MAX - 1) {
					printf("\n");
				}
			}
		}
	} else {
		CVI_TRACE_SYS(CVI_DBG_WARN, "(ID:%d)%s get bin fail! Try to get index bin!\n", id, pchModuleName[id]);
		ret = CVI_BIN_MODULE_IS_EMPTY_ERROR;
	}

	return ret;
}

static CVI_S32 import_bin_isp_data(enum CVI_BIN_SECTION_ID id, CVI_U8 *buf)
{
	CVI_TRACE_SYS(CVI_DBG_WARN, "import %s data, block id: %d\n", pchModuleName[id], id);
	CVI_S32 ret;

	if (!is_isp_id(id) || getParamFromBinFunc[id] == NULL) {
		return CVI_BIN_ID_ERROR;
	}

	CVI_U32 src_id = 0;
	CVI_BIN_HEADER *pstHeader = (CVI_BIN_HEADER *)buf;
	CVI_BOOL bReuseBin = CVI_FALSE;

	src_id = get_existing_bin_id(id, pstHeader);

	if (id != src_id) {
		reset_bin_id_size(src_id, id, buf);
		bReuseBin = CVI_TRUE;
		CVI_TRACE_SYS(CVI_DBG_WARN, "%s use %s bin data!\n",
				pchModuleName[id],
				pchModuleName[src_id]);
	}

	if (pstHeader->size[id] != 0) {
		ret = getParamFromBinFunc[id](id, buf, pstHeader->size[id]);
		if (ret != CVI_SUCCESS) {
			CVI_TRACE_SYS(CVI_DBG_WARN, "(ID:%d)%s get bin fail! Try to get index bin!\n", id, pchModuleName[id]);
			ret = get_param_from_indexbin_ex(id, buf, pstHeader->size[id]);
			if (ret != CVI_SUCCESS) {
				CVI_TRACE_SYS(CVI_DBG_WARN, "(ID:%d)%s get index bin fail!\n", id, pchModuleName[id]);
			} else {
				CVI_TRACE_SYS(CVI_DBG_WARN, "(ID:%d)%s get index bin success!\n", id, pchModuleName[id]);
			}
		} else {
			CVI_TRACE_SYS(CVI_DBG_WARN, "(ID:%d)%s get bin success!\n", id, pchModuleName[id]);
		}
	} else {
		CVI_TRACE_SYS(CVI_DBG_WARN, "(ID:%d)%s's data in PQbin file is empty!\n", id, pchModuleName[id]);
		ret = CVI_BIN_MODULE_IS_EMPTY_ERROR;
	}

	if (bReuseBin) {
		restore_bin_id_size(src_id, id, buf);
	}

	return ret;
}

static CVI_S32 import_bin_VpssVoVed_data(enum CVI_BIN_SECTION_ID id, CVI_U8 *buf)
{
	CVI_TRACE_SYS(CVI_DBG_WARN, "import %s data, block id: %d\n", pchModuleName[id], id);
	CVI_S32 ret;

	if (id >= CVI_BIN_ID_MAX || id <= CVI_BIN_ID_ISP3 || getParamFromBinFunc[id] == NULL) {
		return CVI_BIN_ID_ERROR;
	}

	CVI_BIN_HEADER *pstHeader = (CVI_BIN_HEADER *)buf;
	CVI_U8 *addr = buf;

	for (CVI_U32 idx = CVI_BIN_ID_MIN; idx < id; ++idx) {
		addr += pstHeader->size[idx];
	}

	if (pstHeader->size[id] != 0) {
		ret = getParamFromBinFunc[id](id, addr, pstHeader->size[id]);
		if (ret != CVI_SUCCESS) {
			CVI_TRACE_SYS(CVI_DBG_WARN, "(ID:%d)%s get bin fail! Try to get index bin!\n", id, pchModuleName[id]);
			ret = get_param_from_indexbin_ex(id, buf, pstHeader->size[id]);
			if (ret != CVI_SUCCESS) {
				CVI_TRACE_SYS(CVI_DBG_WARN, "(ID:%d)%s get index bin fail!\n", id, pchModuleName[id]);
			} else {
				CVI_TRACE_SYS(CVI_DBG_WARN, "(ID:%d)%s get index bin success!\n", id, pchModuleName[id]);
			}
		} else {
			CVI_TRACE_SYS(CVI_DBG_WARN, "(ID:%d)%s get bin success!\n", id, pchModuleName[id]);
		}
	} else {
		CVI_TRACE_SYS(CVI_DBG_WARN, "(ID:%d)%s's data in PQbin file is empty!\n", id, pchModuleName[id]);
		ret = CVI_BIN_MODULE_IS_EMPTY_ERROR;
	}

	return ret;
}

static CVI_S32 cvi_bin_import_bin_data(enum CVI_BIN_SECTION_ID id, CVI_U8 *buf, CVI_U32 u32DataLength)
{
	CVI_TRACE_SYS(CVI_DBG_WARN, "Top Level: import %s data, block id: %d\n", pchModuleName[id], id);
	CVI_S32 ret = CVI_SUCCESS;
	CVI_S32 tmp_ret = CVI_FAILURE;

	if (buf == NULL) {
		return CVI_BIN_NULL_POINT;
	}

	if (u32DataLength == 0) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "input length of buffer can't be 0!\n");
		return CVI_BIN_SIZE_ERR;
	}

	ret = is_bin_file_valid(buf, u32DataLength);
	if (ret != CVI_SUCCESS) {
		return ret;
	}

	// CVI_BIN_ID_MAX is allowed for importing all bin data
	if (id < CVI_BIN_ID_MIN || id > CVI_BIN_ID_MAX) {
		CVI_TRACE_SYS(CVI_DBG_WARN, "Invalid id(%d)\n", id);
		return CVI_BIN_ID_ERROR;
	}
	// for vpss
	set_loadbin_state(CVI_FALSE);

	for (CVI_U32 idx = CVI_BIN_ID_MIN; idx <= id; idx++) {
		if (!is_target_id(idx, id) || !is_register_id(idx)) {
			continue;
		}
		if (idx == CVI_BIN_ID_HEADER) {
			tmp_ret = import_bin_header_data(idx, buf);
		} else if (is_isp_id(idx)) {
			tmp_ret = import_bin_isp_data(idx, buf);
		} else {
			tmp_ret = import_bin_VpssVoVed_data(idx, buf);
		}

		// CVI_BIN_ID_ALL: just import one ok, it succeeds!
		if (tmp_ret == CVI_SUCCESS) {
			ret = tmp_ret;
		}
	}

	return ret;
}

static CVI_S32 cvi_bin_export_bin_data(enum CVI_BIN_SECTION_ID id, CVI_U8 *pu8Buffer, CVI_U32 u32DataLength)
{
	if (pu8Buffer == NULL) {
		return CVI_BIN_NULL_POINT;
	}

	if (u32DataLength <= 0) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "Data of PQbin file isn't normal!\n");
		return CVI_BIN_DATA_ERR;
	}

	// CVI_BIN_ID_MAX is allowed for exporting all bin data
	if (id < CVI_BIN_ID_MIN || id > CVI_BIN_ID_MAX) {
		CVI_TRACE_SYS(CVI_DBG_WARN, "Invalid id(%d)\n", id);
		return CVI_BIN_ID_ERROR;
	}

	CVI_S32 ret = CVI_SUCCESS;
	CVI_BIN_HEADER *pstHeader = (CVI_BIN_HEADER *)pu8Buffer;
	CVI_BIN_INDEX_HEADER idxHeader = { 0 };
	CVI_U8 *pu8BufStartAddr = pu8Buffer;
	CVI_S32 u32CheckBufSize = u32DataLength;

	pstHeader->chipId = MAGIC_NUMBER;

	if (cvi_bin_getIndexInitHeader(&idxHeader) != CVI_SUCCESS) {
		return CVI_BIN_INDEX_HEADER_INIT_ERROR;
	}

	for (CVI_U32 idx = CVI_BIN_ID_MIN; idx <= id; idx++) {
		if (!is_target_id(idx, id) || !is_register_id(idx)) {
			continue;
		}
		getBinSizeFunc[idx](idx, (CVI_U32 *)&(pstHeader->size[idx]));

		if (idx != 0) {
			idxHeader.size[idx] = pstHeader->size[idx];
		}
		u32CheckBufSize -= pstHeader->size[idx];

		if (u32CheckBufSize <= 0) break;
	}

	if (u32CheckBufSize <= 0) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "no more buffer space for PQbin!\n");
		return CVI_BIN_SAPCE_ERR;
	}

	if (cvi_bin_computeIndexHeaderOffset(&idxHeader, sizeof(CVI_BIN_HEADER)) != CVI_SUCCESS) {
		return CVI_BIN_INDEX_HEADER_INIT_ERROR;
	}

	/*get bin param to buf*/
	for (CVI_U32 idx = CVI_BIN_ID_MIN; idx <= id; idx++) {
		if (!is_target_id(idx, id) || !is_register_id(idx)) {
			continue;
		}
		ret = setParamToBufFunc[idx](idx, pu8Buffer);
		pu8Buffer += pstHeader->size[idx];
	}

	Entry *entrys = (Entry *)malloc(idxHeader.size[0] - sizeof(CVI_BIN_INDEX_HEADER));

	ret = cvi_bin_getIndexTable(entrys);

	/*get bin index to buf*/
	u32CheckBufSize -= idxHeader.size[0];

	if (u32CheckBufSize <= 0) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "no more buffer space for PQbin!\n");
		return CVI_BIN_SAPCE_ERR;
	}

	memcpy(pu8Buffer, &idxHeader, sizeof(CVI_BIN_INDEX_HEADER));
	pu8Buffer += sizeof(CVI_BIN_INDEX_HEADER);
	memcpy(pu8Buffer, entrys, idxHeader.size[0] - sizeof(CVI_BIN_INDEX_HEADER));

	/*remove md5 length.*/
	u32CheckBufSize -= MD5_STRING_LEN;

	if (u32CheckBufSize < 0) {
		CVI_TRACE_SYS(CVI_DBG_ERR, "no more buffer space for PQbin!\n");
		return CVI_BIN_SAPCE_ERR;
	}

	write_md5_to_buf(pu8BufStartAddr, u32DataLength);

	free(entrys);

	return ret;
}

static CVI_U32 cvi_bin_get_bin_len(enum CVI_BIN_SECTION_ID id)
{
	// id == CVI_BIN_ID_MAX allowed for getting all bin len
	if (id < CVI_BIN_ID_MIN || id > CVI_BIN_ID_MAX) {
		return 0;
	}

	CVI_BIN_HEADER stHeader = { 0 };
	CVI_BIN_INDEX_HEADER idxHeader = { 0 };
	CVI_U32 u32ParaTotalSize = 0;

	cvi_bin_getIndexInitHeader(&idxHeader);

	for (CVI_U32 idx = CVI_BIN_ID_MIN; idx <= id; idx++) {
		if (is_target_id(idx, id) && is_register_id(idx)) {
			getBinSizeFunc[idx](idx, (CVI_U32 *)&(stHeader.size[idx]));
			u32ParaTotalSize += stHeader.size[idx];
		}
	}

	/*plus size of index_header index_table.*/
	u32ParaTotalSize += idxHeader.size[0];

	/*plus length of Md5.*/
	u32ParaTotalSize += MD5_STRING_LEN;

	return u32ParaTotalSize;
}

/* API */
CVI_U32 CVI_BIN_GetBinTotalLen(void)
{
	return cvi_bin_get_bin_len(CVI_BIN_ID_ALL);
}

CVI_S32 CVI_BIN_GetSingleISPBinLen(enum CVI_BIN_SECTION_ID id)
{
	return cvi_bin_get_bin_len(id);
}

CVI_S32 CVI_BIN_ImportBinData(CVI_U8 *pu8Buffer, CVI_U32 u32DataLength)
{
	return cvi_bin_import_bin_data(CVI_BIN_ID_ALL, pu8Buffer, u32DataLength);
}

CVI_S32 CVI_BIN_LoadParamFromBin(enum CVI_BIN_SECTION_ID id, CVI_U8 *buf)
{
	CVI_U32 u32DataLength = cvi_bin_get_bin_len(id);

	return cvi_bin_import_bin_data(id, buf, u32DataLength);
}

CVI_S32 CVI_BIN_LoadParamFromBinEx(enum CVI_BIN_SECTION_ID id, CVI_U8 *buf, CVI_U32 u32DataLength)
{
	return cvi_bin_import_bin_data(id, buf, u32DataLength);
}

CVI_S32 CVI_BIN_ExportBinData(CVI_U8 *pu8Buffer, CVI_U32 u32DataLength)
{
	return cvi_bin_export_bin_data(CVI_BIN_ID_ALL, pu8Buffer, u32DataLength);
}

CVI_S32 CVI_BIN_ExportSingleISPBinData(enum CVI_BIN_SECTION_ID id, CVI_U8 *pu8Buffer, CVI_U32 u32DataLength)
{
	return cvi_bin_export_bin_data(id, pu8Buffer, u32DataLength);
}

CVI_S32 CVI_BIN_SaveParamToBin(FILE *fp, CVI_BIN_EXTRA_S *extraInfo)
{
	CVI_S32 ret = CVI_SUCCESS;
	CVI_BIN_HEADER header = { 0 };
	CVI_U32 u32TempLen = 0;
	CVI_U32 u32DataLength = cvi_bin_get_bin_len(CVI_BIN_ID_ALL);

	CVI_U8 *pu8Buffer = (CVI_U8 *)malloc(sizeof(CVI_U8) * u32DataLength);

	header.chipId = MAGIC_NUMBER;
	header.extraInfo = *extraInfo;
	header.size[CVI_BIN_ID_HEADER] = sizeof(CVI_BIN_HEADER);

	memcpy(pu8Buffer, &header, sizeof(CVI_BIN_HEADER));

	cvi_bin_export_bin_data(CVI_BIN_ID_ALL, pu8Buffer, u32DataLength);

	u32TempLen = fwrite(pu8Buffer, sizeof(CVI_U8) * u32DataLength, 1, fp);
	if (u32TempLen != 1) {
		ret = CVI_FAILURE;
		CVI_TRACE_SYS(CVI_DBG_WARN, "Write bin data to file fail!\n");
	}

	return ret;
}

CVI_S32 CVI_BIN_SetBinName(WDR_MODE_E wdrMode, const CVI_CHAR *binName)
{
	if (binName == NULL) {
		CVI_TRACE_SYS(CVI_DBG_WARN, "binName is NULL\n");
		return CVI_FAILURE;
	}

	return set_bin_name(wdrMode, binName);
}

CVI_S32 CVI_BIN_GetBinName(CVI_CHAR *binName)
{
	if (binName == NULL) {
		CVI_TRACE_SYS(CVI_DBG_WARN, "binName is NULL\n");
		return CVI_FAILURE;
	}

	return get_bin_name(binName);
}

// set the params of ispBinBypass, indicatting which param to be bypassed
CVI_S32 CVI_BIN_SetBypassParams(enum CVI_BIN_SECTION_ID id, ISP_BIN_BYPASS_U *ispBinBypass)
{
	CVI_S32 ret = CVI_SUCCESS;

	if (ispBinBypass == NULL) {
		return CVI_FAILURE;
	}

	if (!is_isp_id(id)) {
		return CVI_BIN_ID_ERROR;
	}

	ret = isp_bin_setBinBypassParams(id - CVI_BIN_ID_ISP0, ispBinBypass);

	return ret;
}

// get the params of ispBinBypass, indicatting which param to be bypassed
CVI_S32 CVI_BIN_GetBypassParams(enum CVI_BIN_SECTION_ID id, ISP_BIN_BYPASS_U *ispBinBypass)
{
	CVI_S32 ret = CVI_SUCCESS;

	if (ispBinBypass == NULL) {
		return CVI_FAILURE;
	}

	if (!is_isp_id(id)) {
		return CVI_BIN_ID_ERROR;
	}

	ret = isp_bin_getBinBypassParams(id - CVI_BIN_ID_ISP0, ispBinBypass);

	return ret;
}

CVI_S32 CVI_BIN_GetBinExtraAttr(FILE *fp, CVI_BIN_EXTRA_S *extraInfo)
{
	CVI_S32 ret = CVI_SUCCESS;
	CVI_BIN_HEADER header;

	fread(&header, sizeof(CVI_BIN_HEADER), 1, fp);
	memcpy(extraInfo, &(header.extraInfo), sizeof(CVI_BIN_EXTRA_S));

	return ret;
}

// set vpss grp param
CVI_S32 CVI_BIN_SetVpssGrpParams(VPSS_GRP VpssGrp)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = vpss_bin_setVpssGrpParams(VpssGrp);

	return ret;
}
