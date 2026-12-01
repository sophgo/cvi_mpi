/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_json_struct.c
 * Description:
 *
 */

#include "isp_json_struct.h"
#include "cvi_bin_param_header.h"

// -----------------------------------------------------------------------------
// Common enumeration
// -----------------------------------------------------------------------------
static void ISP_OP_TYPE_E_JSON(int r_w_flag, JSON *j, char *key, ISP_OP_TYPE_E *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, OP_TYPE_AUTO, OP_TYPE_BUTT);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

static void ISP_FSWDR_MODE_E_JSON(int r_w_flag, JSON *j, char *key, ISP_FSWDR_MODE_E *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, ISP_FSWDR_NORMAL_MODE, ISP_FSWDR_MODE_BUTT);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

// -----------------------------------------------------------------------------
// AE enumeration
// -----------------------------------------------------------------------------
static void ISP_AE_STRATEGY_E_JSON(int r_w_flag, JSON *j, char *key, ISP_AE_STRATEGY_E *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, AE_EXP_HIGHLIGHT_PRIOR, AE_STRATEGY_MODE_BUTT);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

static void ISP_AE_MODE_E_JSON(int r_w_flag, JSON *j, char *key, ISP_AE_MODE_E *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, AE_MODE_SLOW_SHUTTER, AE_MODE_BUTT);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

static void ISP_AE_ANTIFLICKER_FREQUENCE_E_JSON(int r_w_flag, JSON *j, char *key, ISP_AE_ANTIFLICKER_FREQUENCE_E *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, AE_FREQUENCE_60HZ, AE_FREQUENCE_50HZ);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

static void ISP_ANTIFLICKER_MODE_E_JSON(int r_w_flag, JSON *j, char *key, ISP_ANTIFLICKER_MODE_E *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, ISP_ANTIFLICKER_NORMAL_MODE, ISP_ANTIFLICKER_MODE_BUTT);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

static void ISP_IRIS_F_NO_E_JSON(int r_w_flag, JSON *j, char *key, ISP_IRIS_F_NO_E *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, ISP_IRIS_F_NO_32_0, ISP_IRIS_F_NO_BUTT);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

static void ISP_AE_GAIN_TYPE_E_JSON(int r_w_flag, JSON *j, char *key, ISP_AE_GAIN_TYPE_E *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, AE_TYPE_GAIN, AE_TYPE_ISO);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

static void ISP_IRIS_TYPE_E_JSON(int r_w_flag, JSON *j, char *key, ISP_IRIS_TYPE_E *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, ISP_IRIS_DC_TYPE, ISP_IRIS_TYPE_BUTT);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

static void ISP_IRIS_PID_MODE_E_JSON(int r_w_flag, JSON *j, char *key, ISP_IRIS_PID_MODE_E *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, ISP_IRIS_DELTA_PID, ISP_IRIS_POSITION_PID);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

static void ISP_IRIS_STATUS_E_JSON(int r_w_flag, JSON *j, char *key, ISP_IRIS_STATUS_E *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, ISP_IRIS_KEEP, ISP_IRIS_BUTT);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

static void AE_FLICKER_STATUS_E_JSON(int r_w_flag, JSON *j, char *key, AE_FLICKER_STATUS_E *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, AE_FLICKER_NONE, AE_FLICKER_NO);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

// -----------------------------------------------------------------------------
// AWB enumeration
// -----------------------------------------------------------------------------
static void ISP_AWB_ALG_TYPE_E_JSON(int r_w_flag, JSON *j, char *key, ISP_AWB_ALG_TYPE_E *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, AWB_ALG_LOWCOST, AWB_ALG_BUTT);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

static void ISP_AWB_ALG_E_JSON(int r_w_flag, JSON *j, char *key, ISP_AWB_ALG_E *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, ALG_AWB, ALG_BUTT);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

static void ISP_AWB_WDR_STS_E_JSON(int r_w_flag, JSON *j, char *key, ISP_AWB_WDR_STS_E *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, WDR_STS_NORMAL, WDR_STS_BUTT);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

static void ISP_AWB_MULTI_LS_TYPE_E_JSON(int r_w_flag, JSON *j, char *key, ISP_AWB_MULTI_LS_TYPE_E *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, AWB_MULTI_LS_SAT, AWB_MULTI_LS_BUTT);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

static void ISP_AWB_INDOOR_OUTDOOR_STATUS_E_JSON(int r_w_flag, JSON *j, char *key,
	ISP_AWB_INDOOR_OUTDOOR_STATUS_E *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, AWB_INDOOR_MODE, AWB_INDOOR_OUTDOOR_BUTT);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

static void ISP_AWB_SWITCH_E_JSON(int r_w_flag, JSON *j, char *key, ISP_AWB_SWITCH_E *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, ISP_AWB_AFTER_DG, ISP_AWB_SWITCH_BUTT);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

// -----------------------------------------------------------------------------
// Moduele Switch
// -----------------------------------------------------------------------------
void ISP_ModuleEn_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_ModuleEn_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, Mlsc);
	JSON(r_w_flag, CVI_BOOL, Dpc);
	JSON(r_w_flag, CVI_BOOL, CrossTalk);
	JSON(r_w_flag, CVI_BOOL, Bnr);
	JSON(r_w_flag, CVI_BOOL, Blc);
	JSON(r_w_flag, CVI_BOOL, Rlsc);
	JSON(r_w_flag, CVI_BOOL, Drc);
	JSON(r_w_flag, CVI_BOOL, Demosaic);
	JSON(r_w_flag, CVI_BOOL, Ccm);
	JSON(r_w_flag, CVI_BOOL, Gamma);
	JSON(r_w_flag, CVI_BOOL, Csc);
	JSON(r_w_flag, CVI_BOOL, Ldci);
	JSON(r_w_flag, CVI_BOOL, Dci);
	JSON(r_w_flag, CVI_BOOL, PreSharpen);
	JSON(r_w_flag, CVI_BOOL, Tnr);
	JSON(r_w_flag, CVI_BOOL, Cnr);
	JSON(r_w_flag, CVI_BOOL, Sharpen);
	JSON(r_w_flag, CVI_BOOL, Ca);
	JSON(r_w_flag, CVI_BOOL, Ca2);
	JSON(r_w_flag, CVI_BOOL, YContrast);
	JSON(r_w_flag, CVI_BOOL, Cctrl);
	JSON(r_w_flag, CVI_BOOL, Cadj);
	JSON(r_w_flag, CVI_BOOL, Mono);

	JSON_END(r_w_flag);
}

// -----------------------------------------------------------------------------
// CTRL PARAM
// -----------------------------------------------------------------------------
void ISP_CTRL_PARAM_S_JSON(int r_w_flag, JSON *j, char *key, ISP_CTRL_PARAM_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U32, u32AEStatIntvl);
	JSON(r_w_flag, CVI_U32, u32AWBStatIntvl);
	JSON(r_w_flag, CVI_U32, u32AFStatIntvl);
	JSON(r_w_flag, CVI_U32, u32PwmNumber);
	JSON(r_w_flag, CVI_U32, u32DebugMode);

	JSON_END(r_w_flag);
}

// -----------------------------------------------------------------------------
// PUBLIC
// -----------------------------------------------------------------------------
void ISP_PUB_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_PUB_ATTR_S *data)
{
	JSON_START(r_w_flag);

	/*only read and write f32FrameRate, not to add other members of ISP_PUB_ATTR_S*/

	//JSON(r_w_flag, RECT_S, stWndRect);
	//JSON(r_w_flag, SIZE_S, stSnsSize);
	JSON(r_w_flag, CVI_FLOAT, f32FrameRate);
	//JSON(r_w_flag, ISP_BAYER_FORMAT_E, enBayer);
	//JSON(r_w_flag, WDR_MODE_E, enWDRMode);
	//JSON(r_w_flag, CVI_U8, u8SnsMode);

	JSON_END(r_w_flag);
}

