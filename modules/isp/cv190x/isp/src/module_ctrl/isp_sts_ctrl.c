/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_sts_ctrl.c
 * Description:
 *
 */

#include <unistd.h>
#include <string.h>

#include "cvi_sys.h"
#include "cvi_isp.h"
#include "cvi_awb.h"
#include "isp_debug.h"
#include "isp_main_local.h"
#include "isp_ioctl.h"
#include "isp_tun_buf_ctrl.h"
#include "isp_sts_ctrl.h"
#include "isp_mgr_buf.h"

#define AE_UNIT_SIZE 4
#define LINE_LENGTH 64

#define STATISTIC_MAX_SUM ((1 << 10) - 1)
#define AE_STS_DIV_MGC 4194304
#define AE_STS_DIV_WIDTH (13)
#define AE_STS_DIV_MAX ((1 << AE_STS_DIV_WIDTH) - 1)

//-----------------------------------------------------------------------------
//  statistics configuration
//-----------------------------------------------------------------------------
static CVI_S32 isp_sts_ctrl_set_ae_cfg(VI_PIPE ViPipe);
static CVI_S32 isp_sts_ctrl_set_af_cfg(VI_PIPE ViPipe);
//-----------------------------------------------------------------------------
//  statistics unpack
//-----------------------------------------------------------------------------
static CVI_S32 isp_sts_ctrl_set_ae_sts(VI_PIPE ViPipe);
static CVI_S32 isp_sts_ctrl_unpack_ae_sts(VI_PIPE ViPipe, CVI_VOID *sts_in,
	CVI_VOID *ae_sts_out, CVI_VOID *awb_sts_out, ISP_CHANNEL_LIST_E chn, CVI_U32 ae_max);

static CVI_S32 isp_sts_ctrl_unpack_ae_hist_sts(VI_PIPE ViPipe, CVI_VOID *sts_ign, CVI_VOID *sts_out,
	ISP_CHANNEL_LIST_E chn, CVI_U32 ae_max);

static CVI_S32 isp_sts_ctrl_set_af_sts(VI_PIPE ViPipe);
static CVI_S32 isp_sts_ctrl_unpack_af_sts(VI_PIPE ViPipe, CVI_VOID *sts_in, CVI_VOID *sts_out);

static CVI_S32 isp_sts_ctrl_set_dci_sts(VI_PIPE ViPipe);
static CVI_S32 isp_sts_ctrl_set_rlsc_sts(VI_PIPE ViPipe);
static CVI_S32 isp_sts_ctrl_set_mo_sts(VI_PIPE ViPipe, CVI_U32 sts_idx);
static void isp_sts_ctrl_set_3aCfg_default(VI_PIPE ViPipe);
static CVI_S32 _isp_sts_ctrl_get_idx(VI_PIPE ViPipe, CVI_U32 id, CVI_U32 *idx);
static CVI_S32 _isp_sts_ctrl_put_idx(VI_PIPE ViPipe, CVI_U32 id);
static CVI_S32 _isp_sts_ctrl_mmap(VI_PIPE ViPipe);
static CVI_S32 _isp_sts_ctrl_invalid_cache(CVI_U64 U64PhyAddr, CVI_U8 *pVirAddr, CVI_U32 size);
static CVI_S32 _isp_sts_ctrl_mmap_get_paddr(VI_PIPE ViPipe);
static CVI_S32 _isp_sts_ctrl_mmap_get_vaddr(VI_PIPE ViPipe);
static CVI_S32 _isp_sts_ctrl_munmap(VI_PIPE ViPipe);
static CVI_S32 isp_sts_ctrl_ready(VI_PIPE ViPipe);
CVI_U32 g_isp_sts_la_se_max = 0;

CVI_S32 isp_sts_ctrl_init(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;

	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = CVI_NULL;

	isp_mgr_buf_get_sts_ctrl_runtime_addr(ViPipe, (CVI_VOID *) &runtime);
	*runtime_ptr = runtime;

	if (!runtime->initialized) {
		isp_sts_ctrl_set_3aCfg_default(ViPipe);
		memset(runtime, 0, sizeof(struct isp_sts_ctrl_runtime));

		isp_sts_ctrl_set_ae_cfg(ViPipe);
		// isp_sts_ctrl_set_af_cfg(ViPipe);
	}

	runtime->initialized = CVI_TRUE;

	return ret;
}

CVI_S32 isp_sts_ctrl_exit(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	ret = _isp_sts_ctrl_munmap(ViPipe);

	runtime->initialized = CVI_FALSE;
	runtime->mapped = CVI_FALSE;

	return ret;
}

CVI_S32 isp_sts_ctrl_set_pre_idx(VI_PIPE ViPipe, CVI_U8 stt_idx)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	runtime->pre_sts_idx = stt_idx;

	return ret;
}

CVI_S32 isp_sts_ctrl_set_post_idx(VI_PIPE ViPipe, CVI_U8 stt_idx)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	runtime->post_sts_idx = stt_idx;

	return ret;
}

CVI_S32 isp_sts_ctrl_pre_fe_eof(VI_PIPE ViPipe, CVI_U32 frame_cnt)
{
	CVI_S32 ret = CVI_SUCCESS;

	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	// if can get buffer only after streaming on
	if (runtime->mapped == CVI_FALSE) {
		_isp_sts_ctrl_mmap(ViPipe);
		runtime->mapped = CVI_TRUE;
	}

	runtime->pre_frame_cnt = frame_cnt;

	if (isp_sts_ctrl_ready(ViPipe) != CVI_SUCCESS)
		return CVI_FAILURE;

	_isp_sts_ctrl_get_idx(ViPipe, VI_IOCTL_STS_GET, &(runtime->pre_sts_idx));

	_isp_sts_ctrl_put_idx(ViPipe, VI_IOCTL_STS_PUT);

	return ret;
}

