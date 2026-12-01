/*
 * Host-side unit test for the 2D by-ISO LUT layout transpose (phobos3 D1).
 * Self-contained: no SDK headers. Mirrors:
 *   - old kernel  : interpolate_iso_imp() in cv190x/isp/src/isp_interpolate.c
 *   - new kernel  : intrplt_line_u8/u16() Q16-weight core in the same file
 *   - INIT_A_LUT_T slice semantics in cv190x/isp/src/isp_param_default.c
 *   - INIT_LV_A_LUT_T slice semantics in the same file (by-LV 2D transpose rework)
 * Field table = plan appendix A (46 fields, 9 modules).
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint8_t CVI_U8;
typedef uint16_t CVI_U16;
typedef uint32_t CVI_U32;
typedef int32_t CVI_S32;
typedef int64_t CVI_S64;

#define ISO_NUM 16 /* ISP_AUTO_ISO_STRENGTH_NUM */
#define LV_NUM 21 /* ISP_AUTO_LV_NUM */
#define U6_LEN 5
#define MAX_LEN 256

static const CVI_U32 iso_lut[ISO_NUM] = {
	100,   200,    400,    800,   1600,   3200,    6400,   12800,
	25600, 51200, 102400, 204800, 409600, 819200, 1638400, 3276800
};

struct field_desc {
	const char *module;
	const char *name;
	int is_u16;
	int len;
};

/* appendix A: 46 fields */
static const struct field_desc fields[] = {
	{"bnr", "GussianKernelWt", 0, 10},
	{"bnr", "Filter1GaussianCurve", 1, 6},
	{"bnr", "Filter1LumaOffset", 1, 17},
	{"bnr", "Filter2GaussianCurve", 1, 6},
	{"bnr", "Filter2LumaOffset", 1, 17},
	{"ca", "YRatioLut", 1, 256},
	{"ca2", "Ca2In", 0, 6},
	{"ca2", "Ca2Out", 1, 6},
	{"cnr", "CnrByMotion", 0, 3},
	{"cnr", "SubImgNrRefCThrYDif", 0, 3},
	{"cnr", "SubImgNrRefCStrY", 0, 4},
	{"cnr", "SubImgNrRefCThrUVDif", 0, 3},
	{"cnr", "SubImgNrRefCStrUV", 0, 4},
	{"cnr", "SubImgNrDirFltThrY", 0, 5},
	{"cnr", "SubImgNrDirFltStrY", 0, 6},
	{"cnr", "SubImgNrDirFltThrU", 0, 5},
	{"cnr", "SubImgNrDirFltStrU", 0, 6},
	{"cnr", "SubImgNrDirFltThrV", 0, 5},
	{"cnr", "SubImgNrDirFltStrV", 0, 6},
	{"dpc", "DarkDefectThresh", 1, 5},
	{"dpc", "BrightDefectThresh", 1, 5},
	{"ldci", "LdciStrength", 0, 9},
	{"presharpen", "HueShtCtrl", 0, 33},
	{"presharpen", "SatShtGainIn", 0, 4},
	{"presharpen", "SatShtGainOut", 0, 4},
	{"presharpen", "LumaLowLut", 0, 8},
	{"presharpen", "LumaHighLut", 0, 8},
	{"presharpen", "EdgeLowLut", 0, 8},
	{"presharpen", "EdgeHighLut", 0, 8},
	{"sharpen", "NoiseLut", 0, 17},
	{"sharpen", "HueShtCtrl", 0, 33},
	{"sharpen", "SatShtGainIn", 0, 4},
	{"sharpen", "SatShtGainOut", 0, 4},
	{"tnr", "NoiseModelYA", 0, 8},
	{"tnr", "NoiseModelYB", 1, 8},
	{"tnr", "NoiseModelYStd", 1, 8},
	{"tnr", "NoiseModelUMean", 1, 8},
	{"tnr", "NoiseModelUStd", 1, 8},
	{"tnr", "NoiseModelVMean", 1, 8},
	{"tnr", "NoiseModelVStd", 1, 8},
	{"tnr", "NoiseModelYBase", 1, 8},
	{"tnr", "YnrFilterThr2DLut", 0, 4},
	{"tnr", "YnrFilterThr3DLut0", 0, 4},
	{"tnr", "YnrFilterThr3DLut1", 0, 4},
	{"tnr", "CnrFilterThr2DLut", 0, 4},
	{"tnr", "CnrFilterThr3DLut", 0, 4},
};
#define ARRAY_SIZE(arr) ((int)(sizeof(arr) / sizeof((arr)[0])))
#define FIELD_NUM ARRAY_SIZE(fields)