// -----------------------------------------------------------------------------
// AE
// -----------------------------------------------------------------------------
static void ISP_ME_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_ME_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, ISP_OP_TYPE_E, enExpTimeOpType);
	JSON(r_w_flag, ISP_OP_TYPE_E, enAGainOpType);
	JSON(r_w_flag, ISP_OP_TYPE_E, enDGainOpType);
	JSON(r_w_flag, ISP_OP_TYPE_E, enISPDGainOpType);
	JSON(r_w_flag, CVI_U32, u32ExpTime);
	JSON(r_w_flag, CVI_U32, u32AGain);
	JSON(r_w_flag, CVI_U32, u32DGain);
	JSON(r_w_flag, CVI_U32, u32ISPDGain);
	JSON(r_w_flag, ISP_OP_TYPE_E, enISONumOpType);
	JSON(r_w_flag, ISP_AE_GAIN_TYPE_E, enGainType);
	JSON(r_w_flag, CVI_U32, u32ISONum);

	JSON_END(r_w_flag);
}

static void ISP_AE_RANGE_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AE_RANGE_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U32, u32Max);
	JSON(r_w_flag, CVI_U32, u32Min);

	JSON_END(r_w_flag);
}

static void ISP_ANTIFLICKER_S_JSON(int r_w_flag, JSON *j, char *key, ISP_ANTIFLICKER_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, bEnable);
	JSON(r_w_flag, ISP_AE_ANTIFLICKER_FREQUENCE_E, enFrequency);
	JSON(r_w_flag, ISP_ANTIFLICKER_MODE_E, enMode);

	JSON_END(r_w_flag);
}

static void ISP_SUBFLICKER_S_JSON(int r_w_flag, JSON *j, char *key, ISP_SUBFLICKER_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, bEnable);
	JSON(r_w_flag, CVI_U8, u8LumaDiff);

	JSON_END(r_w_flag);
}

static void ISP_AE_DELAY_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AE_DELAY_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U16, u16BlackDelayFrame);
	JSON(r_w_flag, CVI_U16, u16WhiteDelayFrame);

	JSON_END(r_w_flag);
}

static void ISP_AE_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AE_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, ISP_AE_RANGE_S, stExpTimeRange);
	JSON(r_w_flag, ISP_AE_RANGE_S, stAGainRange);
	JSON(r_w_flag, ISP_AE_RANGE_S, stDGainRange);
	JSON(r_w_flag, ISP_AE_RANGE_S, stISPDGainRange);
	JSON(r_w_flag, ISP_AE_RANGE_S, stSysGainRange);
	JSON(r_w_flag, CVI_U8, u8Speed);
	JSON(r_w_flag, CVI_U16, u16BlackSpeedBias);
	JSON(r_w_flag, CVI_U8, u8Tolerance);
	JSON(r_w_flag, CVI_U8, u8Compensation);
	JSON(r_w_flag, CVI_U16, u16EVBias);
	JSON(r_w_flag, ISP_AE_STRATEGY_E, enAEStrategyMode);
	JSON(r_w_flag, CVI_U16, u16HistRatioSlope);
	JSON(r_w_flag, CVI_U8, u8MaxHistOffset);
	JSON(r_w_flag, ISP_AE_MODE_E, enAEMode);
	JSON(r_w_flag, ISP_ANTIFLICKER_S, stAntiflicker);
	JSON(r_w_flag, ISP_SUBFLICKER_S, stSubflicker);
	JSON(r_w_flag, ISP_AE_DELAY_S, stAEDelayAttr);
	JSON(r_w_flag, CVI_BOOL, bManualExpValue);
	JSON(r_w_flag, CVI_U32, u32ExpValue);
	JSON(r_w_flag, ISP_FSWDR_MODE_E, enFSWDRMode);
	JSON(r_w_flag, CVI_BOOL, bWDRQuick);
	JSON(r_w_flag, CVI_U16, u16ISOCalCoef);
	JSON(r_w_flag, ISP_AE_GAIN_TYPE_E, enGainType);
	JSON(r_w_flag, ISP_AE_RANGE_S, stISONumRange);
	JSON_A(r_w_flag, CVI_U8, au8AdjustTargetMin, LV_TOTAL_NUM);
	JSON_A(r_w_flag, CVI_U8, au8AdjustTargetMax, LV_TOTAL_NUM);
	JSON(r_w_flag, CVI_BOOL, bEnableFaceAE);
	JSON(r_w_flag, CVI_U8, u8FaceTargetLuma);
	JSON(r_w_flag, CVI_U8, u8FaceWeight);
	JSON_A(r_w_flag, CVI_U8, u8HighLightLumaThr, LV_TOTAL_NUM);
	JSON_A(r_w_flag, CVI_U8, u8HighLightBufLumaThr, LV_TOTAL_NUM);
	JSON_A(r_w_flag, CVI_U8, u8LowLightLumaThr, LV_TOTAL_NUM);
	JSON_A(r_w_flag, CVI_U8, u8LowLightBufLumaThr, LV_TOTAL_NUM);
	JSON(r_w_flag, CVI_BOOL, bHistogramAssist);
	JSON_A(r_w_flag, CVI_U16, u16AEStrategyThr, LV_TOTAL_NUM);
	JSON(r_w_flag, CVI_U16, u16StsWithWBGainStr);
	JSON_A(r_w_flag, CVI_U32, au32Reserve, AE_ATTR_RESERVE_SIZE);

	JSON_END(r_w_flag);
}

void ISP_EXPOSURE_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_EXPOSURE_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, bByPass);
	JSON(r_w_flag, ISP_OP_TYPE_E, enOpType);
	JSON(r_w_flag, CVI_U8, u8AERunInterval);
	JSON(r_w_flag, CVI_BOOL, bHistStatAdjust);
	JSON(r_w_flag, CVI_BOOL, bAERouteExValid);
	JSON(r_w_flag, ISP_ME_ATTR_S, stManual);
	JSON(r_w_flag, ISP_AE_ATTR_S, stAuto);
	JSON(r_w_flag, CVI_U8, u8DebugMode);
	JSON(r_w_flag, CVI_BOOL, bAEGainSepCfg);
	JSON(r_w_flag, CVI_S8, s8SensorSensitivity);

	JSON_END(r_w_flag);
}

static void ISP_AE_ROUTE_NODE_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AE_ROUTE_NODE_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U32, u32IntTime);
	JSON(r_w_flag, CVI_U32, u32SysGain);
	JSON(r_w_flag, ISP_IRIS_F_NO_E, enIrisFNO);
	JSON(r_w_flag, CVI_U32, u32IrisFNOLin);

	JSON_END(r_w_flag);
}

void ISP_AE_ROUTE_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AE_ROUTE_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U32, u32TotalNum);
	JSON_A(r_w_flag, ISP_AE_ROUTE_NODE_S, astRouteNode, ISP_AE_ROUTE_MAX_NODES);

	JSON_END(r_w_flag);
}

static void ISP_AE_ROUTE_EX_NODE_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AE_ROUTE_EX_NODE_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U32, u32IntTime);
	JSON(r_w_flag, CVI_U32, u32Again);
	JSON(r_w_flag, CVI_U32, u32Dgain);
	JSON(r_w_flag, CVI_U32, u32IspDgain);
	JSON(r_w_flag, ISP_IRIS_F_NO_E, enIrisFNO);
	JSON(r_w_flag, CVI_U32, u32IrisFNOLin);

	JSON_END(r_w_flag);
}

void ISP_AE_ROUTE_EX_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AE_ROUTE_EX_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U32, u32TotalNum);
	JSON_A(r_w_flag, ISP_AE_ROUTE_EX_NODE_S, astRouteExNode, ISP_AE_ROUTE_EX_MAX_NODES);

	JSON_END(r_w_flag);
}

void ISP_SMART_EXPOSURE_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_SMART_EXPOSURE_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, bEnable);
	JSON(r_w_flag, CVI_BOOL, bIRMode);
	JSON(r_w_flag, ISP_OP_TYPE_E, enSmartExpType);
	JSON(r_w_flag, CVI_U8, u8LumaTarget);
	JSON(r_w_flag, CVI_U16, u16ExpCoef);
	JSON(r_w_flag, CVI_U16, u16ExpCoefMax);
	JSON(r_w_flag, CVI_U16, u16ExpCoefMin);
	JSON(r_w_flag, CVI_U8, u8SmartInterval);
	JSON(r_w_flag, CVI_U8, u8SmartSpeed);
	JSON(r_w_flag, CVI_U16, u16SmartDelayNum);
	JSON(r_w_flag, CVI_U8, u8Weight);
	JSON(r_w_flag, CVI_U8, u8NarrowRatio);

	JSON_END(r_w_flag);
}

