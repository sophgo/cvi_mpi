#ifndef _ISP_ALGO_LSC_CALI_H_
#define _ISP_ALGO_LSC_CALI_H_

#include <stdint.h>

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

int isp_algo_lsc_calibration(uint16_t *raw_image, int width, int height, int bayer_id,
	int num_knot_y, int num_knot_x, int calib_flag, int fisheye_flag,
	int ob_rr, int ob_gr, int ob_gb, int ob_bb,
	int *center_x, int *center_y, int *radius, int *norm,
	int *lsc_r_gain,
	int *lsc_g_gain,
	int *lsc_b_gain,
	int *lsc_radius_gain);

/* v2: calib_flag controls step branching (BLC step1/step2, MLSC, RLSC) */
int isp_algo_lsc_verify_v2(uint16_t *raw_image, int width, int height, int bayer_id,
		int num_knot_x, int num_knot_y, int calib_flag,
		int ob_rr, int ob_gr, int ob_gb, int ob_bb,
		float blc_rr_gain, float blc_gr_gain, float blc_gb_gain, float blc_bb_gain,
		int center_x, int center_y, int radius, int norm,
		int *lsc_r_gain,
		int *lsc_g_gain,
		int *lsc_b_gain,
		int *lsc_radius_gain,
		uint16_t *lsc_raw_image,
		uint16_t *rlsc_raw_image);

/* cpp version: simple BLC → MLSC → RLSC, no calib_flag branching */
int isp_algo_lsc_verify_v1(uint16_t *raw_image, int width, int height, int bayer_id,
		int num_knot_x, int num_knot_y, int calib_flag,
		int ob_rr, int ob_gr, int ob_gb, int ob_bb,
		float blc_rr_gain, float blc_gr_gain, float blc_gb_gain, float blc_bb_gain,
		int center_x, int center_y, int radius, int norm,
		int *lsc_r_gain,
		int *lsc_g_gain,
		int *lsc_b_gain,
		int *lsc_radius_gain,
		uint16_t *lsc_raw_image,
		uint16_t *rlsc_raw_image);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_ALGO_LSC_CALI_H_
