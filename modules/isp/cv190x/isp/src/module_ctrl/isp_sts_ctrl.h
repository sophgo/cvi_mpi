/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_sts_ctrl.h
 * Description:
 *
 */

#ifndef _ISP_STS_CTRL_H_
#define _ISP_STS_CTRL_H_

#include "cvi_comm_isp.h"
#include "isp_3a.h"
#include "isp_sts_ref.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define ISP_MAX_STS_BUF_NUM (2)

// TNR MO motion map snapshot buffer quota: cv190x max 1920x1080 ->
// ceil(W/4) x ceil(H/4) = 480x270 raw block bytes. VI_MO_SNAPSHOT_MAX is
// only the raw quota: the kernel mo buffer size check in
// isp_sts_ctrl_set_mo_sts() (one byte per 4x4 block, 16-aligned stride).
// The snapshot itself keeps the 2bpp packed map, bounded by
// VI_MO_SNAPSHOT_PACKED_MAX.
// Size contract: the public 2bpp export cap CVI_MMAP_STS_DATA_MAX
// (cvi_isp.h) == VI_MO_SNAPSHOT_PACKED_MAX (compile-time bound in
// cvi_isp_comm.c), and the isp-daemon2 send-side quota
// ISPD2_TLM_MO_MAP_DATA_MAX (cvi_ispd2_telemetry.c) is asserted >= that
// cap -- keep the three in sync when this changes
#define VI_MO_SNAPSHOT_MAX (480 * 270)
#define VI_MO_SNAPSHOT_PACKED_MAX (VI_MO_SNAPSHOT_MAX / 4)

// one snapshot of the TNR MO motion map, already packed to 2bpp in the
// post_eof path (see isp_sts_ctrl_set_mo_sts): the kernel keeps the raw
// per-4x4-block byte (MoMp in bits[5:4], Mo_Acc in bits[3:0]), the
// snapshot keeps only MoMp, 4 map pixels per byte. Geometry mirrors
// vi_tnr_mo_dma_geometry() (one raw byte per block, 16-aligned stride).
// map[] is sized VI_MO_SNAPSHOT_PACKED_MAX, which is safe because the raw
// stride is 16-aligned: ceil(map_w/4) <= stride/4, hence
// stride_2bpp * map_h <= mo->size / 4 <= VI_MO_SNAPSHOT_MAX / 4.
// isp_sts_ctrl_set_mo_sts() still re-checks that bound before packing.
struct isp_mo_snapshot {
	CVI_U8 map[VI_MO_SNAPSHOT_PACKED_MAX];	// 2bpp packed MoMp, 4 map pixels per byte
	CVI_U16 map_w;				// ceil(W/4)
	CVI_U16 map_h;				// ceil(H/4)
	CVI_U16 stride_2bpp;			// packed bytes per row = ceil(map_w/4)
	CVI_U32 frame_id;			// pstIspCtx->frameCnt of this snapshot
	CVI_BOOL valid;
};

struct isp_sts_ctrl_runtime {
	// statistic buffer
	struct sop_isp_sts_mem sts_mem[ISP_MAX_STS_BUF_NUM];

	// Preraw
	CVI_U32 pre_frame_cnt;
	CVI_U32 pre_sts_idx;

	CVI_U8 out_of_ae_sts_div_bit;
	ISP_AE_STATISTICS_COMPAT_S ae_sts;

	ISP_WB_STATISTICS_S awb_sts;

	ISP_AF_STATISTICS_S af_sts;

	// Postraw
	CVI_U32 post_frame_cnt;
	CVI_U32 post_sts_idx;

	ISP_DCI_STATISTICS_S dci_sts;
	ISP_DRC_STATISTICS_S drc_sts;
	ISP_RLSC_STATISTICS_S rlsc_sts;

	// TNR MO motion map snapshot gate: while FALSE (zero-init default)
	// post_eof skips the mo buffer cache-invalidate + 2bpp pack + snapshot
	// copy entirely; the isp-daemon2 telemetry worker owns the switch (its
	// MoMap page switch, via CVI_ISP_SetMmapSnapEnable), so the per-frame
	// cost is paid only while a client actually consumes 0xA0 frames.
	// Cross-process single bool, plain lock-free write
	CVI_BOOL bMoSnapEn;

	// TNR MO motion map single-slot snapshot; no lock (same policy as the
	// plain statistics fields above). The isp event thread overwrites this
	// slot in place in post_eof while readers (CVI_ISP_GetMmapSts, via
	// isp_sts_ctrl_get_mo_sts) copy it with no mutual exclusion, so a
	// reader can catch a frame that is part old / part new (torn frame).
	// The snapshot only serves the debug MoMap display, so the tear is
	// accepted. The writer only updates while bMoSnapEn is on; valid still
	// means "filled successfully at least once".
	struct isp_mo_snapshot mo_snap;

	// per-pipe mo snapshot diagnostics: rate-limit counters for the
	// over-quota / geometry-mismatch logs in isp_sts_ctrl_set_mo_sts
	// (per-pipe so the counters and their logs do not mix pipes).
	// mo_geom_mismatch_cnt covers both the geometry mismatch and the
	// packed-size-over-max log (same bad-layout class, shares the counter).
	CVI_U32 mo_size_over_cnt;
	CVI_U32 mo_geom_mismatch_cnt;

	CVI_BOOL initialized;
	CVI_BOOL mapped;
};

CVI_S32 isp_sts_ctrl_init(VI_PIPE ViPipe);
CVI_S32 isp_sts_ctrl_exit(VI_PIPE ViPipe);
CVI_S32 isp_sts_ctrl_pre_fe_eof(VI_PIPE ViPipe, CVI_U32 frame_cnt);
CVI_S32 isp_sts_ctrl_post_eof(VI_PIPE ViPipe, CVI_U32 frame_cnt);

struct isp_sts_ctrl_runtime **_get_sts_ctrl_runtime(VI_PIPE ViPipe);
CVI_S32 isp_sts_ctrl_get_ae_sts(VI_PIPE ViPipe, ISP_AE_STATISTICS_COMPAT_S **ae_sts);
CVI_S32 isp_sts_ctrl_get_awb_sts(VI_PIPE ViPipe, ISP_WB_STATISTICS_S **awb_sts);
CVI_S32 isp_sts_ctrl_get_af_sts(VI_PIPE ViPipe, ISP_AF_STATISTICS_S **af_sts);
CVI_S32 isp_sts_ctrl_get_dci_sts(VI_PIPE ViPipe, ISP_DCI_STATISTICS_S **dciStatsInfo);
CVI_S32 isp_sts_ctrl_get_drc_sts(VI_PIPE ViPipe, ISP_DRC_STATISTICS_S **drcStatsInfo);
CVI_S32 isp_sts_ctrl_get_rlsc_sts(VI_PIPE ViPipe, ISP_RLSC_STATISTICS_S **rlscStatsInfo);
CVI_S32 isp_sts_ctrl_get_mo_sts(VI_PIPE ViPipe, struct isp_mo_snapshot **mo_sts);

CVI_S32 isp_sts_ctrl_get_pre_be_frm_idx(VI_PIPE ViPipe, CVI_U32 *frame_cnt);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_STS_CTRL_H_