static void ISP_AE_CROP_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AE_CROP_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, bEnable);
	JSON(r_w_flag, CVI_U16, u16X);
	JSON(r_w_flag, CVI_U16, u16Y);
	JSON(r_w_flag, CVI_U16, u16W);
	JSON(r_w_flag, CVI_U16, u16H);

	JSON_END(r_w_flag);
}

static void ISP_AE_STATISTICS_CFG_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AE_STATISTICS_CFG_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, bHisStatisticsEnable);
	JSON_A(r_w_flag, ISP_AE_CROP_S, stCrop, AE_MAX_NUM);
	JSON(r_w_flag, CVI_BOOL, fast2A_ena);
	JSON(r_w_flag, CVI_U16, fast2A_awb_top);
	JSON(r_w_flag, CVI_U16, fast2A_awb_bot);
	JSON(r_w_flag, CVI_U16, over_exp_thr);
	JSON_A(r_w_flag, CVI_U8, au8Weight, AE_WEIGHT_ZONE_ROW * AE_WEIGHT_ZONE_COLUMN);

	JSON_END(r_w_flag);
}

static void ISP_MI_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_MI_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U32, u32HoldValue);
	JSON(r_w_flag, ISP_IRIS_F_NO_E, enIrisFNO);

	JSON_END(r_w_flag);
}

void ISP_IRIS_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_IRIS_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, bEnable);
	JSON(r_w_flag, ISP_OP_TYPE_E, enOpType);
	JSON(r_w_flag, ISP_IRIS_TYPE_E, enIrisType);
	JSON(r_w_flag, ISP_IRIS_STATUS_E, enIrisStatus);
	JSON(r_w_flag, ISP_MI_ATTR_S, stMIAttr);

	JSON_END(r_w_flag);
}

void ISP_DCIRIS_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_DCIRIS_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_S32, s32Kp);
	JSON(r_w_flag, CVI_S32, s32Ki);
	JSON(r_w_flag, CVI_S32, s32Kd);
	JSON(r_w_flag, CVI_U32, u32MinPwmDuty);
	JSON(r_w_flag, CVI_U32, u32MaxPwmDuty);
	JSON(r_w_flag, CVI_U32, u32OpenPwmDuty);
	JSON(r_w_flag, CVI_U32, u32MaxSafeLuma);
	JSON(r_w_flag, CVI_U32, u32ToSafePwmDuty);
	JSON(r_w_flag, ISP_IRIS_PID_MODE_E, enIrisPIDMode);

	JSON_END(r_w_flag);
}

void ISP_WDR_EXPOSURE_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_WDR_EXPOSURE_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, ISP_OP_TYPE_E, enExpRatioType);
	JSON_A(r_w_flag, CVI_U32, au32ExpRatio, WDR_EXP_RATIO_NUM);
	JSON(r_w_flag, CVI_U32, u32ExpRatioMax);
	JSON(r_w_flag, CVI_U32, u32ExpRatioMin);
	JSON(r_w_flag, CVI_U16, u16Tolerance);
	JSON(r_w_flag, CVI_U16, u16Speed);
	JSON(r_w_flag, CVI_U16, u16RatioBias);
	JSON(r_w_flag, CVI_U8, u8SECompensation);
	JSON_A(r_w_flag, CVI_U8, au8LEAdjustTargetMin, LV_TOTAL_NUM);
	JSON_A(r_w_flag, CVI_U8, au8LEAdjustTargetMax, LV_TOTAL_NUM);
	JSON_A(r_w_flag, CVI_U8, au8SEAdjustTargetMin, LV_TOTAL_NUM);
	JSON_A(r_w_flag, CVI_U8, au8SEAdjustTargetMax, LV_TOTAL_NUM);

	JSON_END(r_w_flag);
}

// -----------------------------------------------------------------------------
// AWB
// -----------------------------------------------------------------------------
static void ISP_MWB_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_MWB_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U16, u16Rgain);
	JSON(r_w_flag, CVI_U16, u16Grgain);
	JSON(r_w_flag, CVI_U16, u16Gbgain);
	JSON(r_w_flag, CVI_U16, u16Bgain);

	JSON_END(r_w_flag);
}

static void ISP_AWB_CT_LIMIT_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AWB_CT_LIMIT_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, bEnable);
	JSON(r_w_flag, ISP_OP_TYPE_E, enOpType);
	JSON(r_w_flag, CVI_U16, u16HighRgLimit);
	JSON(r_w_flag, CVI_U16, u16HighBgLimit);
	JSON(r_w_flag, CVI_U16, u16LowRgLimit);
	JSON(r_w_flag, CVI_U16, u16LowBgLimit);

	JSON_END(r_w_flag);
}

static void ISP_AWB_CBCR_TRACK_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AWB_CBCR_TRACK_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, bEnable);
	JSON_A(r_w_flag, CVI_U16, au16CrMax, ISP_AUTO_ISO_STRENGTH_NUM);
	JSON_A(r_w_flag, CVI_U16, au16CrMin, ISP_AUTO_ISO_STRENGTH_NUM);
	JSON_A(r_w_flag, CVI_U16, au16CbMax, ISP_AUTO_ISO_STRENGTH_NUM);
	JSON_A(r_w_flag, CVI_U16, au16CbMin, ISP_AUTO_ISO_STRENGTH_NUM);

	JSON_END(r_w_flag);
}

static void ISP_AWB_LUM_HISTGRAM_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AWB_LUM_HISTGRAM_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, bEnable);
	JSON(r_w_flag, ISP_OP_TYPE_E, enOpType);
	JSON_A(r_w_flag, CVI_U8, au8HistThresh, AWB_LUM_HIST_NUM);
	JSON_A(r_w_flag, CVI_U16, au16HistWt, AWB_LUM_HIST_NUM);

	JSON_END(r_w_flag);
}

static void ISP_AWB_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AWB_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, bEnable);
	JSON(r_w_flag, CVI_U16, u16RefColorTemp);
	JSON_A(r_w_flag, CVI_U16, au16StaticWB, ISP_BAYER_CHN_NUM);
	JSON_A(r_w_flag, CVI_S32, as32CurvePara, AWB_CURVE_PARA_NUM);
	JSON(r_w_flag, ISP_AWB_ALG_TYPE_E, enAlgType);
	JSON(r_w_flag, CVI_U16, u16Speed);
	JSON(r_w_flag, CVI_U16, u16ZoneSel);
	JSON(r_w_flag, CVI_U16, u16HighColorTemp);
	JSON(r_w_flag, CVI_U16, u16LowColorTemp);
	JSON(r_w_flag, ISP_AWB_CT_LIMIT_ATTR_S, stCTLimit);
	JSON(r_w_flag, CVI_BOOL, bShiftLimitEn);
	JSON_A(r_w_flag, CVI_U16, u16ShiftLimit, AWB_CURVE_BOUND_NUM);
	JSON(r_w_flag, CVI_BOOL, bGainNormEn);
	JSON(r_w_flag, CVI_BOOL, bNaturalCastEn);
	JSON(r_w_flag, ISP_AWB_CBCR_TRACK_ATTR_S, stCbCrTrack);
	JSON(r_w_flag, ISP_AWB_LUM_HISTGRAM_ATTR_S, stLumaHist);
	JSON(r_w_flag, CVI_BOOL, bAWBZoneWtEn);
	JSON_A(r_w_flag, CVI_U8, au8ZoneWt, AWB_ZONE_WT_NUM);

	JSON_END(r_w_flag);
}

void ISP_WB_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_WB_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, bByPass);
	JSON(r_w_flag, CVI_U8, u8AWBRunInterval);
	JSON(r_w_flag, ISP_OP_TYPE_E, enOpType);
	JSON(r_w_flag, ISP_MWB_ATTR_S, stManual);
	JSON(r_w_flag, ISP_AWB_ATTR_S, stAuto);
	JSON(r_w_flag, ISP_AWB_ALG_E, enAlgType);
	JSON(r_w_flag, ISP_AWB_WDR_STS_E, enWdrStsMode);
	JSON(r_w_flag, CVI_U8, u8DebugMode);

	JSON_END(r_w_flag);
}