CVI_S32 isp_sts_ctrl_post_eof(VI_PIPE ViPipe, CVI_U32 frame_cnt)
{
	ISP_LOG_DEBUG("%d(%d)+\n", ViPipe, frame_cnt);

	CVI_S32 ret = CVI_SUCCESS;

	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}
	//
	// TODO: for the case that raw replay in the be
	if (runtime->mapped == CVI_FALSE) {
		_isp_sts_ctrl_mmap(ViPipe);
		runtime->mapped = CVI_TRUE;
	}

	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	runtime->post_frame_cnt = frame_cnt;

	if (isp_sts_ctrl_ready(ViPipe) != CVI_SUCCESS) {
		return CVI_FAILURE;
	}

	_isp_sts_ctrl_get_idx(ViPipe, VI_IOCTL_POST_STS_GET, &(runtime->post_sts_idx));

	// TNR MO motion map snapshot (no-op while the daemon-side gate
	// runtime->bMoSnapEn is off, or while the kernel did not set up the
	// mo buffer, i.e. 3DNR off)
	isp_sts_ctrl_set_mo_sts(ViPipe, runtime->post_sts_idx);

	if (pstIspCtx->ispProcCtrl.u32AFStatIntvl) {
		if ((runtime->pre_frame_cnt % pstIspCtx->ispProcCtrl.u32AFStatIntvl) == 0) {
			isp_sts_ctrl_set_af_sts(ViPipe);
		}
	}

	if (pstIspCtx->ispProcCtrl.u32AEStatIntvl) {
		if ((runtime->pre_frame_cnt % pstIspCtx->ispProcCtrl.u32AEStatIntvl) == 0) {
			isp_sts_ctrl_set_ae_sts(ViPipe);
		}
	}

	isp_sts_ctrl_set_rlsc_sts(ViPipe);
	isp_sts_ctrl_set_dci_sts(ViPipe);

	_isp_sts_ctrl_put_idx(ViPipe, VI_IOCTL_POST_STS_PUT);

	isp_sts_ctrl_set_ae_cfg(ViPipe);

	isp_sts_ctrl_set_af_cfg(ViPipe);

	return ret;
}

//-----------------------------------------------------------------------------
//  statistics unpack
//-----------------------------------------------------------------------------
static CVI_S32 isp_sts_ctrl_set_ae_sts(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct sop_isp_sts_mem *sts_mem = &runtime->sts_mem[runtime->post_sts_idx];
	struct sop_vip_memblock *ae_sts[2] = {
		&sts_mem->ae_le,
		&sts_mem->ae_se
	};

	ISP_AE_STATISTICS_COMPAT_S *ae_sts_out = &(runtime->ae_sts);
	ISP_WB_STATISTICS_S *awb_sts = (ISP_WB_STATISTICS_S *)&(runtime->awb_sts);

	// reference the mars3 AE APN
	// block sts, each value is 16 bits
	// R0, G0, B0, G0_Over, R1, G1, B1, G1_Over, R2, G2, B2, G2_Over ....
	// hist R sts, each value is 32 bits
	// R0, R1, ..., R255
	// hist G sts, each value is 32 bits
	// G0, G1, ..., G255
	// hist B sts, each value is 32 bits
	// B0, B1, ..., B255
	CVI_U32 hist_ofs = AE_ZONE_COLUMN * AE_ZONE_ROW * 4 * 2;


	for (CVI_U32 chn = 0; chn < ISP_CHANNEL_MAX_NUM; chn++) {
		if (ae_sts[chn]->vir_addr && ae_sts_out) {
			_isp_sts_ctrl_invalid_cache(ae_sts[chn]->phy_addr, ae_sts[chn]->vir_addr, ae_sts[chn]->size);
			/*
			if (access("dump_ae", F_OK) == 0) {
				ISP_LOG_ERR("dump ae %d\n", chn);
				char dump_file_name[32] = { 0 };
				snprintf(dump_file_name, sizeof(dump_file_name), "ae_%d.bin", chn);
				FILE *fp = fopen(dump_file_name, "wb");
				if (fp) {
					fwrite(ae_sts[chn]->vir_addr, ae_sts[chn]->size, 1, fp);
					fclose(fp);
					ISP_LOG_ERR("dump ae %d to %s\n", chn, dump_file_name);
				}
				//system("sync;rm -rf dump_ae");
			}
			*/
			isp_sts_ctrl_unpack_ae_sts(ViPipe, ae_sts[chn]->vir_addr, ae_sts_out, awb_sts, chn, 0);
			isp_sts_ctrl_unpack_ae_hist_sts(ViPipe, (ae_sts[chn]->vir_addr + hist_ofs), ae_sts_out, chn, 0);
		}
	}

	return ret;
}

