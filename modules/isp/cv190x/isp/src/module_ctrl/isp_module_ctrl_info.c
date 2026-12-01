#include <string.h>

#include "isp_blc_ctrl.h"
#include "isp_ccm_ctrl.h"
#include "isp_drc_ctrl.h"
#include "isp_mlsc_ctrl.h"
#include "isp_rgbgamma_ctrl.h"
#include "isp_sts_ref.h"
#include "isp_sts_ctrl.h"

CVI_S32 isp_blc_ctrl_get_blc_info(VI_PIPE ViPipe, struct blc_info *info)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_blc_ctrl_runtime *runtime = _get_blc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	info->OffsetR = runtime->post_blc_attr[0].OffsetR;
	info->OffsetGr = runtime->post_blc_attr[0].OffsetGr;
	info->OffsetGb = runtime->post_blc_attr[0].OffsetGb;
	info->OffsetB = runtime->post_blc_attr[0].OffsetB;
	info->OffsetR2 = runtime->post_blc_attr[0].OffsetR2;
	info->OffsetGr2 = runtime->post_blc_attr[0].OffsetGr2;
	info->OffsetGb2 = runtime->post_blc_attr[0].OffsetGb2;
	info->OffsetB2 = runtime->post_blc_attr[0].OffsetB2;
	info->DgainR = runtime->post_blc_attr[0].DgainR;
	info->DgainGr = runtime->post_blc_attr[0].DgainGr;
	info->DgainGb = runtime->post_blc_attr[0].DgainGb;
	info->DgainB = runtime->post_blc_attr[0].DgainB;
	info->NgainR = runtime->post_blc_attr[0].NgainR;
	info->NgainGr = runtime->post_blc_attr[0].NgainGr;
	info->NgainGb = runtime->post_blc_attr[0].NgainGb;
	info->NgainB = runtime->post_blc_attr[0].NgainB;

	return ret;
}

CVI_S32 isp_ccm_ctrl_get_ccm_info(VI_PIPE ViPipe, struct ccm_info *info)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_ccm_ctrl_runtime *runtime = _get_ccm_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_CCM_ATTR_S *ccm_attr = NULL;

	isp_ccm_ctrl_get_ccm_attr(ViPipe, &ccm_attr);
	info->ccm_en = ccm_attr->Enable;
	for (CVI_U32 i = 0 ; i < 9 ; i++) {
		//info->CCM[i] = ISP_PRT_CAST_U16(runtime->ccm_param_out.CCM[0])[i];
		info->CCM[i] = runtime->ccm_attr.stManual.CCM[i];
	}

	return ret;
}

CVI_S32 isp_drc_ctrl_get_algo_info(VI_PIPE ViPipe, struct drc_algo_info *info)
{
	CVI_S32 ret = CVI_SUCCESS;
	ISP_DRC_STATISTICS_S *p_drc_sts = NULL;
	ISP_DCI_STATISTICS_S *p_dci_sts = NULL;
	ISP_RLSC_STATISTICS_S *p_rlsc_sts = NULL;
	struct isp_drc_ctrl_runtime *runtime = _get_drc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	isp_sts_ctrl_get_drc_sts(ViPipe, &p_drc_sts);
	isp_sts_ctrl_get_dci_sts(ViPipe, &p_dci_sts);
	isp_sts_ctrl_get_rlsc_sts(ViPipe, &p_rlsc_sts);

	info->drc_outbld_curve_l_lut = runtime->drc_param_out.reg_drc_outbld_curve_l_lut;
	info->drc_outbld_curve_r_lut = runtime->drc_param_out.reg_drc_outbld_curve_r_lut;

	if (p_drc_sts != NULL)
		info->drc_hist = (CVI_U32 *) ISP_PTR_CAST_VOID(ISP_PTR_CAST_PTR(p_drc_sts->hist));
	if (p_dci_sts != NULL)
		info->dci_hist = (CVI_U32 *) ISP_PTR_CAST_VOID(ISP_PTR_CAST_PTR(p_dci_sts->hist));
	if (p_rlsc_sts != NULL) {
		info->rlsc_hist_r = (CVI_U32 *) ISP_PTR_CAST_VOID(ISP_PTR_CAST_PTR(p_rlsc_sts->hist_r));
		info->rlsc_hist_g = (CVI_U32 *) ISP_PTR_CAST_VOID(ISP_PTR_CAST_PTR(p_rlsc_sts->hist_g));
		info->rlsc_hist_b = (CVI_U32 *) ISP_PTR_CAST_VOID(ISP_PTR_CAST_PTR(p_rlsc_sts->hist_b));
	}

	return ret;
}