static void ISP_AWB_EXTRA_LIGHTSOURCE_INFO_S_JSON(int r_w_flag, JSON *j, char *key,
	ISP_AWB_EXTRA_LIGHTSOURCE_INFO_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U16, u16WhiteRgain);
	JSON(r_w_flag, CVI_U16, u16WhiteBgain);
	JSON(r_w_flag, CVI_U16, u16ExpQuant);
	JSON(r_w_flag, CVI_U8, u8LightStatus);
	JSON(r_w_flag, CVI_U8, u8Radius);

	JSON_END(r_w_flag);
}

static void ISP_AWB_IN_OUT_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AWB_IN_OUT_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, bEnable);
	JSON(r_w_flag, ISP_OP_TYPE_E, enOpType);
	JSON(r_w_flag, ISP_AWB_INDOOR_OUTDOOR_STATUS_E, enOutdoorStatus);
	JSON(r_w_flag, CVI_U32, u32OutThresh);
	JSON(r_w_flag, CVI_U16, u16LowStart);
	JSON(r_w_flag, CVI_U16, u16LowStop);
	JSON(r_w_flag, CVI_U16, u16HighStart);
	JSON(r_w_flag, CVI_U16, u16HighStop);
	JSON(r_w_flag, CVI_BOOL, bGreenEnhanceEn);
	JSON(r_w_flag, CVI_U8, u8OutShiftLimit);

	JSON_END(r_w_flag);
}

static void ST_ISP_AWB_GRASS_S_JSON(int r_w_flag, JSON *j, char *key, struct ST_ISP_AWB_GRASS_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U8, u8Mode);
	JSON(r_w_flag, CVI_U8, u8ThrLv);
	JSON(r_w_flag, CVI_U16, u16Rgain);
	JSON(r_w_flag, CVI_U16, u16Bgain);
	JSON(r_w_flag, CVI_U16, u16MapRgain);
	JSON(r_w_flag, CVI_U16, u16MapBgain);
	JSON(r_w_flag, CVI_U8, u8Radius);

	JSON_END(r_w_flag);
}

static void ST_ISP_AWB_SKY_S_JSON(int r_w_flag, JSON *j, char *key, struct ST_ISP_AWB_SKY_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U8, u8Mode);
	JSON(r_w_flag, CVI_U8, u8ThrLv);
	JSON(r_w_flag, CVI_U16, u16Rgain);
	JSON(r_w_flag, CVI_U16, u16Bgain);
	JSON(r_w_flag, CVI_U16, u16MapRgain);
	JSON(r_w_flag, CVI_U16, u16MapBgain);
	JSON(r_w_flag, CVI_U8, u8Radius);

	JSON_END(r_w_flag);
}

static void ST_ISP_AWB_SKIN_S_JSON(int r_w_flag, JSON *j, char *key, struct ST_ISP_AWB_SKIN_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U8, u8Mode);
	JSON(r_w_flag, CVI_U16, u16RgainDiff);
	JSON(r_w_flag, CVI_U16, u16BgainDiff);
	JSON(r_w_flag, CVI_U8, u8Radius);

	JSON_END(r_w_flag);
}

static void ST_ISP_AWB_INTERFERENCE_S_JSON(int r_w_flag, JSON *j, char *key, struct ST_ISP_AWB_INTERFERENCE_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U8, u8Mode);
	JSON(r_w_flag, CVI_U8, u8Limit);
	JSON(r_w_flag, CVI_U8, u8Radius);
	JSON(r_w_flag, CVI_U8, u8Ratio);
	JSON(r_w_flag, CVI_U8, u8Distance);

	JSON_END(r_w_flag);
}

static void ST_ISP_AWB_REGION_S_JSON(int r_w_flag, JSON *j, char *key, struct ST_ISP_AWB_REGION_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U16, u16Region1);
	JSON(r_w_flag, CVI_U16, u16Region2);
	JSON(r_w_flag, CVI_U16, u16Region3);

	JSON_END(r_w_flag);
}

static void ST_ISP_AWB_CT_WGT_S_JSON(int r_w_flag, JSON *j, char *key, struct ST_ISP_AWB_CT_WGT_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, bEnable);
	JSON_A(r_w_flag, CVI_U16, au16MultiCTBin, AWB_CT_BIN_NUM);
	JSON_A(r_w_flag, CVI_S8, s8ThrLv, AWB_CT_LV_NUM);
	JSON_A(r_w_flag, CVI_U16, au16MultiCTWt, AWB_CT_LV_NUM * AWB_CT_BIN_NUM);

	JSON_END(r_w_flag);
}

static void ST_ISP_AWB_SHIFT_LV_S_JSON(int r_w_flag, JSON *j, char *key, struct ST_ISP_AWB_SHIFT_LV_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U8, u8LowLvMode);
	JSON_A(r_w_flag, CVI_U16, u16LowLvCT, ISP_AWB_COLORTEMP_NUM);
	JSON_A(r_w_flag, CVI_U16, u16LowLvThr, ISP_AWB_COLORTEMP_NUM);
	JSON_A(r_w_flag, CVI_U16, u16LowLvRatio, ISP_AWB_COLORTEMP_NUM);
	JSON(r_w_flag, CVI_U8, u8HighLvMode);
	JSON_A(r_w_flag, CVI_U16, u16HighLvCT, ISP_AWB_COLORTEMP_NUM);
	JSON_A(r_w_flag, CVI_U16, u16HighLvThr, ISP_AWB_COLORTEMP_NUM);
	JSON_A(r_w_flag, CVI_U16, u16HighLvRatio, ISP_AWB_COLORTEMP_NUM);

	JSON_END(r_w_flag);
}

void ISP_AWB_ATTR_EX_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AWB_ATTR_EX_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U8, u8Tolerance);
	JSON(r_w_flag, CVI_U8, u8ZoneRadius);
	JSON(r_w_flag, CVI_U16, u16CurveLLimit);
	JSON(r_w_flag, CVI_U16, u16CurveRLimit);
	JSON(r_w_flag, CVI_BOOL, bExtraLightEn);
	JSON_A(r_w_flag, ISP_AWB_EXTRA_LIGHTSOURCE_INFO_S, stLightInfo, AWB_LS_NUM);
	JSON(r_w_flag, ISP_AWB_IN_OUT_ATTR_S, stInOrOut);
	JSON(r_w_flag, CVI_BOOL, bMultiLightSourceEn);
	JSON(r_w_flag, ISP_AWB_MULTI_LS_TYPE_E, enMultiLSType);
	JSON(r_w_flag, CVI_U16, u16MultiLSScaler);
	JSON(r_w_flag, CVI_U16, u16MultiLSThr);
	JSON(r_w_flag, CVI_U16, u16CALumaDiff);
	JSON(r_w_flag, CVI_U16, u16CAAdjustRatio);
	JSON_A(r_w_flag, CVI_U16, au16MultiCTBin, AWB_CT_BIN_NUM);
	JSON_A(r_w_flag, CVI_U16, au16MultiCTWt, AWB_CT_BIN_NUM);
	JSON(r_w_flag, CVI_BOOL, bFineTunEn);
	JSON(r_w_flag, CVI_U8, u8FineTunStrength);
	JSON_A(r_w_flag, CVI_U16, u16TargetCT, AWB_TARGET_RATIO_NUM);
	JSON_A(r_w_flag, CVI_U8, u8TargetStrengthR, AWB_TARGET_RATIO_NUM);
	JSON_A(r_w_flag, CVI_U8, u8TargetStrengthB, AWB_TARGET_RATIO_NUM);
	JSON(r_w_flag, ST_ISP_AWB_INTERFERENCE_S, stInterference);
	JSON(r_w_flag, ST_ISP_AWB_SKIN_S, stSkin);
	JSON(r_w_flag, ST_ISP_AWB_SKY_S, stSky);
	JSON(r_w_flag, ST_ISP_AWB_GRASS_S, stGrass);
	JSON(r_w_flag, ST_ISP_AWB_CT_WGT_S, stCtLv);
	JSON(r_w_flag, ST_ISP_AWB_SHIFT_LV_S, stShiftLv);
	JSON(r_w_flag, ST_ISP_AWB_REGION_S, stRegion);
	JSON(r_w_flag, CVI_U8, adjBgainMode);

	JSON_END(r_w_flag);
}