static uint32_t rnd_state = 0x12345678u;

static uint32_t rnd(void)
{
	uint32_t x = rnd_state;

	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	rnd_state = x;
	return x;
}

/* old layout [LEN][ISO_NUM], new layout [ISO_NUM][LEN], flat xlsx row list */
static CVI_U8 old8[MAX_LEN * ISO_NUM];
static CVI_U8 new8[ISO_NUM * MAX_LEN];
static CVI_U16 old16[MAX_LEN * ISO_NUM];
static CVI_U16 new16[ISO_NUM * MAX_LEN];
static CVI_U32 flat[MAX_LEN * (ISO_NUM + 1)];

/* old kernel: verbatim semantics of interpolate_iso_imp() */
static CVI_S32 interp_old(CVI_S32 v, CVI_S32 x0, CVI_S32 y0, CVI_S32 x1, CVI_S32 y1)
{
	if (v <= x0)
		return y0;
	if (v >= x1)
		return y1;
	if ((x1 - x0) == 0)
		return y0;
	return (CVI_S64)(y1 - y0) * (CVI_S64)(v - x0) / (x1 - x0) + y0;
}

/* new kernel core: Q16 pre-computed weight, mirrors intrplt_line_u8/u16 */
static CVI_S32 interp_line_new(CVI_S32 v, CVI_S32 x0, CVI_S32 x1, CVI_S32 idx1,
	CVI_S32 idx2, CVI_U32 len, int is_u16, CVI_U32 i)
{
	CVI_S32 y0, y1;
	CVI_S64 w;

	if (x1 == x0) {
		if (is_u16)
			return (CVI_S32)new16[idx1 * (CVI_S32)len + i];
		return (CVI_S32)new8[idx1 * (CVI_S32)len + i];
	}

	w = ((CVI_S64)(v - x0) << 16) / (x1 - x0);
	if (w < 0)
		w = 0;
	if (w > 65536)
		w = 65536;

	if (is_u16) {
		y0 = (CVI_S32)new16[idx1 * (CVI_S32)len + i];
		y1 = (CVI_S32)new16[idx2 * (CVI_S32)len + i];
	} else {
		y0 = (CVI_S32)new8[idx1 * (CVI_S32)len + i];
		y1 = (CVI_S32)new8[idx2 * (CVI_S32)len + i];
	}

	return y0 + (CVI_S32)(((CVI_S64)(y1 - y0) * w) >> 16);
}

/* replicate INTERPOLATE_INDEX_UPDATE for the iso axis */
static void iso_lookup(CVI_S32 v, CVI_S32 *idx1, CVI_S32 *idx2, CVI_S32 *x0, CVI_S32 *x1)
{
	CVI_U32 upper;

	for (upper = 0; upper < ISO_NUM - 1; upper++) {
		if ((CVI_U32)v <= iso_lut[upper])
			break;
	}
	*idx2 = (CVI_S32)upper;
	*idx1 = (upper > 0) ? (CVI_S32)(upper - 1) : 0;
	*x0 = (CVI_S32)iso_lut[*idx1];
	*x1 = (CVI_S32)iso_lut[*idx2];
}

/* INIT_A_LUT_T slice semantics simulation */
static void init_a_lut_t_sim(const CVI_U32 *flat, CVI_U32 len,
	CVI_U32 *manual, CVI_U32 *auto_new /* [ISO_NUM][len] */)
{
	for (CVI_U32 i = 0; i < len; i++) {
		manual[i] = flat[i * (ISO_NUM + 1)];
		for (CVI_U32 x = 0; x < ISO_NUM; x++)
			auto_new[x * len + i] = flat[i * (ISO_NUM + 1) + 1 + x];
	}
}

/* INIT_LV_A_LUT_T slice semantics simulation (by-LV 2D, row = 1 manual + 21 LV) */
static void init_lv_a_lut_t_sim(const CVI_U32 *lv_flat, CVI_U32 len,
	CVI_U32 *manual, CVI_U32 *auto_new /* [LV_NUM][len] */)
{
	for (CVI_U32 i = 0; i < len; i++) {
		manual[i] = lv_flat[i * (LV_NUM + 1)];
		for (CVI_U32 x = 0; x < LV_NUM; x++)
			auto_new[x * len + i] = lv_flat[i * (LV_NUM + 1) + 1 + x];
	}
}

static CVI_U32 fail_cnt;
static CVI_U32 pass_cnt;