CVI_S32 isp_mlsc_ctrl_get_mlsc_info(VI_PIPE ViPipe, struct mlsc_info *info)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mlsc_ctrl_runtime *runtime = _get_mlsc_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_MESH_SHADING_ATTR_S *mlsc_attr = NULL;

	isp_mlsc_ctrl_get_mesh_shading_attr(ViPipe, &mlsc_attr);

	if (mlsc_attr->Enable && !runtime->is_module_bypass) {
		info->lut_r = runtime->mlsc_lut_attr.RGain;
		info->lut_g = runtime->mlsc_lut_attr.GGain;
		info->lut_b = runtime->mlsc_lut_attr.BGain;
	} else {
		info->lut_r = runtime->unit_gain_table;
		info->lut_g = runtime->unit_gain_table;
		info->lut_b = runtime->unit_gain_table;
	}

	UNUSED(ViPipe);

	return ret;
}

// rgbgamma
/* Built-in gamma curves in 10-bit hardware LUT format (82 entries, no >> 2 needed). */
static const CVI_U16 gamma_table_set[GAMMA_ID_MAX][GAMMA_HW_LUT_NUM] = {
	{ // GAMMA_ID_DEFAULT_SDR
		   0,   23,   84,  157,  220,  272,  320,  362,  396,  424,  450,  473,  495,  516,  535,  553,
		 571,  588,  603,  617,  630,  643,  654,  665,  676,  687,  698,  707,  716,  725,  733,  741,
		 749,  757,  765,  773,  781,  788,  795,  802,  809,  816,  823,  829,  836,  842,  848,  854,
		 861,  867,  872,  878,  884,  890,  895,  901,  906,  911,  916,  922,  927,  932,  937,  942,
		 947,  951,  956,  961,  965,  970,  974,  979,  983,  988,  992,  997, 1001, 1006, 1011, 1015,
		1019, 1022
	},
	{ // GAMMA_ID_DEFAULT_WDR
	  /* kept for future WDR default curves; DEFAULT currently maps to SDR (GAM-10) */
		   0,   27,   48,   68,   86,  103,  120,  136,  152,  167,  182,  197,  211,  226,  240,  254,
		 268,  281,  295,  308,  322,  335,  348,  361,  374,  386,  399,  412,  424,  437,  449,  461,
		 474,  486,  498,  510,  522,  534,  546,  558,  569,  581,  593,  604,  616,  627,  639,  650,
		 662,  673,  684,  696,  707,  718,  729,  740,  751,  762,  774,  785,  796,  807,  818,  828,
		 839,  850,  861,  872,  882,  893,  904,  914,  925,  936,  946,  957,  967,  978,  988,  999,
		1009, 1020
	},
	{ // GAMMA_ID_SRGB
		   0,  116,  174,  217,  251,  281,  308,  332,  354,  375,  394,  413,  430,  447,  462,  477,
		 492,  506,  519,  533,  545,  558,  570,  581,  593,  604,  615,  626,  636,  646,  656,  666,
		 675,  685,  694,  703,  712,  721,  730,  738,  747,  755,  763,  771,  779,  787,  795,  803,
		 810,  818,  825,  832,  839,  847,  854,  861,  868,  874,  881,  888,  895,  901,  908,  914,
		 921,  927,  933,  939,  945,  951,  958,  964,  970,  975,  981,  987,  993,  999, 1004, 1010,
		1016, 1021
	},
	{ // GAMMA_ID_BYPASS
		   0,   13,   25,   38,   51,   63,   76,   88,  101,  114,  126,  139,  152,  164,  177,  189,
		 202,  215,  227,  240,  253,  265,  278,  290,  303,  316,  328,  341,  354,  366,  379,  392,
		 404,  417,  429,  442,  455,  467,  480,  493,  505,  518,  530,  543,  556,  568,  581,  594,
		 606,  619,  631,  644,  657,  669,  682,  695,  707,  720,  733,  745,  758,  770,  783,  796,
		 808,  821,  834,  846,  859,  871,  884,  897,  909,  922,  935,  947,  960,  972,  985,  998,
		1010, 1023
	}
};

/* Input position (12-bit domain) of an anchor node of the 82-point hardware LUT.
 * Nodes 0..64 map to input 0..2048 (step 32), nodes 65..80 map to input
 * 2176..4096 (step 128). Node 81 would be input 4224 and is unreachable.
 */
