
#include "isp_module_ctrl_ini.h"

CVI_S32 isp_mlsc_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	struct isp_mlsc_ctrl_runtime *runtime = _get_mlsc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_MESH_SHADING_ATTR_S *mlsc_attr = NULL;

	isp_mlsc_ctrl_get_mesh_shading_attr(ViPipe, &mlsc_attr);

	#define OUTER_BLOCK_SIZE 1
	#define F_D 15

	int xstep = 0;
	int ystep = 0;
	int imgx0 = 0;
	int imgy0 = 0;

	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	int image_width = pstIspCtx->stSysRect.u32Width;
	int image_height = pstIspCtx->stSysRect.u32Height;

	// -1 : number of meshes to number of grids
	int InnerBlkX = CVI_ISP_LSC_GRID_COL - 1 - 2 * OUTER_BLOCK_SIZE;
	int InnerBlkY = CVI_ISP_LSC_GRID_ROW - 1 - 2 * OUTER_BLOCK_SIZE;
	int mesh_x_coord_unit = (InnerBlkX * (1 << F_D)) / image_width;
	int mesh_y_coord_unit = (InnerBlkY * (1 << F_D)) / image_height;

	// +1 : extend image a little to boundary grid
	xstep = mesh_x_coord_unit + 1;
	ystep = mesh_y_coord_unit + 1;

	// center alignment
	int image_w_in_mesh_unit = image_width * xstep;
	int image_h_in_mesh_unit = image_height * ystep;

	int OuterBlkX = InnerBlkX + 2 * OUTER_BLOCK_SIZE;
	int OuterBlkY = InnerBlkY + 2 * OUTER_BLOCK_SIZE;

	imgx0 = (OuterBlkX * (1 << F_D) - image_w_in_mesh_unit) / 2;
	imgy0 = (OuterBlkY * (1 << F_D) - image_h_in_mesh_unit) / 2;

	isp_ini_fill_section("lsc0");

	isp_ini_fill_value("lsc0:reg_lsc_enable", (CVI_U8)mlsc_attr->Enable);
	isp_ini_fill_value("lsc0:reg_lsc_gain_3p9_0_4p8_1", 0);
	isp_ini_fill_value("lsc0:reg_lsc_gain_bicubic_0_bilinear_1", 0);
	isp_ini_fill_value("lsc0:reg_lsc_boundary_interpolation_mode", 0);
	isp_ini_fill_value("lsc0:reg_lsc_strength", 4095);
	isp_ini_fill_value("lsc0:reg_lsc_xstep", xstep);
	isp_ini_fill_value("lsc0:reg_lsc_ystep", ystep);
	isp_ini_fill_value("lsc0:reg_lsc_imgx0", imgx0);
	isp_ini_fill_value("lsc0:reg_lsc_imgy0", imgy0);
	isp_ini_fill_value("lsc0:reg_lsc_debug", 0);
	isp_ini_fill_value("lsc0:reg_lsc_boundary_interpolation_lf_range", 1);
	isp_ini_fill_value("lsc0:reg_lsc_boundary_interpolation_up_range", 1);
	isp_ini_fill_value("lsc0:reg_lsc_boundary_interpolation_rt_range", 35);
	isp_ini_fill_value("lsc0:reg_lsc_boundary_interpolation_dn_range", 35);
	isp_ini_fill_value("lsc0:reg_lsc_bldratio_enable", 0);
	isp_ini_fill_value("lsc0:reg_lsc_bldratio", 0);
	isp_ini_fill_value("lsc0:reg_lsc_intp_gain_max", 67108863);
	isp_ini_fill_value("lsc0:reg_lsc_intp_gain_min", 1048576);

	isp_ini_fill_lut("lsc0:reg_lsc_rtbl0", (CVI_U16 *)runtime->mlsc_lut_attr.RGain,
			CVI_ISP_LSC_GRID_COL * CVI_ISP_LSC_GRID_ROW);
	isp_ini_fill_lut("lsc0:reg_lsc_rtbl1", (CVI_U16 *)runtime->mlsc_lut_attr.RGain,
			CVI_ISP_LSC_GRID_COL * CVI_ISP_LSC_GRID_ROW);
	isp_ini_fill_lut("lsc0:reg_lsc_gtbl0", (CVI_U16 *)runtime->mlsc_lut_attr.GGain,
			CVI_ISP_LSC_GRID_COL * CVI_ISP_LSC_GRID_ROW);
	isp_ini_fill_lut("lsc0:reg_lsc_gtbl1", (CVI_U16 *)runtime->mlsc_lut_attr.GGain,
			CVI_ISP_LSC_GRID_COL * CVI_ISP_LSC_GRID_ROW);
	isp_ini_fill_lut("lsc0:reg_lsc_btbl0", (CVI_U16 *)runtime->mlsc_lut_attr.BGain,
			CVI_ISP_LSC_GRID_COL * CVI_ISP_LSC_GRID_ROW);
	isp_ini_fill_lut("lsc0:reg_lsc_btbl1", (CVI_U16 *)runtime->mlsc_lut_attr.BGain,
			CVI_ISP_LSC_GRID_COL * CVI_ISP_LSC_GRID_ROW);

	return 0;
}

