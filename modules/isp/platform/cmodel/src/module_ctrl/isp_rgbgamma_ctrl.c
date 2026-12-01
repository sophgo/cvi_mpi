
#include "isp_module_ctrl_ini.h"

/* Hardware LUT: 82 entries, piecewise mapping from 256-point source */
#define GAMMA_HW_LUT_NUM	(82)
#define GAMMA_SEG1_END_IDX	(64)
#define GAMMA_SEG2_INTERVALS	(17)

CVI_S32 isp_gamma_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	struct isp_rgbgamma_ctrl_runtime *runtime = _get_rgbgamma_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_GAMMA_ATTR_S *gamma_attr = NULL;

	isp_rgbgamma_ctrl_get_gamma_attr(ViPipe, &gamma_attr);

	/* Downsample 256-point gamma to hardware LUT */
	int *lut = calloc(1, GAMMA_HW_LUT_NUM * sizeof(int));

	/* Segment 1: lut[0..SEG1_END] covers input 0..2048, src step = 2 */
	for (int i = 0; i <= GAMMA_SEG1_END_IDX; i++) {
		lut[i] = runtime->au16RealGamma[i * 2];
	}

	/* Segment 2: lut[SEG1_END+1..HW_LUT_NUM-1] covers input 2048..4095, src step ≈ 7.5
	 * Precomputed interpolation coefficients: src_lo[j] = floor(128 + j*127/SEG2_INTERVALS),
	 * frac[j] = (j*127) % SEG2_INTERVALS
	 */
	static const CVI_U8 src_lo_tab[GAMMA_SEG2_INTERVALS + 1] = {
		128, 135, 142, 150, 157, 165, 172, 180, 187,
		195, 202, 210, 217, 225, 232, 240, 247, 255,
	};
	static const CVI_U8 frac_tab[GAMMA_SEG2_INTERVALS + 1] = {
		0, 8, 16, 7, 15, 6, 14, 5, 13,
		4, 12, 3, 11, 2, 10, 1, 9, 0,
	};
	for (int i = GAMMA_SEG1_END_IDX + 1; i < GAMMA_HW_LUT_NUM; i++) {
		int j = i - GAMMA_SEG1_END_IDX;
		CVI_U8 lo_idx = src_lo_tab[j];
		CVI_U8 frac = frac_tab[j];
		CVI_U8 hi_idx = lo_idx + (frac ? 1 : 0);
		int lo = runtime->au16RealGamma[lo_idx];
		int hi = runtime->au16RealGamma[hi_idx];
		lut[i] = (lo * (GAMMA_SEG2_INTERVALS - frac) + hi * frac + GAMMA_SEG2_INTERVALS / 2) / GAMMA_SEG2_INTERVALS;
	}
	lut[GAMMA_HW_LUT_NUM - 1] = MAX_GAMMA_LUT_VALUE;

	// rtl: 12bit, but cmodel 10bit!
	for (int i = 0; i < GAMMA_HW_LUT_NUM; ++i) {
		lut[i] = lut[i] >> 2;
	}

	// rgbgamma
	isp_ini_fill_section("rgbgamma");
	isp_ini_fill_value("rgbgamma:reg_gamma_enable", (CVI_U8)gamma_attr->Enable);
	isp_ini_fill_lut("rgbgamma:reg_gamma_lut", lut, GAMMA_HW_LUT_NUM);

	free(lut);
	lut = NULL;

	return CVI_SUCCESS;
}