static void ISP_AWB_CROP_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AWB_CROP_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, bEnable);
	JSON(r_w_flag, CVI_U16, u16X);
	JSON(r_w_flag, CVI_U16, u16Y);
	JSON(r_w_flag, CVI_U16, u16W);
	JSON(r_w_flag, CVI_U16, u16H);

	JSON_END(r_w_flag);
}

static void ISP_WB_STATISTICS_CFG_S_JSON(int r_w_flag, JSON *j, char *key, ISP_WB_STATISTICS_CFG_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, ISP_AWB_SWITCH_E, enAWBSwitch);
	JSON(r_w_flag, CVI_U16, u16ZoneRow);
	JSON(r_w_flag, CVI_U16, u16ZoneCol);
	JSON(r_w_flag, CVI_U16, u16ZoneBin);
	JSON_A(r_w_flag, CVI_U16, au16HistBinThresh, 4);
	JSON(r_w_flag, CVI_U16, u16WhiteLevel);
	JSON(r_w_flag, CVI_U16, u16BlackLevel);
	JSON(r_w_flag, CVI_U16, u16CbMax);
	JSON(r_w_flag, CVI_U16, u16CbMin);
	JSON(r_w_flag, CVI_U16, u16CrMax);
	JSON(r_w_flag, CVI_U16, u16CrMin);
	JSON(r_w_flag, ISP_AWB_CROP_S, stCrop);

	JSON_END(r_w_flag);
}

void ISP_AWB_Calibration_Gain_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AWB_Calibration_Gain_S *data)
{
	JSON_START(r_w_flag);

	JSON_A(r_w_flag, CVI_U16, u16AvgRgain, AWB_CALIB_PTS_NUM);
	JSON_A(r_w_flag, CVI_U16, u16AvgBgain, AWB_CALIB_PTS_NUM);
	JSON_A(r_w_flag, CVI_U16, u16ColorTemperature, AWB_CALIB_PTS_NUM);

	JSON_END(r_w_flag);
}

static void ISP_AWB_Calibration_Gain_S_EX_JSON(int r_w_flag, JSON *j, char *key, ISP_AWB_Calibration_Gain_S_EX *data)
{
	JSON_START(r_w_flag);

	JSON_A(r_w_flag, CVI_U16, u16AvgRgain, AWB_CALIB_PTS_NUM_EX);
	JSON_A(r_w_flag, CVI_U16, u16AvgBgain, AWB_CALIB_PTS_NUM_EX);
	JSON_A(r_w_flag, CVI_U16, u16ColorTemperature, AWB_CALIB_PTS_NUM_EX);
	JSON_A(r_w_flag, CVI_U8, u8Weight, AWB_CALIB_PTS_NUM_EX);

	JSON_END(r_w_flag);
}

// -----------------------------------------------------------------------------
// AF
// -----------------------------------------------------------------------------
static void ISP_AF_RAW_CFG_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AF_RAW_CFG_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, PreGammaEn);
	JSON_A(r_w_flag, CVI_U8, PreGammaTable, AF_GAMMA_NUM);

	JSON_END(r_w_flag);
}

static void ISP_AF_PRE_FILTER_CFG_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AF_PRE_FILTER_CFG_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, PreFltEn);

	JSON_END(r_w_flag);
}

static void ISP_AF_CROP_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AF_CROP_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, bEnable);
	JSON(r_w_flag, CVI_U16, u16X);
	JSON(r_w_flag, CVI_U16, u16Y);
	JSON(r_w_flag, CVI_U16, u16W);
	JSON(r_w_flag, CVI_U16, u16H);

	JSON_END(r_w_flag);
}

void ISP_AF_CFG_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AF_CFG_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, bEnable);
	JSON(r_w_flag, CVI_U16, u16Hwnd);
	JSON(r_w_flag, CVI_U16, u16Vwnd);
	JSON(r_w_flag, CVI_U8, u8HFltShift);
	JSON_A(r_w_flag, CVI_S8, s8HVFltLpCoeff, FIR_H_GAIN_NUM);
	JSON(r_w_flag, ISP_AF_RAW_CFG_S, stRawCfg);
	JSON(r_w_flag, ISP_AF_PRE_FILTER_CFG_S, stPreFltCfg);
	JSON(r_w_flag, ISP_AF_CROP_S, stCrop);
	JSON(r_w_flag, CVI_U8, H0FltCoring);
	JSON(r_w_flag, CVI_U8, H1FltCoring);
	JSON(r_w_flag, CVI_U8, V0FltCoring);
	JSON(r_w_flag, CVI_U16, u16HighLumaTh);
	JSON(r_w_flag, CVI_U8, u8ThLow);
	JSON(r_w_flag, CVI_U8, u8ThHigh);
	JSON(r_w_flag, CVI_U8, u8GainLow);
	JSON(r_w_flag, CVI_U8, u8GainHigh);
	JSON(r_w_flag, CVI_U8, u8SlopLow);
	JSON(r_w_flag, CVI_U8, u8SlopHigh);

	JSON_END(r_w_flag);
}

static void ISP_AF_H_PARAM_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AF_H_PARAM_S *data)
{
	JSON_START(r_w_flag);

	JSON_A(r_w_flag, CVI_S8, s8HFltHpCoeff, FIR_H_GAIN_NUM);

	JSON_END(r_w_flag);
}

static void ISP_AF_V_PARAM_S_JSON(int r_w_flag, JSON *j, char *key, ISP_AF_V_PARAM_S *data)
{
	JSON_START(r_w_flag);

	JSON_A(r_w_flag, CVI_S8, s8VFltHpCoeff, FIR_V_GAIN_NUM);

	JSON_END(r_w_flag);
}

static void ISP_FOCUS_STATISTICS_CFG_S_JSON(int r_w_flag, JSON *j, char *key, ISP_FOCUS_STATISTICS_CFG_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, ISP_AF_CFG_S, stConfig);
	JSON(r_w_flag, ISP_AF_H_PARAM_S, stHParam_FIR0);
	JSON(r_w_flag, ISP_AF_H_PARAM_S, stHParam_FIR1);
	JSON(r_w_flag, ISP_AF_V_PARAM_S, stVParam_FIR);

	JSON_END(r_w_flag);
}

static void AF_MANUAL_TYPE_JSON(int r_w_flag, JSON *j, char *key, AF_MANUAL_TYPE *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, OP_TYPE_ZOOM, OP_TYPE_AF_BUTT);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

static void AF_DIRECTION_JSON(int r_w_flag, JSON *j, char *key, AF_DIRECTION *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, AF_DIR_NEAR, AF_DIR_FAR);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

static void AF_CHASINGFOCUS_MODE_JSON(int r_w_flag, JSON *j, char *key, AF_CHASINGFOCUS_MODE *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, AF_CHASINGFOCUS_FAST_MODE, AF_CHASINGFOCUS_NORMAL_MODE);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

static void ISP_FOCUS_MANUAL_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_FOCUS_MANUAL_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, AF_MANUAL_TYPE, enManualOpType);
	JSON(r_w_flag, AF_DIRECTION, enManualDir);
	JSON(r_w_flag, CVI_U16, u16ManualStep);
	JSON(r_w_flag, CVI_U16, u16ManualPos);

	JSON_END(r_w_flag);
}