#define CHECK(cond, fmt, ...) \
do { \
	if (cond) { \
		pass_cnt++; \
	} else { \
		fail_cnt++; \
		if (fail_cnt <= 20) \
			printf("FAIL %s:%d: " fmt "\n", __func__, __LINE__, ##__VA_ARGS__); \
	} \
} while (0)

/* value generator: deterministic pseudo random + forced boundary values */
static CVI_U32 gen_val(CVI_U32 max_val, CVI_U32 i, CVI_U32 x, int neg_slope)
{
	if (((i * 7 + x * 3) & 15) == 0)
		return neg_slope ? max_val : 0;
	if (((i * 7 + x * 3) & 15) == 1)
		return neg_slope ? 0 : max_val;
	return rnd() % (max_val + 1);
}

static void fill_tables(const struct field_desc *f, CVI_U32 max_val, int neg_slope)
{
	for (CVI_U32 i = 0; i < (CVI_U32)f->len; i++) {
		for (CVI_U32 x = 0; x < ISO_NUM; x++) {
			CVI_U32 v = gen_val(max_val, i, x, neg_slope);

			if (f->is_u16) {
				old16[i * ISO_NUM + x] = (CVI_U16)v;
				new16[x * f->len + i] = (CVI_U16)v;
			} else {
				old8[i * ISO_NUM + x] = (CVI_U8)v;
				new8[x * f->len + i] = (CVI_U8)v;
			}
			flat[i * (ISO_NUM + 1) + 1 + x] = v;
		}
		flat[i * (ISO_NUM + 1)] = gen_val(max_val, i, ISO_NUM, neg_slope);
	}
}

static CVI_U32 get_old(const struct field_desc *f, CVI_U32 i, CVI_U32 x)
{
	return f->is_u16 ? (CVI_U32)old16[i * ISO_NUM + x]
			 : (CVI_U32)old8[i * ISO_NUM + x];
}

static CVI_U32 get_new(const struct field_desc *f, CVI_U32 x, CVI_U32 i)
{
	return f->is_u16 ? (CVI_U32)new16[x * f->len + i]
			 : (CVI_U32)new8[x * f->len + i];
}

static void run_field(const struct field_desc *f, CVI_U32 max_val, int neg_slope)
{
	CVI_U32 sim_manual[MAX_LEN];
	CVI_U32 sim_auto[ISO_NUM * MAX_LEN];

	fill_tables(f, max_val, neg_slope);

	/* U1: dual layout equivalence */
	for (CVI_U32 i = 0; i < (CVI_U32)f->len; i++)
		for (CVI_U32 x = 0; x < ISO_NUM; x++)
			CHECK(get_old(f, i, x) == get_new(f, x, i),
				"%s.%s U1 old[%u][%u]!=new[%u][%u]", f->module, f->name, i, x, x, i);

	/* U2: INIT_A_LUT_T slice semantics vs U1 layouts */
	init_a_lut_t_sim(flat, f->len, sim_manual, sim_auto);
	for (CVI_U32 i = 0; i < (CVI_U32)f->len; i++) {
		CHECK(sim_manual[i] == flat[i * (ISO_NUM + 1)],
			"%s.%s U2 manual[%u]", f->module, f->name, i);
		for (CVI_U32 x = 0; x < ISO_NUM; x++)
			CHECK(sim_auto[x * f->len + i] == get_new(f, x, i),
				"%s.%s U2 auto[%u][%u]", f->module, f->name, x, i);
	}
}

/* U3/U4/U5: old kernel on old layout vs new kernel on new layout */
static void run_interp_case(const struct field_desc *f, CVI_U32 max_val, int neg_slope,
	CVI_S32 v, int exact_required)
{
	CVI_S32 idx1, idx2, x0, x1;

	fill_tables(f, max_val, neg_slope);
	iso_lookup(v, &idx1, &idx2, &x0, &x1);

	for (CVI_U32 i = 0; i < (CVI_U32)f->len; i++) {
		CVI_S32 o = interp_old(v, x0, (CVI_S32)get_old(f, i, idx1),
			x1, (CVI_S32)get_old(f, i, idx2));
		CVI_S32 n = interp_line_new(v, x0, x1, idx1, idx2, (CVI_U32)f->len,
			f->is_u16, i);
		CVI_S32 d = n - o;

		if (d < 0)
			d = -d;
		if (exact_required)
			CHECK(d == 0, "%s.%s v=%d i=%u old=%d new=%d", f->module, f->name, v, i, o, n);
		else
			CHECK(d <= 1, "%s.%s v=%d i=%u old=%d new=%d", f->module, f->name, v, i, o, n);
	}
}

static void run_degenerate(const struct field_desc *f, CVI_U32 max_val)
{
	/* single point degenerate: x1 == x0, idx1 == idx2 == k -> whole-row copy */
	CVI_S32 k = 5;
	CVI_S32 xv = (CVI_S32)iso_lut[k];

	fill_tables(f, max_val, 0);
	for (CVI_U32 i = 0; i < (CVI_U32)f->len; i++) {
		CVI_S32 o = interp_old(xv, xv, (CVI_S32)get_old(f, i, k),
			xv, (CVI_S32)get_old(f, i, k));
		CVI_S32 n = interp_line_new(xv, xv, xv, k, k, (CVI_U32)f->len,
			f->is_u16, i);

		CHECK(o == n && n == (CVI_S32)get_new(f, k, i),
			"%s.%s degenerate i=%u old=%d new=%d", f->module, f->name, i, o, n);
	}
}

/* U6: INIT_LV_A_LUT_T slice semantics, len=5, 21-dim LV axis.
 * Value-count negative case is compile-time (_Static_assert) and is omitted.
 */
static void run_lv_lut_slice(void)
{
	static CVI_U32 lv_flat[U6_LEN * (LV_NUM + 1)];
	static CVI_U32 truth_auto[LV_NUM * U6_LEN]; /* stAuto[x][i], independent index */
	static CVI_U32 sim_manual[U6_LEN];
	static CVI_U32 sim_auto[LV_NUM * U6_LEN];

	/* injective fill: value == flat source index, any mis-slice must fail */
	for (CVI_U32 i = 0; i < U6_LEN; i++) {
		lv_flat[i * (LV_NUM + 1)] = i * (LV_NUM + 1);
		for (CVI_U32 x = 0; x < LV_NUM; x++) {
			CVI_U32 v = i * (LV_NUM + 1) + 1 + x;

			lv_flat[i * (LV_NUM + 1) + 1 + x] = v;
			truth_auto[x * U6_LEN + i] = v;
		}
	}

	init_lv_a_lut_t_sim(lv_flat, U6_LEN, sim_manual, sim_auto);

	for (CVI_U32 i = 0; i < U6_LEN; i++) {
		CHECK(sim_manual[i] == lv_flat[i * (LV_NUM + 1)], "U6 inj manual[%u]", i);
		for (CVI_U32 x = 0; x < LV_NUM; x++)
			CHECK(sim_auto[x * U6_LEN + i] == truth_auto[x * U6_LEN + i],
				"U6 inj auto[%u][%u] got=%u want=%u", x, i,
				sim_auto[x * U6_LEN + i], truth_auto[x * U6_LEN + i]);
	}

	/* random fill round */
	for (CVI_U32 i = 0; i < U6_LEN; i++) {
		lv_flat[i * (LV_NUM + 1)] = rnd() % 65536;
		for (CVI_U32 x = 0; x < LV_NUM; x++) {
			CVI_U32 v = rnd() % 65536;

			lv_flat[i * (LV_NUM + 1) + 1 + x] = v;
			truth_auto[x * U6_LEN + i] = v;
		}
	}
	init_lv_a_lut_t_sim(lv_flat, U6_LEN, sim_manual, sim_auto);
	for (CVI_U32 i = 0; i < U6_LEN; i++) {
		CHECK(sim_manual[i] == lv_flat[i * (LV_NUM + 1)], "U6 rnd manual[%u]", i);
		for (CVI_U32 x = 0; x < LV_NUM; x++)
			CHECK(sim_auto[x * U6_LEN + i] == truth_auto[x * U6_LEN + i],
				"U6 rnd auto[%u][%u]", x, i);
	}
}

int main(void)
{
	printf("field table: %d fields (expect 46)\n", FIELD_NUM);
	if (FIELD_NUM != 46) {
		printf("FAIL: field table size != 46\n");
		return 1;
	}

	/* U1 + U2 over all fields, flat and negative slope */
	for (int fi = 0; fi < FIELD_NUM; fi++) {
		CVI_U32 max_val = fields[fi].is_u16 ? 4095 : 255;

		run_field(&fields[fi], max_val, 0);
		run_field(&fields[fi], max_val, 1);
	}
	printf("U1/U2 done\n");

	/* U3: grid points bit-exact */
	for (int fi = 0; fi < FIELD_NUM; fi++) {
		CVI_U32 max_val = fields[fi].is_u16 ? 4095 : 255;

		for (int k = 0; k < ISO_NUM; k++) {
			run_interp_case(&fields[fi], max_val, 0, (CVI_S32)iso_lut[k], 1);
			run_interp_case(&fields[fi], max_val, 1, (CVI_S32)iso_lut[k], 1);
		}
	}
	printf("U3 grid done\n");

	/* U3: mid-interval, |diff| <= 1 */
	for (int fi = 0; fi < FIELD_NUM; fi++) {
		CVI_U32 max_val = fields[fi].is_u16 ? 4095 : 255;

		for (int k = 1; k < ISO_NUM - 1; k++) {
			CVI_S32 mid = ((CVI_S32)iso_lut[k] + (CVI_S32)iso_lut[k + 1]) / 2 + 37;

			run_interp_case(&fields[fi], max_val, 0, mid, 0);
			run_interp_case(&fields[fi], max_val, 1, mid, 0);
		}
	}
	printf("U3 mid done\n");

	/* U3: out of range / clamp, bit-exact */
	for (int fi = 0; fi < FIELD_NUM; fi++) {
		CVI_U32 max_val = fields[fi].is_u16 ? 4095 : 255;

		run_interp_case(&fields[fi], max_val, 0, 50, 1); /* below lut[0] */
		run_interp_case(&fields[fi], max_val, 0, 5000000, 1); /* above lut[15] */
	}
	printf("U3 clamp done\n");

	/* U3: single point degenerate, whole-row copy */
	for (int fi = 0; fi < FIELD_NUM; fi++) {
		CVI_U32 max_val = fields[fi].is_u16 ? 4095 : 255;

		run_degenerate(&fields[fi], max_val);
	}
	printf("U3 degenerate done\n");

	/* U4: monotone 0..max ramps (both directions), mid interval, |diff| <= 1 */
	for (int fi = 0; fi < FIELD_NUM; fi++) {
		CVI_U32 max_val = fields[fi].is_u16 ? 4095 : 255;
		CVI_S32 idx1, idx2, x0, x1;
		CVI_S32 mid = ((CVI_S32)iso_lut[7] + (CVI_S32)iso_lut[8]) / 2 + 101;

		iso_lookup(mid, &idx1, &idx2, &x0, &x1);
		for (int dir = 0; dir < 2; dir++) {
			for (CVI_U32 i = 0; i < (CVI_U32)fields[fi].len; i++)
				for (CVI_U32 x = 0; x < ISO_NUM; x++) {
					CVI_U32 pos = x * 255 / (ISO_NUM - 1);

					if (dir)
						pos = 255 - pos;
					if (fields[fi].is_u16) {
						old16[i * ISO_NUM + x] = (CVI_U16)(pos * (max_val / 255));
						new16[x * fields[fi].len + i] = old16[i * ISO_NUM + x];
					} else {
						old8[i * ISO_NUM + x] = (CVI_U8)(pos * (max_val / 255));
						new8[x * fields[fi].len + i] = old8[i * ISO_NUM + x];
					}
				}
			for (CVI_U32 i = 0; i < (CVI_U32)fields[fi].len; i++) {
				CVI_S32 o = interp_old(mid, x0, (CVI_S32)get_old(&fields[fi], i, idx1),
					x1, (CVI_S32)get_old(&fields[fi], i, idx2));
				CVI_S32 n = interp_line_new(mid, x0, x1, idx1, idx2,
					(CVI_U32)fields[fi].len, fields[fi].is_u16, i);
				CVI_S32 d = n - o;

				if (d < 0)
					d = -d;
				CHECK(d <= 1, "%s.%s U4 ramp dir=%d i=%u old=%d new=%d",
					fields[fi].module, fields[fi].name, dir, i, o, n);
			}
		}
	}
	printf("U4 done\n");

	/* U5: random iso workload over all fields (32 rounds) */
	for (int round = 0; round < 32; round++) {
		for (int fi = 0; fi < FIELD_NUM; fi++) {
			CVI_U32 max_val = fields[fi].is_u16 ? 4095 : 255;
			CVI_S32 v = (CVI_S32)(rnd() % 4000000u);
			int exact = 0;
			CVI_S32 idx1, idx2, x0, x1;

			iso_lookup(v, &idx1, &idx2, &x0, &x1);
			if (v <= x0 || v >= x1)
				exact = 1; /* clamp path must be bit-exact */
			run_interp_case(&fields[fi], max_val, round & 1, v, exact);
		}
	}
	printf("U5 done\n");

	/* U6: INIT_LV_A_LUT_T slice semantics (by-LV 2D transpose) */
	run_lv_lut_slice();
	printf("U6 done\n");

	printf("total checks: %u, failed: %u\n", pass_cnt, fail_cnt);
	if (fail_cnt != 0) {
		printf("RESULT: FAIL\n");
		return 1;
	}
	printf("RESULT: PASS\n");
	return 0;
}