static CVI_S32 isp_sts_ctrl_unpack_ae_sts(VI_PIPE ViPipe, CVI_VOID *sts_in,
	CVI_VOID *ae_sts_out, CVI_VOID *awb_sts_out, ISP_CHANNEL_LIST_E chn, CVI_U32 ae_max)
{
	typedef struct {
		uint16_t g_over;
		uint16_t b;
		uint16_t g;
		uint16_t r;
	} ae_block_unit_s;

	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_U8 win_num_col = AE_ZONE_COLUMN;
	CVI_U8 win_num_row = AE_ZONE_ROW;
	ISP_AE_STATISTICS_COMPAT_S *ae_sts = (ISP_AE_STATISTICS_COMPAT_S *)ae_sts_out;
	ae_block_unit_s *p_block_unit = (ae_block_unit_s *) sts_in;
	ISP_WB_STATISTICS_S *awb_sts = (ISP_WB_STATISTICS_S *)awb_sts_out;
	CVI_U64 sum_r, sum_g, sum_b;

	/*
	if (access("dump_ae", F_OK) == 0) {
		printf("block: %d, %d, %d, %d\n", p_block_unit->r, p_block_unit->g, p_block_unit->b, p_block_unit->g_over);
		system("sync;rm -rf dump_ae");
	}
	*/

	sum_r = sum_g = sum_b = 0;
	for (CVI_U8 ridx = 0; ridx < win_num_row; ridx++) {
		for (CVI_U8 cidx = 0; cidx < win_num_col; cidx++) {
			/* DMA writes in 128-bit units; for each adjacent pair of blocks
			 * the column order is swapped in memory. That is, block(2n+1)
			 * resides at the lower address and block(2n) at the higher
			 * address — correct this by using `cidx ^ 1`.
			 */
			ae_block_unit_s *unit = p_block_unit + ridx * win_num_col + (cidx ^ 1);
			CVI_U16 r = unit->r;
			CVI_U16 g = unit->g;
			CVI_U16 b = unit->b;

			if (runtime->out_of_ae_sts_div_bit > 0) {
				b <<= runtime->out_of_ae_sts_div_bit;
				g <<= runtime->out_of_ae_sts_div_bit;
				r <<= runtime->out_of_ae_sts_div_bit;
			}

			CVI_U16 *p_sts = (CVI_U16 *)&(
				ae_sts->aeStat3[ae_max]
					.au16ZoneAvg[chn][ridx][cidx][0]);

			p_sts[0] = b;
			p_sts[1] = g;
			p_sts[2] = g;
			p_sts[3] = r;

			CVI_U16 block_idx = ridx * win_num_col + cidx;

			awb_sts->au16ZoneAvgR[chn][block_idx] = r;
			awb_sts->au16ZoneAvgG[chn][block_idx] = g;
			awb_sts->au16ZoneAvgB[chn][block_idx] = b;

			sum_r += r;
			sum_g += g;
			sum_b += b;
		}
	}

	//ae_sts->aeStat1[ae_max].u32PixelCount[chn] = xxx;
	//ae_sts->aeStat1[ae_max].u32PixelWeight[chn] = xxx;

	ae_sts->aeStat2[ae_max].u16GlobalAvgB[chn] = sum_r / AE_ZONE_NUM;
	ae_sts->aeStat2[ae_max].u16GlobalAvgGr[chn] =
	ae_sts->aeStat2[ae_max].u16GlobalAvgGb[chn] = sum_g / AE_ZONE_NUM;
	ae_sts->aeStat2[ae_max].u16GlobalAvgR[chn] = sum_b / AE_ZONE_NUM;

	awb_sts->u16GlobalR[chn] = sum_r / AWB_ZONE_NUM;
	awb_sts->u16GlobalG[chn] = sum_g / AWB_ZONE_NUM;
	awb_sts->u16GlobalB[chn] = sum_b / AWB_ZONE_NUM;

	return CVI_SUCCESS;
}

