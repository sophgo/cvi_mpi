/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_debug.c
 * Description:
 *
 */

#include <unistd.h>
#include "cvi_isp.h"
#include "isp_debug.h"

// #include "isp_main_local.h"
// #include "isp_ioctl.h"
// #include "isp_defines.h"

// #include "cvi_sys.h"
#include "cvi_ae.h"
#include "cvi_awb.h"
#include "cvi_isp.h"
// #include "devmem.h"

// #include "isp_tun_buf_ctrl.h"
#include "isp_rgbgamma_ctrl.h"

int g_isp_debug_level = CLOG_LVL_ERROR;

static void init_clog_to_file(int path_type)
{
	clog_config_t config = {
		.mode = CLOG_OUTPUT_FILE,
		.file_path = "/mnt/sd",
		.file_split_size = 1 * 1024 * 1024, /* 1MB */
		.ringbuf_size = 512 * 1024, /* 512KB */
		.tcp_port = 0,
	};

	if (path_type == 1) {
		config.file_path = "/mnt/data";
	} else if (path_type == 2) {
		config.file_path = "/tmp";
	}

	if (clog_init(&config) != 0) {
		printf("ERROR: clog init failed\n");
	}

	printf("INFO: log to file enabled, path = %s\n", config.file_path);
}

static void init_clog_to_tcp(void)
{
	clog_config_t config = {
		.mode = CLOG_OUTPUT_TCP,
		.file_path = NULL,
		.file_split_size = 0,
		.ringbuf_size = 512 * 1024, /* 512KB */
		.tcp_port = 5568,
	};

	if (clog_init(&config) != 0) {
		printf("ERROR: clog init failed\n");
	}

	printf("INFO: log to tcp enabled, port = %u\n", config.tcp_port);
}

void isp_dbg_init(void)
{
	char *env = getenv("ENABLE_ISP_LOG_TO_FILE");

	if (env && atoi(env)) {
		init_clog_to_file(0);
		g_isp_debug_level = CLOG_LVL_DEBUG;
		return;
	}

	env = getenv("ENABLE_ISP_LOG_TO_TCP");

	if (env && atoi(env)) {
		init_clog_to_tcp();
		g_isp_debug_level = CLOG_LVL_DEBUG;
		return;
	}
}

void isp_dbg_deinit(void)
{
	clog_deinit();
}

// debug_mode: bit31~bit16: debug mode param, bit15~bit0: debug mode type
void run_isp_dbg_mode(VI_PIPE ViPipe, CVI_U32 *debug_mode)
{
	UNUSED(ViPipe);

	int function = *debug_mode & 0xFFFF;
	int param = (*debug_mode >> 16) & 0xFFFF;

	switch (function) {
	case ISP_DBG_SET_LOG_TO_FILE: {
		init_clog_to_file(param);
		*debug_mode = ISP_DBG_MODE_OFF;
		break;
	}
	case ISP_DBG_SET_LOG_TO_TCP: {
		init_clog_to_tcp();
		*debug_mode = ISP_DBG_MODE_OFF;
		break;
	}
	case ISP_DBG_SET_ISP_MW_LOG_LEVEL: {
		CVI_DEBUG_SetDebugLevel(param);
		*debug_mode = ISP_DBG_MODE_OFF;
		break;
	}
	default:
		break;
	}
}

CVI_U32 isp_dbg_get_time_diff_us(const struct timeval *pre, const struct timeval *cur)
{
	return ((cur->tv_sec - pre->tv_sec) * 1000000 + (cur->tv_usec - pre->tv_usec));
}

void CVI_DEBUG_SetDebugLevel(int level)
{
	if (level < CLOG_LVL_ASSERT || level > CLOG_LVL_VERBOSE) {
		ISP_LOG_ERR("invalid log level %d, set to ERROR level\n", level);
		level = CLOG_LVL_ERROR;
	}
	g_isp_debug_level = level;
	printf("INFO: set isp mw log level = %d\n", level);
}