void ISP_FOCUS_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_FOCUS_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, bEnable);
	JSON(r_w_flag, CVI_U8, u8DebugMode);
	JSON(r_w_flag, ISP_OP_TYPE_E, enOpType);
	JSON(r_w_flag, CVI_U8, u8RunInterval);
	JSON(r_w_flag, CVI_BOOL, bRealTimeFocus);
	JSON(r_w_flag, CVI_BOOL, bChasingFocus);
	JSON(r_w_flag, CVI_BOOL, bReFocus);
	JSON(r_w_flag, CVI_BOOL, bMixHlc);
	JSON(r_w_flag, CVI_U8, u8RtFocusStableFrm);
	JSON(r_w_flag, CVI_U16, u16RtMaxDiffFvRatio);
	JSON(r_w_flag, CVI_U16, u16MaxDiffFvRatio);
	JSON(r_w_flag, CVI_U16, u16MaxDiffLumaRatio);
	JSON(r_w_flag, CVI_U16, u16DetectDiffRatio);
	JSON(r_w_flag, CVI_U16, u16SearchDiffRatio);
	JSON(r_w_flag, CVI_U16, u16LocalDiffRatio);
	JSON(r_w_flag, CVI_U8, u8InitStep);
	JSON(r_w_flag, CVI_U8, u8FindStep);
	JSON(r_w_flag, CVI_U8, u8LocateStep);
	JSON(r_w_flag, CVI_U16, u16MaxRotateCnt);
	JSON(r_w_flag, AF_DIRECTION, enInitDir);
	JSON(r_w_flag, AF_CHASINGFOCUS_MODE, enChasingFocusMode);
	JSON(r_w_flag, ISP_FOCUS_MANUAL_ATTR_S, stManual);

	JSON_END(r_w_flag);
}

// -----------------------------------------------------------------------------
// 3A STATISTICS
// -----------------------------------------------------------------------------
static void ISP_STATISTICS_CTRL_U_JSON(int r_w_flag, JSON *j, char *key, ISP_STATISTICS_CTRL_U *data)
{
	JSON_START(r_w_flag);

	JSON_SB(r_w_flag, CVI_U64, bit1FEAeGloStat);
	JSON_SB(r_w_flag, CVI_U64, bit1FEAeLocStat);
	JSON_SB(r_w_flag, CVI_U64, bit1AwbStat1);
	JSON_SB(r_w_flag, CVI_U64, bit1AwbStat2);
	JSON_SB(r_w_flag, CVI_U64, bit1FEAfStat);
	JSON_SB(r_w_flag, CVI_U64, bit14Rsv);

	JSON_END(r_w_flag);
}

void ISP_STATISTICS_CFG_S_JSON(int r_w_flag, JSON *j, char *key, ISP_STATISTICS_CFG_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, ISP_STATISTICS_CTRL_U, unKey);
	JSON(r_w_flag, ISP_AE_STATISTICS_CFG_S, stAECfg);
	JSON(r_w_flag, ISP_WB_STATISTICS_CFG_S, stWBCfg);
	JSON(r_w_flag, ISP_FOCUS_STATISTICS_CFG_S, stFocusCfg);

	JSON_END(r_w_flag);
}

// -----------------------------------------------------------------------------
// 3A Read only
// -----------------------------------------------------------------------------
void ISP_EXP_INFO_S_JSON(int r_w_flag, JSON *j, char *key, ISP_EXP_INFO_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U32, u32ExpTime);
	JSON(r_w_flag, CVI_U32, u32ShortExpTime);
	JSON(r_w_flag, CVI_U32, u32MedianExpTime);
	JSON(r_w_flag, CVI_U32, u32LongExpTime);
	JSON(r_w_flag, CVI_U32, u32AGain);
	JSON(r_w_flag, CVI_U32, u32DGain);
	JSON(r_w_flag, CVI_U32, u32ISPDGain);
	JSON(r_w_flag, CVI_U32, u32Exposure);
	JSON(r_w_flag, CVI_BOOL, bExposureIsMAX);
	JSON(r_w_flag, CVI_BOOL, bIsOverExpRange);
	JSON(r_w_flag, CVI_BOOL, bIsStable);
	JSON(r_w_flag, CVI_S16, s16HistError);
	JSON_A(r_w_flag, CVI_U32, au32AE_Hist256Value, HIST_NUM);

	JSON(r_w_flag, CVI_U8, u8AveLum);
	JSON(r_w_flag, CVI_U32, u32LinesPer500ms);
	JSON(r_w_flag, CVI_U32, u32PirisFNO);
	JSON(r_w_flag, CVI_U32, u32Fps);
	JSON(r_w_flag, CVI_U32, u32ISO);
	JSON(r_w_flag, CVI_U32, u32ISOCalibrate);
	JSON(r_w_flag, CVI_U32, u32RefExpRatio);
	JSON(r_w_flag, CVI_U32, u32FirstStableTime);
	JSON(r_w_flag, ISP_AE_ROUTE_S, stAERoute);
	JSON(r_w_flag, ISP_AE_ROUTE_EX_S, stAERouteEx);
	JSON(r_w_flag, CVI_U8, u8WDRShortAveLuma);
	JSON(r_w_flag, CVI_U32, u32WDRExpRatio);
	JSON(r_w_flag, CVI_U8, u8LEFrameAvgLuma);
	JSON(r_w_flag, CVI_U8, u8SEFrameAvgLuma);
	JSON(r_w_flag, CVI_FLOAT, fLightValue);
	JSON(r_w_flag, CVI_U32, u32AGainSF);
	JSON(r_w_flag, CVI_U32, u32DGainSF);
	JSON(r_w_flag, CVI_U32, u32ISPDGainSF);
	JSON(r_w_flag, CVI_U32, u32ISOSF);
	JSON(r_w_flag, ISP_AE_ROUTE_S, stAERouteSF);
	JSON(r_w_flag, ISP_AE_ROUTE_EX_S, stAERouteSFEx);
	JSON(r_w_flag, CVI_BOOL, bGainSepStatus);
	JSON(r_w_flag, AE_FLICKER_STATUS_E, enFlickerStatus);

	JSON_END(r_w_flag);
}

void ISP_WB_INFO_S_JSON(int r_w_flag, JSON *j, char *key, ISP_WB_INFO_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U16, u16Rgain);
	JSON(r_w_flag, CVI_U16, u16Grgain);
	JSON(r_w_flag, CVI_U16, u16Gbgain);
	JSON(r_w_flag, CVI_U16, u16Bgain);
	JSON(r_w_flag, CVI_U16, u16Saturation);
	JSON(r_w_flag, CVI_U16, u16ColorTemp);
	JSON_A(r_w_flag, CVI_U16, au16CCM, CCM_MATRIX_SIZE);
	JSON(r_w_flag, CVI_U16, u16LS0CT);
	JSON(r_w_flag, CVI_U16, u16LS1CT);
	JSON(r_w_flag, CVI_U16, u16LS0Area);
	JSON(r_w_flag, CVI_U16, u16LS1Area);
	JSON(r_w_flag, CVI_U8, u8MultiDegree);
	JSON(r_w_flag, CVI_U16, u16ActiveShift);
	JSON(r_w_flag, CVI_U32, u32FirstStableTime);
	JSON(r_w_flag, ISP_AWB_INDOOR_OUTDOOR_STATUS_E, enInOutStatus);
	JSON(r_w_flag, CVI_S16, s16Bv);

	JSON_END(r_w_flag);
}

// -----------------------------------------------------------------------------
// RLSC
// -----------------------------------------------------------------------------
static void ISP_RADIAL_SHADING_MANUAL_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_RADIAL_SHADING_MANUAL_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U16, RadiusStr);
	JSON(r_w_flag, CVI_U8, NDStr);
	JSON(r_w_flag, CVI_U8, NDThr);

	JSON_END(r_w_flag);
}

static void ISP_RADIAL_SHADING_AUTO_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_RADIAL_SHADING_AUTO_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON_A(r_w_flag, CVI_U16, RadiusStr, ISP_AUTO_ISO_STRENGTH_NUM);
	JSON_A(r_w_flag, CVI_U8, NDThr, ISP_AUTO_ISO_STRENGTH_NUM);
	JSON_A(r_w_flag, CVI_U8, NDStr, ISP_AUTO_ISO_STRENGTH_NUM);

	JSON_END(r_w_flag);
}

void ISP_RADIAL_SHADING_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_RADIAL_SHADING_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, Enable);
	JSON(r_w_flag, ISP_OP_TYPE_E, enOpType);
	JSON(r_w_flag, CVI_U8, UpdateInterval);
	JSON(r_w_flag, CVI_U16, CenterX);
	JSON(r_w_flag, CVI_U16, CenterY);
	JSON(r_w_flag, CVI_U16, RadiusScaleRGB);
	JSON(r_w_flag, ISP_RADIAL_SHADING_MANUAL_ATTR_S, stManual);
	JSON(r_w_flag, ISP_RADIAL_SHADING_AUTO_ATTR_S, stAuto);

	JSON_END(r_w_flag);
}

