/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_mlsc_ctrl.c
 * Description:
 *
 */

#include "cvi_sys.h"
#include "cvi_comm_isp.h"
#include "isp_main_local.h"
#include "isp_debug.h"
#include "isp_defines.h"
#include "isp_ioctl.h"

#include "isp_tun_buf_ctrl.h"
#include "isp_interpolate.h"

#include "isp_mlsc_ctrl.h"
#include "isp_mgr_buf.h"

static CVI_S32 isp_mlsc_ctrl_init(VI_PIPE ViPipe);
static CVI_S32 isp_mlsc_ctrl_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_mlsc_ctrl_suspend(VI_PIPE ViPipe);
static CVI_S32 isp_mlsc_ctrl_resume(VI_PIPE ViPipe);
static CVI_S32 isp_mlsc_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input);

typedef enum _LSC_COLOR_CHANNEL_E {
	LSC_COLOR_CHANNEL_R = 0x0,
	LSC_COLOR_CHANNEL_G = 0x1,
	LSC_COLOR_CHANNEL_B = 0x2,
	LSC_COLOR_CHANNEL_MAX,
} LSC_COLOR_CHANNEL_E;

const struct isp_module_ctrl mlsc_mod = {
	.init = isp_mlsc_ctrl_init,
	.uninit = isp_mlsc_ctrl_uninit,
	.suspend = isp_mlsc_ctrl_suspend,
	.resume = isp_mlsc_ctrl_resume,
	.ctrl = isp_mlsc_ctrl_ctrl
};

static CVI_S32 isp_mlsc_ctrl_buf_init(VI_PIPE ViPipe);
static CVI_S32 isp_mlsc_ctrl_buf_uninit(VI_PIPE ViPipe);
static CVI_S32 isp_mlsc_ctrl_pre_fe_sof(VI_PIPE ViPipe);
static CVI_S32 isp_mlsc_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_mlsc_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult);
static CVI_S32 isp_mlsc_ctrl_process(VI_PIPE ViPipe);
static CVI_S32 isp_mlsc_ctrl_postprocess(VI_PIPE ViPipe);
static CVI_S32 isp_mlsc_ctrl_packing_tbl(CVI_U8 *lsctable, CVI_U16 *r, CVI_U16 *g, CVI_U16 *b);