CVI_S32 isp_dbg_dumpFrameRawInfoToFile(VI_PIPE ViPipe, FILE *fp)
{
	ISP_EXP_INFO_S stExpInfo = {};
	ISP_WB_INFO_S stWBInfo = {};
	ISP_INNER_STATE_INFO_S stInnerStateInfo = {};
	ISP_MESH_SHADING_GAIN_LUT_ATTR_S stMLSC = {};
	ISP_DRC_ATTR_S stDrc = {};
	CVI_U16 *pu16GammaLut = NULL;

	if (CVI_ISP_QueryExposureInfo(ViPipe, &stExpInfo) != CVI_SUCCESS) {
		return CVI_FAILURE;
	}

	if (CVI_ISP_QueryWBInfo(ViPipe, &stWBInfo) != CVI_SUCCESS) {
		return CVI_FAILURE;
	}

	if (CVI_ISP_QueryInnerStateInfo(ViPipe, &stInnerStateInfo) != CVI_SUCCESS) {
		return CVI_FAILURE;
	}

	if (isp_rgbgamma_ctrl_get_real_gamma_lut(ViPipe, &pu16GammaLut) != CVI_SUCCESS) {
		return CVI_FAILURE;
	}

	if (CVI_ISP_GetMeshShadingGainLutAttr(ViPipe, &stMLSC) != CVI_SUCCESS) {
		return CVI_FAILURE;
	}

	if (CVI_ISP_GetDRCAttr(ViPipe, &stDrc) != CVI_SUCCESS) {
		return CVI_FAILURE;
	}

	fprintf(fp, "ISO = %u\n", stExpInfo.u32ISO);
	fprintf(fp, "Light Value = %.2f\n", stExpInfo.fLightValue);
	fprintf(fp, "Color Temp. = %u\n", stWBInfo.u16ColorTemp);
	fprintf(fp, "ISP DGain = %u\n", stExpInfo.u32ISPDGain);
	fprintf(fp, "Exposure Time = %u\n", stExpInfo.u32ExpTime);
	fprintf(fp, "Long Exposure = %u\n", stExpInfo.u32LongExpTime);
	fprintf(fp, "Short Exposure = %u\n", stExpInfo.u32ShortExpTime);
	fprintf(fp, "Exposure Ratio = %u\n", stExpInfo.u32WDRExpRatio);
	fprintf(fp, "Exposure AGain = %u\n", stExpInfo.u32AGain);
	fprintf(fp, "Exposure DGain = %u\n", stExpInfo.u32DGain);
	fprintf(fp, "Exposure AGainSF = %u\n", stExpInfo.u32AGainSF);
	fprintf(fp, "Exposure DGainSF = %u\n", stExpInfo.u32DGainSF);
	fprintf(fp, "Exposure ISPDGainSF = %u\n", stExpInfo.u32ISPDGainSF);
	fprintf(fp, "Exposure ISOSF = %u\n", stExpInfo.u32ISOSF);
	fprintf(fp, "reg_wbg_rgain = %u\n", stWBInfo.u16Rgain);
	fprintf(fp, "reg_wbg_bgain = %u\n", stWBInfo.u16Bgain);
	fprintf(fp, "reg_wbg_grgain = %u\n", stWBInfo.u16Grgain);
	fprintf(fp, "reg_wbg_gbgain = %u\n", stWBInfo.u16Gbgain);

	fprintf(fp, "reg_ccm_00 = %d\n", (CVI_S16)stInnerStateInfo.ccm[0]);
	fprintf(fp, "reg_ccm_01 = %d\n", (CVI_S16)stInnerStateInfo.ccm[1]);
	fprintf(fp, "reg_ccm_02 = %d\n", (CVI_S16)stInnerStateInfo.ccm[2]);
	fprintf(fp, "reg_ccm_10 = %d\n", (CVI_S16)stInnerStateInfo.ccm[3]);
	fprintf(fp, "reg_ccm_11 = %d\n", (CVI_S16)stInnerStateInfo.ccm[4]);
	fprintf(fp, "reg_ccm_12 = %d\n", (CVI_S16)stInnerStateInfo.ccm[5]);
	fprintf(fp, "reg_ccm_20 = %d\n", (CVI_S16)stInnerStateInfo.ccm[6]);
	fprintf(fp, "reg_ccm_21 = %d\n", (CVI_S16)stInnerStateInfo.ccm[7]);
	fprintf(fp, "reg_ccm_22 = %d\n", (CVI_S16)stInnerStateInfo.ccm[8]);

	fprintf(fp, "reg_blc_offset_r = %u\n", stInnerStateInfo.blcOffsetR);
	fprintf(fp, "reg_blc_offset_gr = %u\n", stInnerStateInfo.blcOffsetGr);
	fprintf(fp, "reg_blc_offset_gb = %u\n", stInnerStateInfo.blcOffsetGb);
	fprintf(fp, "reg_blc_offset_b = %u\n", stInnerStateInfo.blcOffsetB);
	fprintf(fp, "reg_blc_dgain_r = %u\n", stInnerStateInfo.blcDgainR);
	fprintf(fp, "reg_blc_dgain_gr = %u\n", stInnerStateInfo.blcDgainGr);
	fprintf(fp, "reg_blc_dgain_gb = %u\n", stInnerStateInfo.blcDgainGb);
	fprintf(fp, "reg_blc_dgain_b = %u\n", stInnerStateInfo.blcDgainB);


	// Gamma Log
	// In DRC7-4 the gamma lut is not fix to SRGB.
	// In DRC7-6 we can fix the table to SRGB lut.
	if (pu16GammaLut) {
		fprintf(fp, "gamma =");
		for (CVI_U32 u32PntIdx = 0; u32PntIdx < GAMMA_NODE_NUM; ++u32PntIdx) {
			if ((u32PntIdx % 32) == 0) {
				fprintf(fp, "\n");
			}
			fprintf(fp, "%d, ", pu16GammaLut[u32PntIdx]);
		}
		fprintf(fp, "\n");
	}

	if (stMLSC.Size > 0) {
		CVI_U32 u32LutIndex = stMLSC.Size - 1;

		// LSC RGain Log
		fprintf(fp, "lsc_r_gain =");
		for (CVI_U32 u32PntIdx = 0; u32PntIdx < CVI_ISP_LSC_GRID_POINTS; ++u32PntIdx) {
			if ((u32PntIdx % 32) == 0) {
				fprintf(fp, "\n");
			}
			fprintf(fp, "%d, ", stMLSC.LscGainLut[u32LutIndex].RGain[u32PntIdx]);
		}
		fprintf(fp, "\n");

		// LSC GGain Log
		fprintf(fp, "lsc_g_gain =");
		for (CVI_U32 u32PntIdx = 0; u32PntIdx < CVI_ISP_LSC_GRID_POINTS; ++u32PntIdx) {
			if ((u32PntIdx % 32) == 0) {
				fprintf(fp, "\n");
			}
			fprintf(fp, "%d, ", stMLSC.LscGainLut[u32LutIndex].GGain[u32PntIdx]);
		}
		fprintf(fp, "\n");

		// LSC BGain Log
		fprintf(fp, "lsc_b_gain =");
		for (CVI_U32 u32PntIdx = 0; u32PntIdx < CVI_ISP_LSC_GRID_POINTS; ++u32PntIdx) {
			if ((u32PntIdx % 32) == 0) {
				fprintf(fp, "\n");
			}
			fprintf(fp, "%d, ", stMLSC.LscGainLut[u32LutIndex].BGain[u32PntIdx]);
		}
		fprintf(fp, "\n");
	}

	return CVI_SUCCESS;
}