void ISP_RADIAL_SHADING_GAIN_LUT_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_RADIAL_SHADING_GAIN_LUT_ATTR_S *data)
{
	JSON_START(r_w_flag);
	JSON_A(r_w_flag, CVI_U16, GGain, ISP_RLSC_WINDOW_SIZE);
	JSON_END(r_w_flag);

}

// -----------------------------------------------------------------------------
// MLSC
// -----------------------------------------------------------------------------
static void MESH_MODE_JSON(int r_w_flag, JSON *j, char *key, MESH_MODE *value)
{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, MESH_CHROMA_MODE, MESH_CHROMA_LUMA_MODE);
			*value = temp;
		} else {
			JSON_PRINT_ERR_NOT_EXIST(key);
		}
	} else {
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {
			cvi_json_object_array_add(j, obj);
		} else {
			cvi_json_object_object_add(j, key, obj);
		}
	}
}

static void ISP_MESH_SHADING_MANUAL_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_MESH_SHADING_MANUAL_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U16, LumaStrength);

	JSON_END(r_w_flag);
}

static void ISP_MESH_SHADING_AUTO_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_MESH_SHADING_AUTO_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON_A(r_w_flag, CVI_U16, LumaStrength, ISP_AUTO_ISO_STRENGTH_NUM);

	JSON_END(r_w_flag);
}

void ISP_MESH_SHADING_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_MESH_SHADING_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_BOOL, Enable);
	JSON(r_w_flag, ISP_OP_TYPE_E, enOpType);
	JSON(r_w_flag, CVI_U8, UpdateInterval);
	JSON(r_w_flag, MESH_MODE, MeshCorrectMode);
	JSON(r_w_flag, ISP_MESH_SHADING_MANUAL_ATTR_S, stManual);
	JSON(r_w_flag, ISP_MESH_SHADING_AUTO_ATTR_S, stAuto);

	JSON_END(r_w_flag);
}

int ISP_MESH_SHADING_GAIN_LUT_ATTR_S_GET_MAX_SIZE()
{
	int gain_lut_size = 0, attr_size = 0;

	gain_lut_size += GET_OBJECT_STRING_SIZE("ColorTemperature", 5);
	gain_lut_size += GET_ARRAY_STRING_SIZE("RGain", CVI_ISP_LSC_GRID_POINTS, 4);
	gain_lut_size += GET_ARRAY_STRING_SIZE("GGain", CVI_ISP_LSC_GRID_POINTS, 4);
	gain_lut_size += GET_ARRAY_STRING_SIZE("BGain", CVI_ISP_LSC_GRID_POINTS, 4);

	attr_size += GET_OBJECT_STRING_SIZE("Size", 2);
	attr_size += GET_ARRAY_STRING_SIZE("LscGainLut", ISP_MLSC_COLOR_TEMPERATURE_SIZE, gain_lut_size);

	return attr_size;
}

void ISP_MESH_SHADING_GAIN_LUT_S_WRITE_JSON(ISP_MESH_SHADING_GAIN_LUT_S *plutAttr, char *json_str)
{
	char tmpstr[64] = {0};

	JSON_EX_START(json_str);
	snprintf(tmpstr, sizeof(tmpstr),"%c%s%c: %d, ", '"', "ColorTemperature", '"', plutAttr->ColorTemperature);
	strcat(json_str, tmpstr);
	PARSE_INT_ARRAY_TO_JSON_STR("RGain", plutAttr->RGain, CVI_ISP_LSC_GRID_POINTS, json_str);
	strcat(json_str, ", ");
	PARSE_INT_ARRAY_TO_JSON_STR("GGain", plutAttr->GGain, CVI_ISP_LSC_GRID_POINTS, json_str);
	strcat(json_str, ", ");
	PARSE_INT_ARRAY_TO_JSON_STR("BGain", plutAttr->BGain, CVI_ISP_LSC_GRID_POINTS, json_str);
	JSON_EX_END(json_str);

}

int ISP_MESH_SHADING_GAIN_LUT_ATTR_S_WRITE_JSON(ISP_MESH_SHADING_GAIN_LUT_ATTR_S *pAttr, char *json_str)
{
	char tmpstr[64] = {0};

	JSON_EX_START(json_str);
	snprintf(tmpstr, sizeof(tmpstr),"%c%s%c: %d, ", '"', "Size", '"', pAttr->Size);
	strcat(json_str, tmpstr);

	snprintf(tmpstr, sizeof(tmpstr),"%c%s%c: [ ", '"', "LscGainLut", '"');
	strcat(json_str, tmpstr);

	ISP_MESH_SHADING_GAIN_LUT_S_WRITE_JSON(&pAttr->LscGainLut[0], json_str);
	for(int i = 1; i < ISP_MLSC_COLOR_TEMPERATURE_SIZE; i++){
		strcat(json_str, ", ");
		ISP_MESH_SHADING_GAIN_LUT_S_WRITE_JSON(&pAttr->LscGainLut[i], json_str);
	}
	strcat(json_str, " ]");
	JSON_EX_END(json_str);

	return strlen(json_str);
}

char *ISP_MESH_SHADING_GAIN_LUT_S_READ_JSON(ISP_MESH_SHADING_GAIN_LUT_S *pAttr, char *json_str)
{
	char *tmpStr = json_str;
	char *valPos = NULL;

	PARSE_JSON_STR_TO_INT_VALUE(ColorTemperature, json_str, pAttr);
	PARSE_JSON_STR_TO_INT_ARRAY(RGain, tmpStr, pAttr, CVI_ISP_LSC_GRID_POINTS);
	PARSE_JSON_STR_TO_INT_ARRAY(GGain, tmpStr, pAttr, CVI_ISP_LSC_GRID_POINTS);
	PARSE_JSON_STR_TO_INT_ARRAY(BGain, tmpStr, pAttr, CVI_ISP_LSC_GRID_POINTS);

	return tmpStr;
}

void ISP_MESH_SHADING_GAIN_LUT_ATTR_S_READ_JSON(ISP_MESH_SHADING_GAIN_LUT_ATTR_S *pAttr, const char *json_str)
{
	char *tmpStr = (char *)json_str;

	PARSE_JSON_STR_TO_INT_VALUE(Size, tmpStr, pAttr);
	tmpStr = strstr(tmpStr, "LscGainLut");

	if (tmpStr) {
		for(int i = 0; i < ISP_MLSC_COLOR_TEMPERATURE_SIZE; i++){
			tmpStr = strstr(tmpStr, "{");
			tmpStr = ISP_MESH_SHADING_GAIN_LUT_S_READ_JSON(&pAttr->LscGainLut[i], tmpStr);
			tmpStr = strstr(tmpStr, "}");
		}
	}
}

static void ISP_MESH_SHADING_GAIN_LUT_S_JSON(int r_w_flag, JSON *j, char *key,
	ISP_MESH_SHADING_GAIN_LUT_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U16, ColorTemperature);
	JSON_A(r_w_flag, CVI_U16, RGain, CVI_ISP_LSC_GRID_POINTS);
	JSON_A(r_w_flag, CVI_U16, GGain, CVI_ISP_LSC_GRID_POINTS);
	JSON_A(r_w_flag, CVI_U16, BGain, CVI_ISP_LSC_GRID_POINTS);

	JSON_END(r_w_flag);
}