static CVI_S32 isp_sts_ctrl_unpack_ae_hist_sts(VI_PIPE ViPipe, CVI_VOID *sts_in, CVI_VOID *sts_out,
	ISP_CHANNEL_LIST_E chn, CVI_U32 ae_max)
{
	if (sts_in == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (sts_out == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_U32 *p_hist_in = (CVI_U32 *)sts_in;
	ISP_AE_STATISTICS_COMPAT_S *ae_sts = (ISP_AE_STATISTICS_COMPAT_S *)sts_out;
	CVI_U32 *hist_g = (CVI_U32 *)ae_sts->aeStat1[ae_max].au32HistogramMemArray[chn];

	// g hist
	p_hist_in += MAX_HIST_BINS;
	memcpy(hist_g, p_hist_in, sizeof(CVI_U32) * MAX_HIST_BINS);

	UNUSED(ViPipe);

	return CVI_SUCCESS;
}

static CVI_S32 isp_sts_ctrl_set_af_sts(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct sop_isp_sts_mem *sts_mem = &runtime->sts_mem[runtime->post_sts_idx];
	CVI_U8 *af_sts_in = sts_mem->af.vir_addr;
	ISP_AF_STATISTICS_S *af_sts_out = &(runtime->af_sts);

	if (af_sts_in && af_sts_out) {
		_isp_sts_ctrl_invalid_cache(sts_mem->af.phy_addr, sts_mem->af.vir_addr, sts_mem->af.size);
		isp_sts_ctrl_unpack_af_sts(ViPipe, af_sts_in, af_sts_out);
	}

	return ret;
}

static CVI_S32 isp_sts_ctrl_unpack_af_sts(VI_PIPE ViPipe, CVI_VOID *sts_in, CVI_VOID *sts_out)
{
#define AF_DATA_UNIT_SIZE 32
	if (sts_in == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (sts_out == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_U32 win_num_col = AF_ZONE_COLUMN;
	CVI_U32 win_num_row = AF_ZONE_ROW;

	CVI_U16 *pAfData = (CVI_U16 *)sts_in;
	ISP_AF_STATISTICS_S *af_sts = (ISP_AF_STATISTICS_S *)sts_out;

	for (CVI_U32 row = 0 ; row < win_num_row ; row++) {
		for (CVI_U32 col = 0 ; col < win_num_col ; col++) {
			af_sts->stFEAFStat.stZoneMetrics[row][col].u16HlCnt = *pAfData;
			af_sts->stFEAFStat.stZoneMetrics[row][col].u32v0 =
				(*(pAfData + 2) << 16) + *(pAfData + 1);
			af_sts->stFEAFStat.stZoneMetrics[row][col].u64h1 =
				(*(pAfData + 4) << 16)
				+ *(pAfData + 3);
			af_sts->stFEAFStat.stZoneMetrics[row][col].u64h0 =
				((*(pAfData + 7) & 0x000F) << 28)
				+ (*(pAfData + 6) << 12)
				+ ((*(pAfData + 5) & 0xFFF0) >> 4);
			pAfData += (AF_DATA_UNIT_SIZE / sizeof(CVI_U16));
		}
	}

	return CVI_SUCCESS;
}

static CVI_S32 isp_sts_ctrl_set_dci_sts(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_U32 *dci_sts_in = runtime->sts_mem[runtime->post_sts_idx].ldci_hist.vir_addr;
	ISP_DCI_STATISTICS_S *dci_sts_out = &(runtime->dci_sts);

	if (dci_sts_in && dci_sts_out) {
		_isp_sts_ctrl_invalid_cache(runtime->sts_mem[runtime->post_sts_idx].ldci_hist.phy_addr,
			runtime->sts_mem[runtime->post_sts_idx].ldci_hist.vir_addr,
			runtime->sts_mem[runtime->post_sts_idx].ldci_hist.size);
		memcpy(dci_sts_out->hist, dci_sts_in, sizeof(CVI_U32) * DCI_HIST_BINS_NUM);
	}

	return ret;
}

static CVI_S32 isp_sts_ctrl_set_rlsc_sts(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_U32 *rlsc_sts_in = runtime->sts_mem[runtime->post_sts_idx].lsc_hist.vir_addr;
	ISP_RLSC_STATISTICS_S *rlsc_sts_out = &(runtime->rlsc_sts);

	if (rlsc_sts_in && rlsc_sts_out) {
		_isp_sts_ctrl_invalid_cache(runtime->sts_mem[runtime->post_sts_idx].lsc_hist.phy_addr,
			runtime->sts_mem[runtime->post_sts_idx].lsc_hist.vir_addr,
			runtime->sts_mem[runtime->post_sts_idx].lsc_hist.size);
	} else {
		ISP_LOG_ERR("rlsc_sts_in or rlsc_sts_out is NULL!\n");
		return CVI_FAILURE;
	}

	int cnt = 0;

	for (int j = 0; j < RLSC_HIST_BINS_NUM; ++j) {
		rlsc_sts_out->hist_r[j] = (rlsc_sts_in[cnt++] & 0x1fffff);
	}

	for (int j = 0; j < RLSC_HIST_BINS_NUM; ++j) {
		rlsc_sts_out->hist_g[j] = (rlsc_sts_in[cnt++] & 0x1fffff);
	}

	for (int j = 0; j < RLSC_HIST_BINS_NUM; ++j) {
		rlsc_sts_out->hist_b[j] = (rlsc_sts_in[cnt++] & 0x1fffff);
	}

	return ret;
}

// MoMp of one raw 4x4-block byte: bits[5:4] carry the 2-bit motion level,
// bits[3:0] carry Mo_Acc, which this API does not export
static CVI_U8 _isp_sts_ctrl_mo_mp(CVI_U8 u8Raw)
{
	return (CVI_U8)((u8Raw >> 4) & 3U);
}

// TNR MO motion map (MoMp): pack the just-completed mo buffer 8bit -> 2bit
// into the single snapshot slot (overwritten in place every frame). idx is
// the VI_IOCTL_POST_STS_GET value (the kernel-completed buffer, same one the
// ldci/lsc stats unpack above reads). 3DNR off -> mo.size == 0 -> no-op, no data.
static CVI_S32 isp_sts_ctrl_set_mo_sts(VI_PIPE ViPipe, CVI_U32 sts_idx)
{
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	// snapshot gate (daemon-controlled, see bMoSnapEn): while off, skip
	// the cache invalidate + snapshot copy entirely -- nobody consumes
	// snapshots, so the real-time post_eof path must not pay for them
	if (!runtime->bMoSnapEn) {
		return CVI_SUCCESS;
	}

	struct sop_vip_memblock *mo = &(runtime->sts_mem[sts_idx].mo);

	if ((mo->vir_addr == CVI_NULL) || (mo->size == 0)) {
		return CVI_SUCCESS;
	}

	if (mo->size > VI_MO_SNAPSHOT_MAX) {
		runtime->mo_size_over_cnt++;
		// rate-limit like the geometry mismatch below: this runs per
		// frame, an over-quota mo buffer would otherwise flood the log
		if ((runtime->mo_size_over_cnt == 1) ||
			((runtime->mo_size_over_cnt & 0x7FU) == 0)) {
			ISP_LOG_ERR("pipe %d mo size %u over snapshot max %d\n",
				ViPipe, mo->size, VI_MO_SNAPSHOT_MAX);
		}
		return CVI_FAILURE;
	}

	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	// geometry mirrors the kernel vi_tnr_mo_dma_geometry(): the map covers
	// the VI crop (== ISP processing size), one byte per 4x4 block, stride
	// 16-aligned
	CVI_U16 map_w = (CVI_U16)((pstIspCtx->stSysRect.u32Width + 3) >> 2);
	CVI_U16 map_h = (CVI_U16)((pstIspCtx->stSysRect.u32Height + 3) >> 2);
	CVI_U16 stride = (CVI_U16)((map_w + 15) & ~15);

	if ((CVI_U32)stride * map_h != mo->size) {
		runtime->mo_geom_mismatch_cnt++;
		// rate-limit: first mismatch then every 128th (this runs per
		// frame, a geometry mismatch would otherwise flood the log);
		// counter is per-pipe so the log does not mix pipes
		if ((runtime->mo_geom_mismatch_cnt == 1) ||
			((runtime->mo_geom_mismatch_cnt & 0x7FU) == 0)) {
			ISP_LOG_NOTICE("pipe %d mo geometry mismatch (%dx%d stride %d, buf size %u)\n",
				ViPipe, map_w, map_h, stride, mo->size);
		}
		return CVI_FAILURE;
	}

	_isp_sts_ctrl_invalid_cache(mo->phy_addr, mo->vir_addr, mo->size);

	// pack 8bit -> 2bit straight from the kernel buffer: 4 map pixels per
	// output byte, pixel order LSB-first
	//   out = v0 | (v1 << 2) | (v2 << 4) | (v3 << 6), rows packed independently
	// ((map_w * 2 + 7) / 8 is the same as ceil(map_w / 4))
	CVI_U32 u32Stride2bpp = (((CVI_U32)map_w * 2) + 7) / 8;

	// defensive bound: unreachable while the geometry check above holds
	// (raw stride is 16-aligned, so u32Stride2bpp <= stride / 4), but never
	// write past snap->map
	if ((u32Stride2bpp * (CVI_U32)map_h) > VI_MO_SNAPSHOT_PACKED_MAX) {
		runtime->mo_geom_mismatch_cnt++;
		if ((runtime->mo_geom_mismatch_cnt == 1) ||
			((runtime->mo_geom_mismatch_cnt & 0x7FU) == 0)) {
			ISP_LOG_NOTICE("pipe %d mo packed size over snapshot max (%u > %u)\n",
				ViPipe, u32Stride2bpp * (CVI_U32)map_h,
				(CVI_U32)VI_MO_SNAPSHOT_PACKED_MAX);
		}
		return CVI_FAILURE;
	}

	// single snapshot slot: overwrite in place. No lock, so a reader may
	// see a half-old / half-new frame (torn); the snapshot only feeds the
	// debug MoMap display, so the tear is accepted
	struct isp_mo_snapshot *snap = &runtime->mo_snap;

	for (CVI_U32 h = 0; h < map_h; h++) {
		const CVI_U8 *pSrc = (const CVI_U8 *)mo->vir_addr + (CVI_U32)h * stride;
		CVI_U8 *pDst = snap->map + h * u32Stride2bpp;
		CVI_U32 w;

		// 4 pixels per output byte (2bpp wire format, LSB-first)
		for (w = 0; w + 3 < map_w; w += 4) {
			pDst[w >> 2] = (CVI_U8)(_isp_sts_ctrl_mo_mp(pSrc[w]) |
				(_isp_sts_ctrl_mo_mp(pSrc[w + 1]) << 2) |
				(_isp_sts_ctrl_mo_mp(pSrc[w + 2]) << 4) |
				(_isp_sts_ctrl_mo_mp(pSrc[w + 3]) << 6));
		}

		// row tail (map_w % 4 pixels): low bits of the last byte, the
		// remaining bit positions stay 0 (= still)
		if (map_w & 3) {
			CVI_U32 u32Tail = _isp_sts_ctrl_mo_mp(pSrc[w]);

			if ((w + 1) < map_w) {
				u32Tail |= _isp_sts_ctrl_mo_mp(pSrc[w + 1]) << 2;
			}
			if ((w + 2) < map_w) {
				u32Tail |= _isp_sts_ctrl_mo_mp(pSrc[w + 2]) << 4;
			}
			pDst[w >> 2] = (CVI_U8)u32Tail;
		}
	}

	// data first, header fields last (the same order the packed data was
	// produced in); a racy reader still only sees a torn frame
	snap->map_w = map_w;
	snap->map_h = map_h;
	snap->stride_2bpp = (CVI_U16)u32Stride2bpp;
	// frameCnt was just propagated to the AE lib (isp_3a_frameCnt_set), it
	// is the same counter CVI_ISP_GetFrameID() reports to callers
	snap->frame_id = pstIspCtx->frameCnt;
	snap->valid = CVI_TRUE;

	return CVI_SUCCESS;
}

//-----------------------------------------------------------------------------
//  statistics configuration
//-----------------------------------------------------------------------------
static CVI_S32 isp_sts_ctrl_set_ae_cfg(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_ae_config *ae_cfg =
		(struct sop_vip_isp_ae_config *)&(post_addr->tun_cfg[tun_idx].ae_cfg);

	ISP_CTX_S *pstIspCtx = NULL;
	ISP_AE_STATISTICS_CFG_S *ae_attr;

	ISP_GET_CTX(ViPipe, pstIspCtx);
	ae_attr = &(pstIspCtx->stsCfgInfo.stAECfg);

	CVI_U16 u16W, u16H;
	CVI_U32 sts_div_temp;

	ae_cfg->update = 1;
	ae_cfg->ae_enable = 1;

	ae_cfg->ae_numx = AE_ZONE_COLUMN;
	ae_cfg->ae_numy = AE_ZONE_ROW;
	if (ae_attr->stCrop[0].bEnable) {
		u16W = pstIspCtx->stSysRect.u32Width - ae_attr->stCrop[0].u16X;
		u16H = pstIspCtx->stSysRect.u32Height - ae_attr->stCrop[0].u16Y;
		u16W = MIN(ae_attr->stCrop[0].u16W, u16W);
		u16H = MIN(ae_attr->stCrop[0].u16H, u16H);
		ae_cfg->ae_offsetx = ((ae_attr->stCrop[0].u16X >> 1) << 1);
		ae_cfg->ae_offsety = ((ae_attr->stCrop[0].u16Y >> 1) << 1);
		ae_cfg->ae_width = (((u16W / ae_cfg->ae_numx) >> 1) << 1);
		ae_cfg->ae_height = (((u16H / ae_cfg->ae_numy) >> 1) << 1);
	} else {
		ae_cfg->ae_offsetx = 0;
		ae_cfg->ae_offsety = 0;
		ae_cfg->ae_width = (((pstIspCtx->stSysRect.u32Width / ae_cfg->ae_numx) >> 1) << 1);
		ae_cfg->ae_height = (((pstIspCtx->stSysRect.u32Height / ae_cfg->ae_numy) >> 1) << 1);
	}

	runtime->out_of_ae_sts_div_bit = 0;
	sts_div_temp = AE_STS_DIV_MGC / (ae_cfg->ae_width * ae_cfg->ae_height);

	if (sts_div_temp > AE_STS_DIV_MAX) {

		CVI_U32 temp = sts_div_temp >> AE_STS_DIV_WIDTH;

		while (temp) {
			runtime->out_of_ae_sts_div_bit++;
			temp >>= 1;
		}

		sts_div_temp = sts_div_temp >> runtime->out_of_ae_sts_div_bit;
	}

	ae_cfg->ae_sts_div = sts_div_temp;

	struct sop_isp_ae_tun_cfg *ae_0_cfg = &(ae_cfg->ae_cfg);

	ae_0_cfg->ae_algo_enable = ae_attr->fast2A_ena;
	ae_0_cfg->ae_overexp_thr.bits.ae_overexp_thr = ae_attr->over_exp_thr;
	ae_0_cfg->ae_num_gapline.bits.ae_num_gapline = 0;

	return ret;
}

static CVI_S32 isp_sts_ctrl_set_af_cfg(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;

	CVI_S8 lowpassSignFactor = 1, horizon0SignFactor = 1, horizon1SignFactor = 1, verticalSignFactor = 1;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	struct sop_vip_isp_post_cfg *post_addr = get_post_tuning_buf_addr(ViPipe);
	CVI_U8 tun_idx = get_tuning_buf_idx(ViPipe);

	struct sop_vip_isp_af_config *af_cfg =
		(struct sop_vip_isp_af_config *)&(post_addr->tun_cfg[tun_idx].af_cfg);

	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	af_cfg->update = 1;
	af_cfg->enable = pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.bEnable;
	af_cfg->dpc_enable = pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.stPreFltCfg.PreFltEn;
	af_cfg->hlc_enable = 1;
	af_cfg->num_gapline = 0;
	af_cfg->square_enable = 1;
	af_cfg->outshift = 0;
	af_cfg->block_numx = AF_ZONE_COLUMN;
	af_cfg->block_numy = AF_ZONE_ROW;
	// Check AF window size.
	if (pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.stCrop.bEnable) {
		af_cfg->offsetx = pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.stCrop.u16X;
		af_cfg->offsety = pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.stCrop.u16Y;

		if (pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.stCrop.u16W >
			(pstIspCtx->stSysRect.u32Width - (af_cfg->offsetx << 1))) {
			ISP_LOG_NOTICE("CropSize_W:%d is fail, set CropSize_W:%d\n",
				pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.stCrop.u16W,
				pstIspCtx->stSysRect.u32Width - (af_cfg->offsetx << 1));
			pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.stCrop.u16W =
				pstIspCtx->stSysRect.u32Width - (af_cfg->offsetx << 1);
		}
		if (pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.stCrop.u16H >
			(pstIspCtx->stSysRect.u32Height - (af_cfg->offsety << 1))) {
			ISP_LOG_NOTICE("CropSize_H:%d is fail, set CropSize_H:%d\n",
				pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.stCrop.u16H,
				pstIspCtx->stSysRect.u32Height - (af_cfg->offsety << 1));
			pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.stCrop.u16H =
				pstIspCtx->stSysRect.u32Height - (af_cfg->offsety << 1);
		}

		af_cfg->block_width = ((pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.stCrop.u16W)
			/ af_cfg->block_numx) >> 1 << 1;
		af_cfg->block_height = ((pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.stCrop.u16H)
			/ af_cfg->block_numy) >> 1 << 1;
	} else {
		af_cfg->offsetx = AF_XOFFSET_MIN;
		af_cfg->offsety = AF_YOFFSET_MIN;
		af_cfg->block_width = ((pstIspCtx->stSysRect.u32Width - (AF_XOFFSET_MIN << 1))
			/ af_cfg->block_numx) >> 1 << 1;
		af_cfg->block_height = ((pstIspCtx->stSysRect.u32Height - (AF_YOFFSET_MIN << 1))
			/ af_cfg->block_numy) >> 1 << 1;
	}

	af_cfg->h_low_pass_value_shift = pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.u8HFltShift;
	af_cfg->h_corning_offset_0 = pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.H0FltCoring;
	af_cfg->h_corning_offset_1 = pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.H1FltCoring;
	af_cfg->v_corning_offset = pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.V0FltCoring;
	af_cfg->high_luma_threshold = pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.u16HighLumaTh;

	// Workaround. When filter's first coefficient is negative. All coefficient need sign change.
	#define SIGN_FACTOR_CHECK(firstFilterCoeff, signFactor)\
		(signFactor = (firstFilterCoeff < 0) ? -1 : 1)

	SIGN_FACTOR_CHECK(pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.s8HVFltLpCoeff[0], lowpassSignFactor);
	SIGN_FACTOR_CHECK(pstIspCtx->stsCfgInfo.stFocusCfg.stHParam_FIR0.s8HFltHpCoeff[0], horizon0SignFactor);
	SIGN_FACTOR_CHECK(pstIspCtx->stsCfgInfo.stFocusCfg.stHParam_FIR1.s8HFltHpCoeff[0], horizon1SignFactor);
	SIGN_FACTOR_CHECK(pstIspCtx->stsCfgInfo.stFocusCfg.stVParam_FIR.s8VFltHpCoeff[0], verticalSignFactor);
	for (CVI_U32 i = 0; i < FIR_H_GAIN_NUM; i++) {
		af_cfg->h_low_pass_coef[i] = pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.s8HVFltLpCoeff[i]
			* lowpassSignFactor;
		af_cfg->h_high_pass_coef_0[i] = pstIspCtx->stsCfgInfo.stFocusCfg.stHParam_FIR0.s8HFltHpCoeff[i]
			* horizon0SignFactor;
		af_cfg->h_high_pass_coef_1[i] = pstIspCtx->stsCfgInfo.stFocusCfg.stHParam_FIR1.s8HFltHpCoeff[i]
			* horizon1SignFactor;
	}
	for (CVI_U32 i = 0; i < FIR_V_GAIN_NUM; i++) {
		af_cfg->v_high_pass_coef[i] = pstIspCtx->stsCfgInfo.stFocusCfg.stVParam_FIR.s8VFltHpCoeff[i]
			* verticalSignFactor;
	}
	// fix coring setting.

	//cv182x new param
	af_cfg->th_low =  pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.u8ThLow;
	af_cfg->th_high = pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.u8ThHigh;
	af_cfg->gain_low = pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.u8GainLow;
	af_cfg->gain_high = pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.u8GainHigh;
	af_cfg->slop_low = pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.u8SlopLow;
	af_cfg->slop_high = pstIspCtx->stsCfgInfo.stFocusCfg.stConfig.u8SlopHigh;

	return ret;
}

//-----------------------------------------------------------------------------
//  private function
//-----------------------------------------------------------------------------
static CVI_S32 _isp_sts_ctrl_get_idx(VI_PIPE ViPipe, CVI_U32 id, CVI_U32 *idx)
{
	CVI_S32 ret = CVI_SUCCESS;

	isp_ioctl_get_value(ViPipe, id, ViPipe, idx);

	return ret;
}

static CVI_S32 _isp_sts_ctrl_put_idx(VI_PIPE ViPipe, CVI_U32 id)
{
	CVI_S32 ret = CVI_SUCCESS;

	isp_ioctl_set_value(ViPipe, id, ViPipe, CVI_NULL);

	return ret;
}

static CVI_S32 _isp_sts_ctrl_mmap(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	ret |= _isp_sts_ctrl_mmap_get_paddr(ViPipe);
	ret |= _isp_sts_ctrl_mmap_get_vaddr(ViPipe);

	return ret;
}

static CVI_S32 _isp_sts_ctrl_invalid_cache(CVI_U64 U64PhyAddr, CVI_U8 *pVirAddr, CVI_U32 size)
{
	CVI_S32 ret = CVI_SUCCESS;

	if (size) {
		ret = CVI_SYS_IonInvalidateCache(U64PhyAddr, pVirAddr, size);
		if (ret != CVI_SUCCESS) {
			ISP_LOG_ERR("invalid cache fail, ret: %d\n", ret);
			return ret;
		}
	}

	return ret;
}

static CVI_S32 _isp_sts_ctrl_mmap_get_paddr(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	for (CVI_U32 i = 0; i < ISP_MAX_STS_BUF_NUM; i++) {
		struct sop_isp_sts_mem *sts_mem = &(runtime->sts_mem[i]);

		memset(sts_mem, 0, sizeof(struct sop_isp_sts_mem));
		sts_mem->raw_num = ViPipe;
	}

	isp_ioctl_get_ptr(ViPipe, VI_IOCTL_STS_MEM, &(runtime->sts_mem[0]),
		sizeof(struct sop_isp_sts_mem) * ISP_MAX_STS_BUF_NUM);

	return ret;
}

static CVI_S32 _isp_sts_ctrl_mmap_get_vaddr(VI_PIPE ViPipe)
{
	ISP_LOG_DEBUG("+\n");
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	#define _mmap_cache(va, pa, size) do {\
		if (size)\
			va = CVI_SYS_MmapCache(pa, size); \
	} while (0)

	for (CVI_U32 i = 0; i < ISP_MAX_STS_BUF_NUM; i++) {
		struct sop_isp_sts_mem *sts_mem = &(runtime->sts_mem[i]);

		_mmap_cache(sts_mem->af.vir_addr, sts_mem->af.phy_addr, sts_mem->af.size);
		_mmap_cache(sts_mem->ae_le.vir_addr, sts_mem->ae_le.phy_addr, sts_mem->ae_le.size);
		_mmap_cache(sts_mem->ae_se.vir_addr, sts_mem->ae_se.phy_addr, sts_mem->ae_se.size);
		_mmap_cache(sts_mem->ldci_hist.vir_addr, sts_mem->ldci_hist.phy_addr, sts_mem->ldci_hist.size);
		_mmap_cache(sts_mem->lsc_hist.vir_addr, sts_mem->lsc_hist.phy_addr, sts_mem->lsc_hist.size);
		_mmap_cache(sts_mem->mo.vir_addr, sts_mem->mo.phy_addr, sts_mem->mo.size);
	}

	//for (CVI_U32 i = 0; i < ISP_MAX_STS_BUF_NUM; i++) {
	//	struct sop_isp_sts_mem *sts_mem = &(runtime->sts_mem[i]);

	//	printf("phy ae_le[%d]: phy: 0x%llx, vir: 0x%p, size: %u\n", i, sts_mem->ae_le.phy_addr, sts_mem->ae_le.vir_addr, sts_mem->ae_le.size);
	//	printf("pyh ae_se[%d]: phy: 0x%llx, vir: 0x%p, size: %u\n", i, sts_mem->ae_se.phy_addr, sts_mem->ae_se.vir_addr, sts_mem->ae_se.size);
	//	printf("phy af[%d]: phy: 0x%llx, vir: 0x%p, size: %u\n", i, sts_mem->af.phy_addr, sts_mem->af.vir_addr, sts_mem->af.size);
	//	printf("phy llsc[%d]: phy: 0x%llx, vir: 0x%p, size: %u\n", i, sts_mem->lsc_hist.phy_addr, sts_mem->lsc_hist.vir_addr, sts_mem->lsc_hist.size);
	//	printf("phy drc[%d]: phy: 0x%llx, vir: 0x%p, size: %u\n", i, sts_mem->drc_hist.phy_addr, sts_mem->drc_hist.vir_addr, sts_mem->drc_hist.size);
	//	printf("phy ldci[%d]: phy: 0x%llx, vir: 0x%p, size: %u\n", i, sts_mem->ldci_hist.phy_addr, sts_mem->ldci_hist.vir_addr, sts_mem->ldci_hist.size);
	//}

	#undef _mmap_cache

	return ret;
}

static CVI_S32 _isp_sts_ctrl_munmap(VI_PIPE ViPipe)
{
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	#define _munmap(va, size) do {\
		if (size)\
			CVI_SYS_Munmap(va, size); \
	} while (0)
	for (CVI_U32 i = 0; i < ISP_MAX_STS_BUF_NUM; i++) {
		struct sop_isp_sts_mem *sts_mem = &(runtime->sts_mem[i]);

		_munmap(sts_mem->af.vir_addr, sts_mem->af.size);
		_munmap(sts_mem->ae_le.vir_addr, sts_mem->ae_le.size);
		_munmap(sts_mem->ae_se.vir_addr, sts_mem->ae_se.size);
		_munmap(sts_mem->ldci_hist.vir_addr, sts_mem->ldci_hist.size);
		_munmap(sts_mem->lsc_hist.vir_addr, sts_mem->lsc_hist.size);
		_munmap(sts_mem->mo.vir_addr, sts_mem->mo.size);
	}

	#undef _munmap

	return CVI_SUCCESS;
}

static CVI_S32 isp_sts_ctrl_ready(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (!runtime->initialized || !runtime->mapped)
		ret = CVI_FAILURE;

	return ret;
}

static void isp_sts_ctrl_set_3aCfg_default(VI_PIPE ViPipe)
{
	ISP_STATISTICS_CFG_S stsCfg = {0};
	ISP_AE_STATISTICS_CFG_S *pstAeStatCfg = NULL;
	ISP_CTX_S *pstIspCtx = NULL;

	ISP_GET_CTX(ViPipe, pstIspCtx);

	memset(&stsCfg, 0, sizeof(ISP_STATISTICS_CFG_S));

	stsCfg.stAECfg.stCrop[0].bEnable = 0;
	stsCfg.stAECfg.stCrop[0].u16X = stsCfg.stAECfg.stCrop[0].u16Y = 0;
	stsCfg.stAECfg.stCrop[0].u16W = pstIspCtx->stSysRect.u32Width;
	stsCfg.stAECfg.stCrop[0].u16H = pstIspCtx->stSysRect.u32Height;
	memset(stsCfg.stAECfg.au8Weight, 1, AE_WEIGHT_ZONE_ROW * AE_WEIGHT_ZONE_COLUMN * sizeof(CVI_U8));
	stsCfg.stWBCfg.u16ZoneRow = AWB_ZONE_ORIG_ROW;
	stsCfg.stWBCfg.u16ZoneCol = AWB_ZONE_ORIG_COLUMN;
	stsCfg.stWBCfg.stCrop.bEnable = 0;
	stsCfg.stWBCfg.stCrop.u16X = stsCfg.stWBCfg.stCrop.u16Y = 0;
	stsCfg.stWBCfg.stCrop.u16W = pstIspCtx->stSysRect.u32Width;
	stsCfg.stWBCfg.stCrop.u16H = pstIspCtx->stSysRect.u32Height;
	stsCfg.stWBCfg.u16BlackLevel = 0;
	stsCfg.stWBCfg.u16WhiteLevel = 4095;
	stsCfg.stFocusCfg.stConfig.bEnable = 1;
	stsCfg.stFocusCfg.stConfig.u8HFltShift = 1;
	stsCfg.stFocusCfg.stConfig.s8HVFltLpCoeff[0] = 1;
	stsCfg.stFocusCfg.stConfig.s8HVFltLpCoeff[1] = 2;
	stsCfg.stFocusCfg.stConfig.s8HVFltLpCoeff[2] = 3;
	stsCfg.stFocusCfg.stConfig.s8HVFltLpCoeff[3] = 5;
	stsCfg.stFocusCfg.stConfig.s8HVFltLpCoeff[4] = 10;
	stsCfg.stFocusCfg.stConfig.stRawCfg.PreGammaEn = 0;
	stsCfg.stFocusCfg.stConfig.stPreFltCfg.PreFltEn = 1;
	stsCfg.stFocusCfg.stConfig.u16Hwnd = 17;
	stsCfg.stFocusCfg.stConfig.u16Vwnd = 15;
	stsCfg.stFocusCfg.stConfig.stCrop.bEnable = 0;
	// AF offset and size has some limitation.
	stsCfg.stFocusCfg.stConfig.stCrop.u16X = AF_XOFFSET_MIN;
	stsCfg.stFocusCfg.stConfig.stCrop.u16Y = AF_YOFFSET_MIN;
	stsCfg.stFocusCfg.stConfig.stCrop.u16W = pstIspCtx->stSysRect.u32Width - AF_XOFFSET_MIN * 2;
	stsCfg.stFocusCfg.stConfig.stCrop.u16H = pstIspCtx->stSysRect.u32Height - AF_YOFFSET_MIN * 2;
	//Horizontal HP0
	stsCfg.stFocusCfg.stHParam_FIR0.s8HFltHpCoeff[0] = 0;
	stsCfg.stFocusCfg.stHParam_FIR0.s8HFltHpCoeff[1] = 0;
	stsCfg.stFocusCfg.stHParam_FIR0.s8HFltHpCoeff[2] = 13;
	stsCfg.stFocusCfg.stHParam_FIR0.s8HFltHpCoeff[3] = 24;
	stsCfg.stFocusCfg.stHParam_FIR0.s8HFltHpCoeff[4] = 0;
	//Horizontal HP1
	stsCfg.stFocusCfg.stHParam_FIR1.s8HFltHpCoeff[0] = 1;
	stsCfg.stFocusCfg.stHParam_FIR1.s8HFltHpCoeff[1] = 2;
	stsCfg.stFocusCfg.stHParam_FIR1.s8HFltHpCoeff[2] = 4;
	stsCfg.stFocusCfg.stHParam_FIR1.s8HFltHpCoeff[3] = 8;
	stsCfg.stFocusCfg.stHParam_FIR1.s8HFltHpCoeff[4] = 0;
	//Vertical HP
	stsCfg.stFocusCfg.stVParam_FIR.s8VFltHpCoeff[0] = 13;
	stsCfg.stFocusCfg.stVParam_FIR.s8VFltHpCoeff[1] = 24;
	stsCfg.stFocusCfg.stVParam_FIR.s8VFltHpCoeff[2] = 0;
	stsCfg.unKey.bit1FEAeGloStat = stsCfg.unKey.bit1FEAeLocStat =
		stsCfg.unKey.bit1AwbStat1 = stsCfg.unKey.bit1AwbStat2 = stsCfg.unKey.bit1FEAfStat = 1;
	//LDG
	stsCfg.stFocusCfg.stConfig.u8ThLow = 0;
	stsCfg.stFocusCfg.stConfig.u8ThHigh = 255;
	stsCfg.stFocusCfg.stConfig.u8GainLow = 30;
	stsCfg.stFocusCfg.stConfig.u8GainHigh = 20;
	stsCfg.stFocusCfg.stConfig.u8SlopLow = 8;
	stsCfg.stFocusCfg.stConfig.u8SlopHigh = 15;
	stsCfg.stFocusCfg.stConfig.u16HighLumaTh = 230;

	memcpy(&pstIspCtx->stsCfgInfo, &stsCfg, sizeof(ISP_STATISTICS_CFG_S));

	isp_mgr_buf_get_3a_attr_addr(ViPipe, AE_STATISTICS_CFG_ATTR, (void **)&pstAeStatCfg);
	memcpy(pstAeStatCfg, &stsCfg.stAECfg, sizeof(ISP_AE_STATISTICS_CFG_S));
	isp_mgr_buf_flush_3a_attr_cache(ViPipe, AE_STATISTICS_CFG_ATTR);
}

CVI_S32 isp_sts_ctrl_get_pre_be_frm_idx(VI_PIPE ViPipe, CVI_U32 *frame_cnt)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	*frame_cnt = runtime->pre_frame_cnt;

	return ret;
}