static CVI_S32 isp_mlsc_ctrl_init(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	struct isp_mlsc_ctrl_runtime *runtime = _get_mlsc_ctrl_runtime(ViPipe);

	for (CVI_U32 i = 0 ; i < CVI_ISP_LSC_GRID_POINTS; i++) {
		runtime->unit_gain_table[i] = (1 << LSC_GAIN_BASE);
	}

	runtime->mapped = CVI_FALSE;

	runtime->preprocess_updated = CVI_TRUE;
	runtime->process_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_FALSE;
	runtime->is_module_bypass = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_mlsc_ctrl_uninit(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	struct isp_mlsc_ctrl_runtime *runtime = _get_mlsc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	isp_mlsc_ctrl_buf_uninit(ViPipe);

	return ret;
}

static CVI_S32 isp_mlsc_ctrl_suspend(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_mlsc_ctrl_resume(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;

	UNUSED(ViPipe);

	return ret;
}

static CVI_S32 isp_mlsc_ctrl_ctrl(VI_PIPE ViPipe, enum isp_module_cmd cmd, CVI_VOID *input)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mlsc_ctrl_runtime *runtime = _get_mlsc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (cmd) {
	case MOD_CMD_PREFE_SOF:
		isp_mlsc_ctrl_pre_fe_sof(ViPipe);
		break;
	case MOD_CMD_POST_EOF:
		isp_mlsc_ctrl_post_eof(ViPipe, (ISP_ALGO_RESULT_S *)input);
		break;
	case MOD_CMD_SET_MODCTRL:
		runtime->is_module_bypass = ((ISP_MODULE_CTRL_U *)input)->bitBypassMlsc;
		break;
	case MOD_CMD_GET_MODCTRL:
		((ISP_MODULE_CTRL_U *)input)->bitBypassMlsc = runtime->is_module_bypass;
		break;
	default:
		break;
	}

	return ret;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_mlsc_ctrl_pre_fe_sof(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;

	isp_mlsc_ctrl_buf_init(ViPipe);

	return ret;
}

static CVI_S32 isp_mlsc_ctrl_post_eof(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_mlsc_ctrl_preprocess(ViPipe, algoResult);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_mlsc_ctrl_process(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	ret = isp_mlsc_ctrl_postprocess(ViPipe);
	if (ret != CVI_SUCCESS)
		return ret;

	return ret;
}

static CVI_S32 isp_mlsc_ctrl_preprocess(VI_PIPE ViPipe, ISP_ALGO_RESULT_S *algoResult)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mlsc_ctrl_runtime *runtime = _get_mlsc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_MESH_SHADING_ATTR_S *mlsc_attr = NULL;

	const ISP_MESH_SHADING_GAIN_LUT_ATTR_S *mlsc_lut_attr = NULL;

	isp_mlsc_ctrl_get_mesh_shading_attr(ViPipe, &mlsc_attr);
	isp_mlsc_ctrl_get_mesh_shading_gain_lut_attr(ViPipe, &mlsc_lut_attr);

	CVI_BOOL is_preprocess_update = CVI_FALSE;
	CVI_U8 intvl = MAX(mlsc_attr->UpdateInterval, 1);

	is_preprocess_update = ((runtime->preprocess_updated) || ((algoResult->u32FrameIdx % intvl) == 0));
	// No need to update status
	if (is_preprocess_update == CVI_FALSE)
		return ret;

	runtime->preprocess_updated = CVI_FALSE;
	runtime->postprocess_updated = CVI_TRUE;

	 //No need to update parameters if disable. Because its meaningless
	if (!mlsc_attr->Enable || runtime->is_module_bypass)
		return ret;

	if (mlsc_attr->enOpType == OP_TYPE_MANUAL) {
#define MANUAL(_attr, _param) runtime->_attr._param = _attr->stManual._param
		MANUAL(mlsc_attr, LumaStrength);

#undef MANUAL
	} else {
#define AUTO(_attr, _param, type) runtime->_attr._param = INTERPOLATE_LINEAR(ViPipe, type, _attr->stAuto._param)
		AUTO(mlsc_attr, LumaStrength, INTPLT_POST_ISO);
#undef AUTO
	}

	// ParamIn
	runtime->mlsc_param_in.color_temperature = algoResult->u32ColorTemp;
	runtime->mlsc_param_in.color_temp_size = mlsc_lut_attr->Size;

	for (CVI_U32 i = 0 ; i < ISP_MLSC_COLOR_TEMPERATURE_SIZE ; i++) {
		runtime->mlsc_param_in.color_temp_tbl[i] = mlsc_lut_attr->LscGainLut[i].ColorTemperature;
		runtime->mlsc_param_in.mlsc_lut_r[i] = ISP_PTR_CAST_PTR(mlsc_lut_attr->LscGainLut[i].RGain);
		runtime->mlsc_param_in.mlsc_lut_g[i] = ISP_PTR_CAST_PTR(mlsc_lut_attr->LscGainLut[i].GGain);
		runtime->mlsc_param_in.mlsc_lut_b[i] = ISP_PTR_CAST_PTR(mlsc_lut_attr->LscGainLut[i].BGain);
	}
	runtime->mlsc_param_in.grid_col = CVI_ISP_LSC_GRID_COL;
	runtime->mlsc_param_in.grid_row = CVI_ISP_LSC_GRID_ROW;

	runtime->mlsc_param_in.mesh_correct_mode = mlsc_attr->MeshCorrectMode;
	runtime->mlsc_param_in.luma_strength = runtime->mlsc_attr.LumaStrength;
	// ParamOut
	runtime->mlsc_param_out.mlsc_lut_r = ISP_PTR_CAST_PTR(runtime->mlsc_lut_attr.RGain);
	runtime->mlsc_param_out.mlsc_lut_g = ISP_PTR_CAST_PTR(runtime->mlsc_lut_attr.GGain);
	runtime->mlsc_param_out.mlsc_lut_b = ISP_PTR_CAST_PTR(runtime->mlsc_lut_attr.BGain);
	runtime->process_updated = CVI_TRUE;

	return ret;
}

static CVI_S32 isp_mlsc_ctrl_process(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mlsc_ctrl_runtime *runtime = _get_mlsc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (runtime->process_updated == CVI_FALSE)
		return ret;

	ret = isp_algo_mlsc_main(
		(struct mlsc_param_in *)&runtime->mlsc_param_in,
		(struct mlsc_param_out *)&runtime->mlsc_param_out
	);

	runtime->process_updated = CVI_FALSE;

	return ret;
}

static CVI_S32 isp_mlsc_ctrl_postprocess(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mlsc_ctrl_runtime *runtime = _get_mlsc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_lsc_config *mlsc_cfg =
		(struct sop_vip_isp_lsc_config *)&(post_addr->tun_cfg[tun_idx].lsc_cfg);

	const ISP_MESH_SHADING_ATTR_S *mlsc_attr = NULL;

	isp_mlsc_ctrl_get_mesh_shading_attr(ViPipe, &mlsc_attr);

	CVI_BOOL is_postprocess_update = ((runtime->postprocess_updated == CVI_TRUE) || (IS_MULTI_CAM()));

	if (is_postprocess_update == CVI_FALSE) {
		mlsc_cfg->update = 0;
	} else {
		mlsc_cfg->update = 1;

		mlsc_cfg->lsc_enable =
			mlsc_attr->Enable && !runtime->is_module_bypass;
		mlsc_cfg->lsc_debug = 0;
		mlsc_cfg->lsc_strength = 4095;
		mlsc_cfg->lsc_gain_3p9_0_4p8_1 = 0;
		mlsc_cfg->lsc_gain_bicubic_0_bilinear_1 = 0;
		mlsc_cfg->lsc_boundary_interpolation_lf_range = 1;
		mlsc_cfg->lsc_boundary_interpolation_up_range = 1;
		mlsc_cfg->lsc_boundary_interpolation_rt_range = 35;
		mlsc_cfg->lsc_boundary_interpolation_dn_range = 35;
		mlsc_cfg->lsc_intp_gain_max = 67108863;
		mlsc_cfg->lsc_intp_gain_min = 2097152;

		// TODO: check
		if (runtime->mlsc_mem_info.size) {
			isp_mlsc_ctrl_packing_tbl(
				(CVI_U8 *)(runtime->mlsc_mem_info.vir_addr),
				ISP_PTR_CAST_U16(runtime->mlsc_param_out.mlsc_lut_r),
				ISP_PTR_CAST_U16(runtime->mlsc_param_out.mlsc_lut_g),
				ISP_PTR_CAST_U16(runtime->mlsc_param_out.mlsc_lut_b));
			CVI_SYS_IonFlushCache(runtime->mlsc_mem_info.phy_addr,
				runtime->mlsc_mem_info.vir_addr,
				runtime->mlsc_mem_info.size);
		}
	}

	runtime->postprocess_updated = CVI_FALSE;
	return ret;
}

static CVI_S32 isp_mlsc_ctrl_buf_init(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mlsc_ctrl_runtime *runtime = _get_mlsc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct sop_vip_memblock *mem_info = &(runtime->mlsc_mem_info);

	if (runtime->mapped == CVI_TRUE)
		return ret;

	mem_info->raw_num = ViPipe;

	isp_ioctl_get_ptr(ViPipe, VI_IOCTL_GET_LSC_PHY_BUF, mem_info, sizeof(struct sop_vip_memblock));

	ISP_LOG_DEBUG("lsc phy addr=0x%llx\n", mem_info->phy_addr);
	ISP_LOG_DEBUG("lsc size=0x%x\n", mem_info->size);

	if (mem_info->size) {
		mem_info->vir_addr = CVI_SYS_MmapCache(mem_info->phy_addr, mem_info->size);

		ISP_LOG_DEBUG("runtime->mlsc_mem_info.vir_addr=%p\n"
			, mem_info->vir_addr);
	}

	runtime->mapped = CVI_TRUE;

	return ret;
}

static CVI_S32 isp_mlsc_ctrl_buf_uninit(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mlsc_ctrl_runtime *runtime = _get_mlsc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}
	struct sop_vip_memblock *mem_info = &(runtime->mlsc_mem_info);

	if (mem_info->size) {
		CVI_SYS_Munmap(mem_info->vir_addr, mem_info->size);
	}
	return ret;
}

static CVI_S32 isp_mlsc_ctrl_packing_tbl(CVI_U8 *lsctable, CVI_U16 *r, CVI_U16 *g, CVI_U16 *b)
{
	if (lsctable == CVI_NULL)
		return CVI_FAILURE;
	if (r == CVI_NULL)
		return CVI_FAILURE;
	if (b == CVI_NULL)
		return CVI_FAILURE;
	if (g == CVI_NULL)
		return CVI_FAILURE;

	typedef struct {
		uint16_t b;
		uint16_t g;
		uint16_t r;
		uint16_t reserved;
	} lsc_gain_unit_s;

	lsc_gain_unit_s *gain_unit = (lsc_gain_unit_s *)lsctable;

	for (int i = 0; i < CVI_ISP_LSC_GRID_POINTS; i++) {
		gain_unit[i].b = b[i];
		gain_unit[i].g = g[i];
		gain_unit[i].r = r[i];
		gain_unit[i].reserved = 0;
	}

	return 0;
}