void ISP_MESH_SHADING_GAIN_LUT_ATTR_S_JSON(int r_w_flag, JSON *j, char *key,
	ISP_MESH_SHADING_GAIN_LUT_ATTR_S *data)
{
	if (r_w_flag == R_FLAG) {
		JSON_START(r_w_flag);

		if (cvi_json_object_is_type(obj, cvi_json_type_string)) {
			const char *json_str = cvi_json_object_get_string(obj);

			ISP_MESH_SHADING_GAIN_LUT_ATTR_S_READ_JSON(data, json_str);
		} else {
			JSON(r_w_flag, CVI_U8, Size);
			JSON_A(r_w_flag, ISP_MESH_SHADING_GAIN_LUT_S, LscGainLut, ISP_MLSC_COLOR_TEMPERATURE_SIZE);
		}
		JSON_END(r_w_flag);
	} else {
		int max_size = ISP_MESH_SHADING_GAIN_LUT_ATTR_S_GET_MAX_SIZE();
		char *json_str = (char *)malloc(max_size);

		if (json_str == NULL) {
			CVI_TRACE_JSON(LOG_WARNING, "%s\n", "Allocate memory fail");
			return ;
		}
		memset(json_str, 0, max_size);
		int json_len = ISP_MESH_SHADING_GAIN_LUT_ATTR_S_WRITE_JSON(data, json_str);
		JSON *json_obj = cvi_json_object_new_string_len(json_str, json_len);

		cvi_json_object_object_add(j, key, json_obj);
		free(json_str);
	}

}

// -----------------------------------------------------------------------------
// Colortone
// -----------------------------------------------------------------------------
void ISP_COLOR_TONE_ATTR_S_JSON(int r_w_flag, JSON *j, char *key, ISP_COLOR_TONE_ATTR_S *data)
{
	JSON_START(r_w_flag);

	JSON(r_w_flag, CVI_U16, u16RedCastGain);
	JSON(r_w_flag, CVI_U16, u16GreenCastGain);
	JSON(r_w_flag, CVI_U16, u16BlueCastGain);

	JSON_END(r_w_flag);
}

// -----------------------------------------------------------------------------
// Noise Profile
// -----------------------------------------------------------------------------
// Noise Profile
// -----------------------------------------------------------------------------
void ISP_CMOS_NOISE_CALIBRATION_S_JSON(int r_w_flag, JSON *j, char *key, ISP_CMOS_NOISE_CALIBRATION_S *data)
{
	JSON_START(r_w_flag);

	JSON_A(r_w_flag, CVI_FLOAT, CalibrationCoef,
		NOISE_PROFILE_ISO_NUM * NOISE_PROFILE_CHANNEL_NUM * NOISE_PROFILE_LEVEL_NUM);

	JSON_END(r_w_flag);
}

#include "isp_json_struct_module.h"

// -----------------------------------------------------------------------------
// ISP PARAM
// -----------------------------------------------------------------------------
void ISP_PARAMETER_BUFFER_JSON(int r_w_flag, JSON *j, char *key_word, ISP_Parameter_Structures *data, int idx)
{
	char key[64] = {0};
	JSON *obj = NULL;

	snprintf(key, sizeof(key), "%s%d", key_word, idx);
	JSON_START_ENTRANCE(r_w_flag);

	switch (idx)
	{
	case 1:
		//Pub attr
		JSON(r_w_flag, ISP_PUB_ATTR_S, pub_attr);

		// Pre-RAW
		JSON(r_w_flag, ISP_BLACK_LEVEL_ATTR_S, blc);
		JSON(r_w_flag, ISP_LOCAL_BLACK_LEVEL_ATTR_S, localblc);
		JSON(r_w_flag, ISP_DP_DYNAMIC_ATTR_S, dpc_dynamic);
		JSON(r_w_flag, ISP_CROSSTALK_ATTR_S, crosstalk);
		// RAW-Top
		JSON(r_w_flag, ISP_BNR_ATTR_S, bnr);
		JSON(r_w_flag, ISP_BNR_FILTER_ATTR_S, bnr_filter);
		JSON(r_w_flag, ISP_RADIAL_SHADING_ATTR_S, rlsc);
		JSON(r_w_flag, ISP_DEMOSAIC_ATTR_S, demosaic);

	// RGB-Top
		JSON(r_w_flag, ISP_MESH_SHADING_ATTR_S, mlsc);
		break;
	case 2:
		JSON(r_w_flag, ISP_MESH_SHADING_GAIN_LUT_ATTR_S, mlscLUT);
		JSON(r_w_flag, ISP_RADIAL_SHADING_GAIN_LUT_ATTR_S, rlscLUT);
		break;
	case 3:
		JSON(r_w_flag, ISP_SATURATION_ATTR_S, Saturation);
		JSON(r_w_flag, ISP_CCM_ATTR_S, ccm);
		JSON(r_w_flag, ISP_CCM_SATURATION_ATTR_S, ccm_saturation);
		JSON(r_w_flag, ISP_COLOR_TONE_ATTR_S, colortone);
		JSON(r_w_flag, ISP_DRC_ATTR_S, drc);
		JSON(r_w_flag, ISP_GAMMA_ATTR_S, gamma);
		JSON(r_w_flag, ISP_DCI_AUTO_GAMMA_ATTR_S, dciAutoGamma);
		break;
	case 4:
		break;
	case 5:
		JSON(r_w_flag, ISP_CSC_ATTR_S, csc);

	// YUV-Top
		JSON(r_w_flag, ISP_DCI_ATTR_S, dci);
		JSON(r_w_flag, ISP_LDCI_ATTR_S, ldci);
		JSON(r_w_flag, ISP_PRESHARPEN_ATTR_S, presharpen);
		JSON(r_w_flag, ISP_PRESHARPEN_REFINE_ATTR_S, presharpen_refine);
		JSON(r_w_flag, ISP_PRESHARPEN_EDGE_EXT_ATTR_S, presharpen_edge_ext);
		JSON(r_w_flag, ISP_TNR_ATTR_S, tnr);
		JSON(r_w_flag, ISP_TNR_MD_ATTR_S, tnr_md);
		JSON(r_w_flag, ISP_TNR_NR_ATTR_S, tnr_nr);
		JSON(r_w_flag, ISP_CNR_ATTR_S, cnr);
		JSON(r_w_flag, ISP_CNR_FILTER_ATTR_S, cnr_filter);
		JSON(r_w_flag, ISP_SHARPEN_ATTR_S, sharpen);
		JSON(r_w_flag, ISP_CA_ATTR_S, ca);
		JSON(r_w_flag, ISP_CA2_ATTR_S, ca2);
		JSON(r_w_flag, ISP_YCONTRAST_ATTR_S, ycontrast);

		JSON(r_w_flag, ISP_CCTRL_ATTR_S, cctrl);
		JSON(r_w_flag, ISP_CADJ_ATTR_S, cadj);

		// Other
		JSON(r_w_flag, ISP_CMOS_NOISE_CALIBRATION_S, np);
		JSON(r_w_flag, ISP_MONO_ATTR_S, mono);
		break;
	case 6:
		// AE
		JSON(r_w_flag, ISP_WDR_EXPOSURE_ATTR_S, WDRExpAttr);
		JSON(r_w_flag, ISP_EXPOSURE_ATTR_S, ExpAttr);
		JSON(r_w_flag, ISP_AE_ROUTE_S, AeRouteAttr);
		JSON(r_w_flag, ISP_AE_ROUTE_EX_S, AeRouteAttrEx);
		JSON(r_w_flag, ISP_SMART_EXPOSURE_ATTR_S, AeSmartExposureAttr);
		JSON(r_w_flag, ISP_IRIS_ATTR_S, AeIrisAttr);
		JSON(r_w_flag, ISP_DCIRIS_ATTR_S, AeDcirisAttr);
		JSON(r_w_flag, ISP_AE_ROUTE_S, AeRouteSFAttr);
		JSON(r_w_flag, ISP_AE_ROUTE_EX_S, AeRouteSFAttrEx);
		break;
	case 7:
		// AWB
		JSON(r_w_flag, ISP_WB_ATTR_S, WBAttr);
		JSON(r_w_flag, ISP_AWB_ATTR_EX_S, AWBAttrEx);
		JSON(r_w_flag, ISP_AWB_Calibration_Gain_S, WBCalib);
		JSON(r_w_flag, ISP_AWB_Calibration_Gain_S_EX, WBCalibEx);
		JSON(r_w_flag, ISP_STATISTICS_CFG_S, StatCfg);
		// AF
		JSON(r_w_flag, ISP_FOCUS_ATTR_S, FocusAttr);
		break;
	default:
			break;
	}
	JSON_END_ENTRANCE(r_w_flag);
}