static CVI_U32 gamma_hw_lut_node_input(CVI_U32 node)
{
	if (node <= GAMMA_SEG1_END_IDX)
		return node * 32U;

	return 2176U + 128U * (node - (GAMMA_SEG1_END_IDX + 1U));
}

/* Expand the 82-point 10-bit hardware LUT to the 256-point 12-bit curve
 * (256-point index j corresponds to input 16 * j) with linear interpolation
 * between adjacent anchor nodes and round to nearest.
 */
static CVI_VOID gamma_hw_lut_to_curve(const CVI_U16 *hw_lut, CVI_U16 *curve)
{
	CVI_U32 node = 0;
	CVI_U32 j;

	for (j = 0; j < GAMMA_NODE_NUM; j++) {
		CVI_U32 input = j * 16U;
		CVI_U32 lo_in;
		CVI_U32 hi_in;
		CVI_U32 span;
		CVI_U32 val;

		/* Advance to the anchor pair bracketing 'input' (node 81 is unreachable) */
		while (((node + 2U) < GAMMA_HW_LUT_NUM) &&
		       (gamma_hw_lut_node_input(node + 1U) <= input))
			node++;

		lo_in = gamma_hw_lut_node_input(node);
		hi_in = gamma_hw_lut_node_input(node + 1U);

		if (hi_in > lo_in) {
			span = hi_in - lo_in;
			val = (CVI_U32)hw_lut[node] * 4U * (hi_in - input);
			val += (CVI_U32)hw_lut[node + 1U] * 4U * (input - lo_in);
			val = (val + (span / 2U)) / span;
		} else {
			val = (CVI_U32)hw_lut[node] * 4U;
		}

		if (val > 4095U)
			val = 4095U;

		curve[j] = (CVI_U16)val;
	}
}

CVI_S32 isp_rgbgamma_ctrl_get_hw_lut_by_type(const ISP_GAMMA_CURVE_TYPE_E curveType, CVI_U16 *lut)
{
	const CVI_U16 *gammaCurve = CVI_NULL;

	if (lut == CVI_NULL) {
		return CVI_FAILURE;
	}

	switch (curveType) {
	case ISP_GAMMA_CURVE_DEFAULT:
		gammaCurve = gamma_table_set[GAMMA_ID_DEFAULT_SDR];
		break;
	case ISP_GAMMA_CURVE_SRGB:
		gammaCurve = gamma_table_set[GAMMA_ID_SRGB];
		break;
	case ISP_GAMMA_CURVE_BYPASS:
		gammaCurve = gamma_table_set[GAMMA_ID_BYPASS];
		break;
	default:
		/* USER_DEFINE and out-of-range types have no built-in hardware LUT */
		return CVI_FAILURE;
	}

	memcpy(lut, gammaCurve, sizeof(CVI_U16) * GAMMA_HW_LUT_NUM);

	return CVI_SUCCESS;
}

CVI_S32 isp_rgbgamma_ctrl_get_gamma_curve_by_type(VI_PIPE ViPipe,
						  const ISP_GAMMA_CURVE_TYPE_E curveType,
						  CVI_U16 *curve)
{
	const ISP_GAMMA_ATTR_S *pstGammaAttr = CVI_NULL;
	CVI_U16 hw_lut[GAMMA_HW_LUT_NUM];

	if (curve == CVI_NULL || curveType < 0 || curveType >= ISP_GAMMA_CURVE_MAX) {
		return CVI_FAILURE;
	}

	switch (curveType) {
	case ISP_GAMMA_CURVE_DEFAULT:
	case ISP_GAMMA_CURVE_SRGB:
	case ISP_GAMMA_CURVE_BYPASS:
		if (isp_rgbgamma_ctrl_get_hw_lut_by_type(curveType, hw_lut) != CVI_SUCCESS)
			return CVI_FAILURE;

		gamma_hw_lut_to_curve(hw_lut, curve);
		return CVI_SUCCESS;
	case ISP_GAMMA_CURVE_USER_DEFINE:
	default:
		isp_rgbgamma_ctrl_get_gamma_attr(ViPipe, &pstGammaAttr);
		if (pstGammaAttr == CVI_NULL)
			return CVI_FAILURE;

		memcpy(curve, pstGammaAttr->Table, sizeof(CVI_U16) * GAMMA_NODE_NUM);
		break;
	}

	return CVI_SUCCESS;
}

CVI_S32 isp_rgbgamma_ctrl_get_real_gamma_lut(VI_PIPE ViPipe, CVI_U16 **pu16GammaLut)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_rgbgamma_ctrl_runtime *runtime = _get_rgbgamma_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	*pu16GammaLut = runtime->au16RealGamma;

	return ret;
}
