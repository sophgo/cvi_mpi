/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2022. All rights reserved.
 *
 * File Name: cvi_ispd2_telemetry.c
 * Description: ISP telemetry TCP data plane for libcvi_ispd2 (spec v8.0,
 *		protocol version 5: v4 + hist pattern guard -- DMA-unwritten
 *		hist memory is detected (raw u32 >= ISPD2_TLM_HIST_PATTERN_TH)
 *		and the hist segment is zeroed; flags bit1
 *		ISPD2_TLM_FLAG_HIST_VALID marks a verified hist segment).
 *
 *		Single worker thread runs a poll() loop over the listen
 *		socket, all client sockets and a wake pipe. Acquisition is
 *		connection-driven: nothing is collected while no client is
 *		connected (the worker parks in poll() with no timeout); the
 *		first connection resets the per-pipe frame baseline and is
 *		answered with an immediate ANNOUNCE. While connected, one
 *		ANNOUNCE goes out at 1Hz and, every `interval_frames` frames
 *		(per pipe), a snapshot of the currently effective ISP module
 *		data is pushed as one framed message per module type. The
 *		MOTION_MAP (0xA0) module group samples per frame instead of
 *		every interval_frames, and each group only runs while its
 *		page switch is set (SetTelemetryAttr IspInfo / MoMap:
 *		IspInfo defaults on, MoMap defaults off -- opt-in, the 32KB
 *		class 0xA0 frames would overflow old clients' small frame
 *		cap; the tab-driven client turns it on per page).
 *
 *		Transport framing (spec §3.1): [u32 LE len][22B header +
 *		payload], one frame = one complete message. Client sockets
	 *		are O_NONBLOCK; send() is per-client, EAGAIN / partial
	 *		send drops that packet for that client this tick (no send
	 *		queue, debug telemetry self-heals next tick), hard send
	 *		errors drop the connection. Large packets (MOTION_MAP,
	 *		> 2048B) are all-or-nothing instead: the frame goes out
	 *		only when the client's socket send buffer can take it
	 *		whole (SIOCOUTQ check against the per-client SO_SNDBUF
	 *		cached at accept), else the whole frame is skipped
	 *		-- a 32KB partial write would desync the client byte
	 *		stream beyond repair, so a partial write on a large
	 *		packet (backstop) closes the connection for a clean
	 *		reconnect. The 0xA0 frame is sent via sendmsg() gather
	 *		([len+header][payload] iovecs, payload straight from
	 *		the snapshot buffer, no assembly copy). poll() prunes
	 *		dead clients (EPOLLHUP / EPOLLERR / EOF). Socket
	 *		errors never block the RPC or the worker loops.
 *
 *		Data sources (all existing paths, no libisp changes):
 *		- curves / enable flags: tuning buffer mirror
 *		  get_post_tuning_buf_addr() -> struct sop_vip_isp_post_cfg;
 *		  the VI driver consumes tun_cfg[post->tun_idx], so we read the
 *		  same node to get the values actually committed to hardware;
 *		- AE hist G / AE info: CVI_ISP_QueryExposureInfo();
 *		- AWB info: CVI_ISP_QueryWBInfo();
 *		- DCI / LSC hist: CVI_ISP_QueryInnerStateInfo()
 *		  .dci_hist[] / .rlsc_hist_r/g/b[] (queried once per pipe
 *		  per cycle, shared by the two module blocks); DRC hist is
 *		  n/a on cv190x (no DRC hist hw, see the msg 0x20 fill);
 *		- DRC auto_mode: CVI_ISP_GetDRCAttr() OpMode;
 *		- MOTION_MAP (0xA0): CVI_ISP_GetMmapSts() (libisp snapshots
 *		  the TNR MO buffer per frame and packs MoMp 8bit -> 2bit);
 *		  the 0xA0 header frame_id is the snapshot's own frame id
 *		  (stInfo.u32FrameId), not the polled GetFrameID value; in
 *		  steady state (back-to-back frames with unchanged geometry)
 *		  header and payload describe the same frame, while a read
 *		  racing the writer may mix frames -- an accepted debug-grade
 *		  tear, same caveat as include/cv190x/cvi_isp.h. The
 *		  libisp-side snapshot cost is gated: the daemon mirrors its
 *		  MoMap switch into the shared runtime via
 *		  CVI_ISP_SetMmapSnapEnable() (see tlm_apply_mo_snap_en), so
 *		  post_eof skips the per-frame invalidate + 2bpp pack + copy entirely
 *		  while the page is off.
 *
 *		Module enabled judgment (spec §2):
 *		- DRC   -> tuning drc_cfg.drc_enable;
 *		- GAMMA -> tuning gamma_cfg.enable;
 *		- DCI   -> tuning dci_cfg.dci_enable;
 *		- YCUR  -> tuning ycur_cfg.enable;
 *		- AE_HIST / AE / AWB / LSC_HIST -> always enabled 1 (3A runs
 *		  whenever the pipe exists; the LSC stats block is always on);
 *		- MOTION_MAP -> always enabled 1 while its page switch is on
 *		  (silently absent while 3DNR is off: the kernel does not set
 *		  up the MO buffer, GetMmapSts just fails every frame).
 *
 *		TCP: listen 0.0.0.0:<port> (v7: port from SetTelemetryAttr "Port",
 *		default ISPD2_TLM_TCP_PORT 5569 when the param is absent; enabling
 *		again with a different port restarts the server on it; the daemon
 *		JSON-RPC 5566 / raw dump 5567 / clog 5568 ports are separate).
 *		enable=false -> no listen socket, worker gone.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <pthread.h>
#include <time.h>
#include <sys/prctl.h>
#include <sys/types.h>
#include <sys/ioctl.h>
// SIOCOUTQ == TIOCOUTQ (musl <sys/ioctl.h>). Do NOT include
// <linux/sockios.h>: it redefines SIOCGSTAMP/NS vs the uapi header chain
// and trips -Werror
#ifndef SIOCOUTQ
#define SIOCOUTQ TIOCOUTQ
#endif

#if RTOS_ALIOS
#include "lwip/sockets.h"
#include "lwip/inet.h"
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#endif
#include <ifaddrs.h>
#include <net/if.h>
#include <poll.h>
#include <fcntl.h>

#include "cvi_type.h"
#include "cvi_isp.h"
#include "cvi_ae.h"
#include "cvi_awb.h"
#include "vi_tun_cfg.h"

#include "cvi_ispd2_log.h"
#include "cvi_ispd2_callback_funcs_local.h"
#include "cvi_ispd2_telemetry.h"

// -----------------------------------------------------------------------------
// tuning buffer accessor, exported by libisp (isp_tun_buf_ctrl.c); extern
// declaration here instead of including isp-internal headers.
// -----------------------------------------------------------------------------
extern struct sop_vip_isp_post_cfg *get_post_tuning_buf_addr(VI_PIPE ViPipe);

// -----------------------------------------------------------------------------
// wire size guards (spec §3.2): payload structs are the wire layout, so
// sizeof must stay byte-exact; the source arrays must match the wire dims
// -----------------------------------------------------------------------------
_Static_assert(sizeof(ispd2_tlm_hdr_t) == ISPD2_TLM_HDR_SIZE, "hdr wire size");
_Static_assert(sizeof(ispd2_tlm_announce_t) == 60, "announce wire size");
_Static_assert(sizeof(ispd2_tlm_ae_hist_t) == 512, "ae_hist wire size");
_Static_assert(sizeof(ispd2_tlm_drc_t) == 125, "drc wire size (cv190x: 33/9/9/9, no hist)");
_Static_assert(sizeof(ispd2_tlm_gamma_t) == 164, "gamma wire size (cv190x: 82 lut)");
_Static_assert(sizeof(ispd2_tlm_dci_t) == 1024, "dci wire size");
_Static_assert(sizeof(ispd2_tlm_ycur_t) == 66, "ycur wire size");
_Static_assert(sizeof(ispd2_tlm_lsc_hist_t) == 1536, "lsc_hist wire size");
_Static_assert(sizeof(ispd2_tlm_awb_t) == 10, "awb wire size");
_Static_assert(sizeof(ispd2_tlm_ae_t) == 54, "ae wire size");
_Static_assert(sizeof(ispd2_tlm_mo_map_t) == 8, "mo_map header wire size");
_Static_assert(RLSC_HIST_BINS_NUM == 256, "rlsc_hist source bins");
// fill-loop dims: tlm_drc_fill_outbld() hard-codes the cv190x point counts,
// the gamma memcpy relies on the tun lut matching the wire lut
_Static_assert(sizeof(((ispd2_tlm_drc_t *)0)->outbld_l) == 33 * sizeof(uint16_t), "drc outbld_l wire dims");
_Static_assert(sizeof(((ispd2_tlm_drc_t *)0)->outbld_r) == 9 * sizeof(uint16_t), "drc outbld_r wire dims");
_Static_assert(sizeof(((ispd2_tlm_drc_t *)0)->yv_bld) == 9 * sizeof(uint16_t), "drc yv_bld wire dims");
_Static_assert(sizeof(((ispd2_tlm_drc_t *)0)->input_bld) == 9 * sizeof(uint16_t), "drc input_bld wire dims");
_Static_assert(sizeof(((ispd2_tlm_gamma_t *)0)->lut) ==
	sizeof(((struct sop_vip_isp_post_tun_cfg *)0)->gamma_cfg.lut), "gamma tun lut source dims");

// MOTION_MAP (0xA0) data max, matches the libisp snapshot cap: 129600 raw
// block bytes (1920x1080 -> 480x270) pack to exactly 32400B of 2bpp data
// (stride2bpp = (map_w*2+7)/8 == ceil(map_w/4), rows packed at that exact
// stride: 120B x 270, no per-row rounding slack). The 880B tail up to the
// quota is plain conservative headroom, NOT a rounding requirement -- do
// not cite it as one when shrinking this buffer.
// Cross-module size contract (compile-time below): the quota must cover
// the libisp 2bpp export cap CVI_MMAP_STS_DATA_MAX (cvi_isp.h, derived
// from VI_MO_SNAPSHOT_MAX / 4, isp_sts_ctrl.h) and the full 0xA0 payload
// (8B packed header + data) must fit the send-path buffer quota -- keep
// the three macros in sync
#define ISPD2_TLM_MO_MAP_DATA_MAX	(33280U)
_Static_assert(ISPD2_TLM_MO_MAP_DATA_MAX >= CVI_MMAP_STS_DATA_MAX,
	"mo data quota must cover the libisp 2bpp export cap");
_Static_assert((sizeof(ispd2_tlm_mo_map_t) + ISPD2_TLM_MO_MAP_DATA_MAX)
	<= ISPD2_TLM_MAX_PAYLOAD, "mo map payload must fit the send buffer quota");

// large-packet all-or-nothing send: frames above this size go out only when
// the client's socket send buffer can take the whole frame (SIOCOUTQ check
// in tlm_send_packet), else the whole frame is skipped; <= this size keeps
// the legacy O_NONBLOCK drop-on-partial behavior
#define ISPD2_TLM_LARGE_PACKET_TH	(2048U)
#define ISPD2_TLM_SND_BUF_SIZE		(512 * 1024)	// client fd SO_SNDBUF request
							// (kernel doubles the value,
							// wmem_max may clamp; the
							// actual value is read back
							// once at accept and cached
							// per client for the
							// congestion check)
#define ISPD2_TLM_SND_BUF_MARGIN	(64 * 1024)	// outq headroom under SNDBUF

// send configuration (guarded by g_tlm_lock)
typedef struct _tlm_cfg {
	CVI_BOOL	bEnable;
	CVI_U32		u32IntervalFrames;	// >= 1
	CVI_BOOL	bIspInfoEn;		// hist / curve group (0x10..0x90),
						// default on (legacy stream)
	CVI_BOOL	bMoMapEn;		// MOTION_MAP 0xA0, per-frame group,
						// default off (opt-in: 32KB class
						// frames overflow old clients'
						// frame cap, the new client turns
						// it on via SetTelemetryAttr)
} tlm_cfg_t;

static tlm_cfg_t			g_tlm_cfg = {
	.bEnable = CVI_FALSE,
	.u32IntervalFrames = ISPD2_TLM_DEFAULT_INTERVAL_FRAMES,
	.bIspInfoEn = CVI_TRUE,
	.bMoMapEn = CVI_FALSE,
};

static pthread_mutex_t			g_tlm_lock = PTHREAD_MUTEX_INITIALIZER;
static volatile CVI_BOOL		g_tlm_running = CVI_FALSE;	// worker loop flag
// RPC-side mo snapshot gate (CVI_ISP_SetMmapSnapEnable handler), guarded by
// g_tlm_lock; OR-ed into the telemetry page switch by tlm_apply_mo_snap_en()
static CVI_BOOL				g_bMoSnapRpcEn = CVI_FALSE;
static CVI_BOOL				g_tlm_thread_valid = CVI_FALSE;	// thread created
static pthread_t			g_tlm_thread;
static CVI_U32				g_tlm_seq[VI_MAX_PIPE_NUM];	// worker thread only, per-pipe counters
static uint32_t				g_tlm_start_ms;			// mono ms at worker start

// TCP transport state. Ownership rules (no cross-thread fd races):
// - listen fd + wake pipe: created by tlm_start_internal() (RPC thread)
//   before the worker starts, closed by tlm_stop_internal() (RPC thread)
//   after join; the worker only accepts() on the listen fd and polls the
//   pipe read end (plus one O_NONBLOCK wake byte write from stop).
// - client fds: created (accept) / closed (dead connection) by the worker
//   only; leftovers at shutdown are closed by stop after join.
// - listen port: written by the RPC thread only (start sets it before the
//   worker is created, stop clears it after join) and read by the worker
//   (ANNOUNCE) / RPC echo -- never touched while the worker is alive, so
//   plain u32 access needs no lock.
static CVI_S32				g_tlm_listen_fd = -1;
static CVI_U32				g_tlm_listen_port;		// actual bound port; 0 = not listening
static int				g_tlm_wake_pipe[2] = {-1, -1};
static CVI_S32				g_tlm_client_fds[ISPD2_TLM_MAX_CLIENTS]; // worker only; -1 = empty
// cached SO_SNDBUF per client slot, read back once at accept (after the
// setsockopt request; the kernel doubles the value and wmem_max may clamp
// it) so the per-frame SIOCOUTQ guard does not pay a getsockopt syscall
// per client per frame (30/s); <= 0 = unknown -> the guard skips
static CVI_S32				g_tlm_client_sndbuf[ISPD2_TLM_MAX_CLIENTS];
static volatile uint32_t		g_tlm_client_count;	// worker writes, diagnostics read

// -----------------------------------------------------------------------------
// small helpers
// -----------------------------------------------------------------------------
static uint32_t tlm_mono_ms(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

static uint16_t tlm_u32_to_u16_sat(uint32_t v)
{
	return (v > 0xFFFFU) ? (uint16_t)0xFFFF : (uint16_t)v;
}

// v5 hist pattern guard (flags bit1): a hist block whose raw u32 bins
// reach ISPD2_TLM_HIST_PATTERN_TH is DMA-unwritten pattern memory
// (observed ~0xB1ACB1AC on DRC in AUTO) or dirty data, not a real pixel
// histogram -- saturating it would yield an all-65535 garbage curve on
// the client. Zero the whole wire segment and return invalid so the
// caller clears ISPD2_TLM_FLAG_HIST_VALID; the client then draws
// nothing instead of a bad plot. All bins are scanned before any is
// converted, so the good-bins prefix of a pattern block never leaks.
static CVI_BOOL tlm_hist_u32_to_u16_checked(const CVI_U32 *pu32Src,
	CVI_U16 *pu16Dst, int s32Bins)
{
	int i;

	if ((pu32Src == NULL) || (pu16Dst == NULL) || (s32Bins <= 0)) {
		return CVI_FALSE;
	}

	for (i = 0; i < s32Bins; ++i) {
		if (pu32Src[i] >= ISPD2_TLM_HIST_PATTERN_TH) {
			memset(pu16Dst, 0, (size_t)s32Bins * sizeof(pu16Dst[0]));
			return CVI_FALSE;
		}
	}

	for (i = 0; i < s32Bins; ++i) {
		pu16Dst[i] = tlm_u32_to_u16_sat(pu32Src[i]);
	}

	return CVI_TRUE;
}

// pick first up, non-loopback IPv4 address of this host
static void tlm_get_host_ip(char *pszOut, uint32_t u32OutLen)
{
	struct ifaddrs *pIfAddrList = NULL;
	struct ifaddrs *pIfa = NULL;
	CVI_BOOL bFound = CVI_FALSE;

	snprintf(pszOut, u32OutLen, "0.0.0.0");

	if (getifaddrs(&pIfAddrList) != 0) {
		return;
	}

	for (pIfa = pIfAddrList; (pIfa != NULL) && !bFound; pIfa = pIfa->ifa_next) {
		if ((pIfa->ifa_addr == NULL) || (pIfa->ifa_addr->sa_family != AF_INET)) {
			continue;
		}
		if ((pIfa->ifa_flags & IFF_LOOPBACK) || !(pIfa->ifa_flags & IFF_UP)) {
			continue;
		}

		struct sockaddr_in *pSin = (struct sockaddr_in *)(pIfa->ifa_addr);
		const char *pszRes = inet_ntop(AF_INET, &pSin->sin_addr, pszOut, u32OutLen);

		if ((pszRes != NULL) && (pszRes[0] != '\0')) {
			bFound = CVI_TRUE;
		}
	}

	freeifaddrs(pIfAddrList);

	if (!bFound) {
		snprintf(pszOut, u32OutLen, "0.0.0.0");
	}
}

// active pipes = ISP initialized (tuning buffer mapped) for this process
static uint8_t tlm_get_pipes_bitmask(void)
{
	uint8_t u8Mask = 0;

	for (VI_PIPE ViPipe = 0; ViPipe < VI_MAX_PIPE_NUM; ++ViPipe) {
		if (get_post_tuning_buf_addr(ViPipe) != NULL) {
			u8Mask |= (uint8_t)(1U << ViPipe);
		}
	}

	return u8Mask;
}

// -----------------------------------------------------------------------------
// client slot management (worker thread only)
// -----------------------------------------------------------------------------
static CVI_BOOL tlm_client_add(CVI_S32 s32Fd, CVI_S32 s32SndBuf)
{
	uint32_t i;

	for (i = 0; i < ISPD2_TLM_MAX_CLIENTS; ++i) {
		if (g_tlm_client_fds[i] < 0) {
			g_tlm_client_fds[i] = s32Fd;
			g_tlm_client_sndbuf[i] = s32SndBuf;
			++g_tlm_client_count;
			ISP_DAEMON2_DEBUG_EX(LOG_NOTICE,
				"telemetry client connected (fd=%d, clients=%u)",
				s32Fd, g_tlm_client_count);
			return CVI_TRUE;
		}
	}

	return CVI_FALSE;
}

static void tlm_client_remove(uint32_t u32Idx, const char *pszReason)
{
	CVI_S32 s32Fd = g_tlm_client_fds[u32Idx];

	if (s32Fd < 0) {
		return;
	}

	close(s32Fd);
	g_tlm_client_fds[u32Idx] = -1;
	g_tlm_client_sndbuf[u32Idx] = 0;
	--g_tlm_client_count;
	ISP_DAEMON2_DEBUG_EX(LOG_NOTICE,
		"telemetry client gone (fd=%d, reason=%s, clients=%u)",
		s32Fd, pszReason, g_tlm_client_count);
}

// -----------------------------------------------------------------------------
// DRC LUT unpack (cv190x): strength sits in drc_cfg, the LUT register unions
// in drc_cfg.burst_cfg_1 are one uint32 register each, declared in point
// order. Unpack register raw values per vi_reg_fields.h bitfield layout
// (register raw values on the wire); the wire arrays are sized to the
// cv190x hardware point counts, so the fill below is an exact fit
// (clients key the interpretation on ANNOUNCE.soc_series):
//   - outbld_l: 33 x 8-bit points (outbld_curve_l_lut_0_3..28_31 pack 4
//     points per reg LSB-first, + the trailing single-point lut_32);
//   - outbld_r:  9 x 8-bit points (outbld_curve_r_lut_0_3, 4_7, 8);
//   - input_bld: 9 x 6-bit points (input_bld_lut_0_3, 4_7, 8; 4 points per
//     reg at 8-bit stride, values 0..63);
//   - yv_bld:    9 x 4-bit points over 2 regs (5 + 4), 6-bit stride.
// -----------------------------------------------------------------------------
static void tlm_drc_fill_outbld(const struct sop_vip_isp_drc_config *ptDrcCfg,
	ispd2_tlm_drc_t *ptDrcPayload)
{
	uint32_t i;
	const struct sop_vip_isp_drc_tun_1_cfg *ptTun1 = &ptDrcCfg->burst_cfg_1;

	// outbld left: points 0..31 in 8 regs (4 per reg, LSB-first), point 32
	// in reg lut_32 (the 9th uint32 of the contiguous L group)
	const uint32_t *pu32L = (const uint32_t *)&ptTun1->outbld_curve_l_lut_0_3;

	for (i = 0; i < 32; ++i) {
		ptDrcPayload->outbld_l[i] =
			(uint16_t)((pu32L[i / 4] >> (8 * (i % 4))) & 0xFFU);
	}
	ptDrcPayload->outbld_l[32] = (uint16_t)(pu32L[8] & 0xFFU);

	// outbld right: points 0..7 in 2 regs (4 per reg, LSB-first), point 8
	// in reg lut_8 (the 3rd uint32 of the contiguous R group)
	const uint32_t *pu32R = (const uint32_t *)&ptTun1->outbld_curve_r_lut_0_3;

	for (i = 0; i < 8; ++i) {
		ptDrcPayload->outbld_r[i] =
			(uint16_t)((pu32R[i / 4] >> (8 * (i % 4))) & 0xFFU);
	}
	ptDrcPayload->outbld_r[8] = (uint16_t)(pu32R[2] & 0xFFU);

	// yv_bld: 4-bit x 9 over 2 regs (5 + 4), same 6-bit stride as cv184x
	// (4-bit value + 2-bit rsv per point; mask keeps only the value so the
	// wire carries 0..15, matching the header contract and drcYvMax=15)
	const uint32_t *pu32YV = (const uint32_t *)&ptTun1->yv_bld_lut_0_4;

	for (i = 0; i < 9; ++i) {
		ptDrcPayload->yv_bld[i] =
			(uint16_t)((pu32YV[i / 5] >> ((i % 5) * 6)) & 0x0FU);
	}

	// input_bld: 6-bit x 9 over 3 regs (input_bld_lut_0_3, 4_7, 8; 4 points
	// per reg at 8-bit stride: 6-bit value + 2-bit rsv, vi_reg_fields.h);
	// wire input_bld[9] is an exact fit for the cv190x point count
	const uint32_t *pu32In = (const uint32_t *)&ptTun1->input_bld_lut_0_3;

	for (i = 0; i < 9; ++i) {
		ptDrcPayload->input_bld[i] =
			(uint16_t)((pu32In[i / 4] >> (8 * (i % 4))) & 0x3FU);
	}
}

// -----------------------------------------------------------------------------
// frame send: [u32 LE len][22B header + payload] to every client
// -----------------------------------------------------------------------------
// build the [u32 LE len][22B header] prefix shared by the szBuf assembly
// path (tlm_send_packet) and the zero-copy gather path
// (tlm_send_packet_gather), so both send byte-identical framing
static void tlm_fill_frame_hdr(uint8_t *pu8Hdr, uint8_t u8MsgType, uint8_t u8Pipe,
	uint8_t u8Flags, uint32_t u32FrameId, uint16_t u16PayloadLen)
{
	ispd2_tlm_hdr_t *ptHdr = (ispd2_tlm_hdr_t *)(pu8Hdr + 4);
	uint32_t u32FrameLen = (uint32_t)ISPD2_TLM_HDR_SIZE + u16PayloadLen;

	// transport framing: u32 little-endian length of the message that
	// follows
	pu8Hdr[0] = (uint8_t)(u32FrameLen & 0xFFU);
	pu8Hdr[1] = (uint8_t)((u32FrameLen >> 8) & 0xFFU);
	pu8Hdr[2] = (uint8_t)((u32FrameLen >> 16) & 0xFFU);
	pu8Hdr[3] = (uint8_t)((u32FrameLen >> 24) & 0xFFU);

	ptHdr->magic = ISPD2_TLM_MAGIC;
	ptHdr->version = (uint8_t)ISPD2_TLM_VERSION;
	ptHdr->msg_type = u8MsgType;
	ptHdr->pipe = u8Pipe;
	ptHdr->flags = u8Flags;
	ptHdr->frame_id = u32FrameId;
	ptHdr->timestamp_ms = tlm_mono_ms() - g_tlm_start_ms;
	ptHdr->frag_cnt = 1;
	ptHdr->frag_idx = 0;
	ptHdr->seq = (uint16_t)(++g_tlm_seq[u8Pipe]);
	ptHdr->payload_len = u16PayloadLen;
}

static void tlm_send_packet(uint8_t u8MsgType, uint8_t u8Pipe, uint8_t u8Flags,
	uint32_t u32FrameId, const void *pvPayload, uint16_t u16PayloadLen)
{
	// [len prefix (4B)][22B header][payload]; static because the only
	// sender is the worker thread (collect + announce), and at the 64K
	// MAX_PAYLOAD a stack buffer would crowd musl's 128K default
	// thread stack
	static char szBuf[4 + ISPD2_TLM_HDR_SIZE + ISPD2_TLM_MAX_PAYLOAD];
	uint32_t u32FrameLen = (uint32_t)ISPD2_TLM_HDR_SIZE + u16PayloadLen;
	uint32_t u32TotalLen = 4U + u32FrameLen;
	CVI_BOOL bLargePacket = (u32TotalLen > ISPD2_TLM_LARGE_PACKET_TH);
	uint32_t i;
	static CVI_U32 u32CongCnt;		// EAGAIN / partial-write drops
	static CVI_U32 u32PartialCnt;	// partial writes (stream desync)
	static CVI_U32 u32SkipCnt;	// large-packet whole-frame skips

	// u16PayloadLen is u16 on the wire (<= 65535), which now enforces the
	// single-fragment limit on its own (ISPD2_TLM_MAX_PAYLOAD is the
	// design cap)

	// no memset of the frame buffer: the 4B length prefix and every header
	// byte below are explicitly assigned (ispd2_tlm_hdr_t has no reserved
	// bytes, sizeof == 22 == the assigned fields), and the payload region
	// is covered by the memcpy below from a builder that pre-zeroes its
	// own struct (wire contract: rsv bytes zero-filled)

	tlm_fill_frame_hdr((uint8_t *)szBuf, u8MsgType, u8Pipe, u8Flags,
		u32FrameId, u16PayloadLen);

	if ((u16PayloadLen > 0) && (pvPayload != NULL)) {
		memcpy(szBuf + 4 + ISPD2_TLM_HDR_SIZE, pvPayload, u16PayloadLen);
	}

	// fan-out non-blocking write; EAGAIN / partial write drops this packet
	// for this client this tick (no send queue, spec §2)
	// Ordering constraint (do not break): the small packets sent here skip
	// the SIOCOUTQ guard and rely on the ISPD2_TLM_SND_BUF_MARGIN headroom
	// the guarded large 0xA0 frame left in the socket send buffer -- within
	// one iteration the worker sends a pipe's large MOTION_MAP frame BEFORE
	// that pipe's hist / curve group (tlm_worker send order; the 1Hz
	// ANNOUNCE tick runs even before the sampling loop and rides on the
	// previous iteration's guarded headroom), so reordering the worker's
	// send sequence or routing large frames through this unguarded path
	// can partial-write a small packet and desync the client byte stream
	for (i = 0; i < ISPD2_TLM_MAX_CLIENTS; ++i) {
		CVI_S32 s32Fd = g_tlm_client_fds[i];
		ssize_t sWriteRes;

		if (s32Fd < 0) {
			continue;
		}

		// large packet (MOTION_MAP): all-or-nothing. SIOCOUTQ reports
		// the bytes still in the send path (unsent + unacked); only
		// send when the whole frame fits below the socket send buffer
		// with margin -- otherwise the client drains slower than we
		// produce and even a non-blocking send() would partially write,
		// desyncing its byte stream until reconnect. Skip the whole
		// frame (skip-frame keeps it fresh); the outq check failing
		// also skips, never risk a partial write. SO_SNDBUF comes from
		// the per-client cache read back once at accept (0 = unknown ->
		// skip)
		if (bLargePacket) {
			CVI_S32 s32Outq = 0;

			if ((ioctl(s32Fd, SIOCOUTQ, &s32Outq) != 0) ||
				(g_tlm_client_sndbuf[i] <= 0)) {
				++u32SkipCnt;
				continue;
			}

			if (((uint32_t)s32Outq + u32TotalLen +
				ISPD2_TLM_SND_BUF_MARGIN) > (uint32_t)g_tlm_client_sndbuf[i]) {
				++u32SkipCnt;
				// rate-limit: first skip then every 128th
				if ((u32SkipCnt == 1) || ((u32SkipCnt & 0x7FU) == 0)) {
					ISP_DAEMON2_DEBUG_EX(LOG_DEBUG,
						"telemetry large frame skipped, client congested (%u skips)",
						u32SkipCnt);
				}
				continue;
			}
		}

		// MSG_NOSIGNAL: the daemon's libuv is a stub (no SIGPIPE
		// suppression) and rtsp_server's signal(SIGPIPE, IGN) is
		// config-dependent, so a client disconnect between our poll()
		// and this send must not raise SIGPIPE and kill the daemon
		sWriteRes = send(s32Fd, szBuf, u32TotalLen, MSG_NOSIGNAL);

		if (sWriteRes == (ssize_t)u32TotalLen) {
			continue;
		}

		if (sWriteRes < 0) {
			if ((errno == EAGAIN) || (errno == EWOULDBLOCK) || (errno == EINTR)) {
				++u32CongCnt;
				// rate-limit: first drop then every 128th
				if ((u32CongCnt == 1) || ((u32CongCnt & 0x7FU) == 0)) {
					ISP_DAEMON2_DEBUG_EX(LOG_DEBUG,
						"telemetry frame dropped, client congested (%u drops)",
						u32CongCnt);
				}
				continue;
			}

			// hard error (EPIPE / ECONNRESET / ...): dead connection
			tlm_client_remove(i, "write-error");
			continue;
		}

		// partial write on a small packet: drop the rest of this packet
		// for this client; its byte stream stays desynced until it
		// reconnects (client-side parser is required to survive bad
		// frames, spec §8)
		if (!bLargePacket) {
			++u32PartialCnt;
			if ((u32PartialCnt == 1) || ((u32PartialCnt & 0x7FU) == 0)) {
				ISP_DAEMON2_DEBUG_EX(LOG_NOTICE,
					"telemetry partial write (%u, fd=%d), packet dropped",
					u32PartialCnt, s32Fd);
			}
			continue;
		}

		// partial write on a large packet: a torn 32KB frame desyncs
		// the client byte stream beyond repair -- close the connection
		// so it reconnects cleanly instead of leaving a broken stream
		// up (the outq guard above makes this a rare backstop, and
		// closing here is safe: the client slot is emptied, the loop
		// only touches other slots, the next poll() rebuilds its set)
		++u32PartialCnt;
		tlm_client_remove(i, "partial-write");
	}
}

// -----------------------------------------------------------------------------
// large-packet send (MOTION_MAP 0xA0 class): same wire framing, client
// fan-out and all-or-nothing SIOCOUTQ guard as tlm_send_packet(), but
// sendmsg() gathers [len + header][payload] straight from the caller's
// buffer -- no 32KB-class copy into the szBuf assembly buffer. A partial
// write closes the connection (same backstop policy).
// -----------------------------------------------------------------------------
static void tlm_send_packet_gather(uint8_t u8MsgType, uint8_t u8Pipe, uint8_t u8Flags,
	uint32_t u32FrameId, const void *pvPayload, uint16_t u16PayloadLen)
{
	// [len prefix (4B)][22B header] in a small stack buffer; the payload
	// follows as the second iovec, zero-copy from the caller
	uint8_t au8Hdr[4 + ISPD2_TLM_HDR_SIZE];
	uint32_t u32TotalLen = 4U + ISPD2_TLM_HDR_SIZE + u16PayloadLen;
	static CVI_U32 u32CongCnt;	// EAGAIN-class send failures
	static CVI_U32 u32SkipCnt;	// whole-frame skips (outq guard)
	static CVI_U32 u32PartialCnt;	// partial writes (stream desync)
	uint32_t i;

	tlm_fill_frame_hdr(au8Hdr, u8MsgType, u8Pipe, u8Flags, u32FrameId, u16PayloadLen);

	for (i = 0; i < ISPD2_TLM_MAX_CLIENTS; ++i) {
		CVI_S32 s32Fd = g_tlm_client_fds[i];
		struct iovec astIov[2];
		struct msghdr stMsg = {};
		ssize_t sWriteRes;

		if (s32Fd < 0) {
			continue;
		}

		// all-or-nothing SIOCOUTQ guard, same policy as tlm_send_packet();
		// SO_SNDBUF comes from the per-client cache read back once at
		// accept (0 = unknown -> skip)
		{
			CVI_S32 s32Outq = 0;

			if ((ioctl(s32Fd, SIOCOUTQ, &s32Outq) != 0) ||
				(g_tlm_client_sndbuf[i] <= 0)) {
				++u32SkipCnt;
				continue;
			}

			if (((uint32_t)s32Outq + u32TotalLen +
				ISPD2_TLM_SND_BUF_MARGIN) > (uint32_t)g_tlm_client_sndbuf[i]) {
				++u32SkipCnt;
				// rate-limit: first skip then every 128th
				if ((u32SkipCnt == 1) || ((u32SkipCnt & 0x7FU) == 0)) {
					ISP_DAEMON2_DEBUG_EX(LOG_DEBUG,
						"telemetry large frame skipped, client congested (%u skips)",
						u32SkipCnt);
				}
				continue;
			}
		}

		astIov[0].iov_base = au8Hdr;
		astIov[0].iov_len = 4 + ISPD2_TLM_HDR_SIZE;
		astIov[1].iov_base = (void *)(uintptr_t)pvPayload;
		astIov[1].iov_len = u16PayloadLen;
		stMsg.msg_iov = astIov;
		stMsg.msg_iovlen = 2;

		// MSG_NOSIGNAL: see tlm_send_packet()
		sWriteRes = sendmsg(s32Fd, &stMsg, MSG_NOSIGNAL);

		if (sWriteRes == (ssize_t)u32TotalLen) {
			continue;
		}

		if (sWriteRes < 0) {
			if ((errno == EAGAIN) || (errno == EWOULDBLOCK) || (errno == EINTR)) {
				++u32CongCnt;
				// rate-limit: first drop then every 128th
				if ((u32CongCnt == 1) || ((u32CongCnt & 0x7FU) == 0)) {
					ISP_DAEMON2_DEBUG_EX(LOG_DEBUG,
						"telemetry frame dropped, client congested (%u drops)",
						u32CongCnt);
				}
				continue;
			}

			// hard error (EPIPE / ECONNRESET / ...): dead connection
			tlm_client_remove(i, "write-error");
			continue;
		}

		// partial write on a large packet: a torn frame desyncs the
		// client byte stream beyond repair -- close the connection so
		// it reconnects cleanly (the outq guard above makes this a
		// rare backstop)
		++u32PartialCnt;
		tlm_client_remove(i, "partial-write");
	}
}

// -----------------------------------------------------------------------------
// msg 0xA0 MOTION_MAP: every-frame TNR MO motion map snapshot from libisp
// (2bpp packing already done in the libisp post_eof snapshot, just add the header)
// -----------------------------------------------------------------------------
static void tlm_send_motion_map(VI_PIPE ViPipe)
{
	// header + 2bpp data in one contiguous payload; worker thread only,
	// so the static buffer has a single user
	static uint8_t sau8Payload[sizeof(ispd2_tlm_mo_map_t) + ISPD2_TLM_MO_MAP_DATA_MAX];
	ispd2_tlm_mo_map_t *ptMo = (ispd2_tlm_mo_map_t *)sau8Payload;
	CVI_MMAP_STS_INFO_S stInfo;

	// silently absent while 3DNR is off (mo buffer size 0) or the pipe is
	// not streaming: this polls every frame, failures must not spam.
	// u32BufSize is the real data-area size of sau8Payload, so a geometry
	// that would overflow the buffer fails inside libisp without writing
	if (CVI_ISP_GetMmapSts(ViPipe, sau8Payload + sizeof(*ptMo),
		ISPD2_TLM_MO_MAP_DATA_MAX, &stInfo) != CVI_SUCCESS) {
		return;
	}

	if ((stInfo.u16Format != 0) || (stInfo.u32DataSize == 0) ||
		(stInfo.u32DataSize > ISPD2_TLM_MO_MAP_DATA_MAX) ||
		((uint32_t)stInfo.u16Stride2bpp * stInfo.u16MapH != stInfo.u32DataSize)) {
		return;
	}

	ptMo->map_w = stInfo.u16MapW;
	ptMo->map_h = stInfo.u16MapH;
	ptMo->stride_2bpp = stInfo.u16Stride2bpp;
	ptMo->format = stInfo.u16Format;

	// header frame_id is the snapshot's own id (recorded by post_eof when
	// the mo buffer was copied), NOT the polled GetFrameID value at the
	// worker -- the polled id can be one frame ahead of the snapshot, and
	// header and payload must describe the same frame
	tlm_send_packet_gather(ISPD2_TLM_MSG_MOTION_MAP, (uint8_t)ViPipe,
		ISPD2_TLM_FLAG_ENABLED, stInfo.u32FrameId, sau8Payload,
		(uint16_t)(sizeof(*ptMo) + stInfo.u32DataSize));
}

// -----------------------------------------------------------------------------
// per-pipe snapshot + send (one packet per module type)
// -----------------------------------------------------------------------------
static void tlm_collect_and_send_pipe(VI_PIPE ViPipe, uint32_t u32FrameId)
{
	const struct sop_vip_isp_post_cfg *ptPost = get_post_tuning_buf_addr(ViPipe);
	const struct sop_vip_isp_post_tun_cfg *ptNode = NULL;
	ISP_EXP_INFO_S stExpInfo = {};
	ISP_INNER_STATE_INFO_S stInner = {};
	CVI_BOOL bInnerOk = CVI_FALSE;
	uint32_t u32NodeIdx;
	uint8_t u8Flags;
	uint32_t i;

	if (ptPost == NULL) {
		return;
	}

	// node the VI driver consumes == last config committed to hardware
	u32NodeIdx = ptPost->tun_idx;

	if (u32NodeIdx >= TUNING_NODE_NUM) {
		u32NodeIdx = 0;
	}

	ptNode = &ptPost->tun_cfg[u32NodeIdx];

	// inner-state stats shared by the DRC / DCI / LSC hist blocks below;
	// LSC hist is always-on, so query unconditionally (on failure the
	// hist fields stay zero-filled and only the curves still go out)
	if (CVI_ISP_QueryInnerStateInfo(ViPipe, &stInner) == CVI_SUCCESS) {
		bInnerOk = CVI_TRUE;
	} else {
		ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "telemetry QueryInnerStateInfo(%d) fail", ViPipe);
	}

	// msg 0x10 AE hist (G) + msg 0x90 AE info, always enabled 1
	if (CVI_ISP_QueryExposureInfo(ViPipe, &stExpInfo) == CVI_SUCCESS) {
		ispd2_tlm_ae_hist_t tAeHist;

		memset(&tAeHist, 0, sizeof(tAeHist));
		u8Flags = ISPD2_TLM_FLAG_ENABLED;
		if (tlm_hist_u32_to_u16_checked(stExpInfo.au32AE_Hist256Value,
			tAeHist.g_hist, HIST_NUM)) {
			u8Flags |= ISPD2_TLM_FLAG_HIST_VALID;
		}
		tlm_send_packet(ISPD2_TLM_MSG_AE_HIST, (uint8_t)ViPipe,
			u8Flags, u32FrameId, &tAeHist, sizeof(tAeHist));

		ispd2_tlm_ae_t tAe;

		memset(&tAe, 0, sizeof(tAe));
		tAe.inttime_le = stExpInfo.u32ExpTime;
		tAe.inttime_se = stExpInfo.u32ShortExpTime;
		tAe.again_le = stExpInfo.u32AGain;
		tAe.dgain_le = stExpInfo.u32DGain;
		tAe.ispgain_le = stExpInfo.u32ISPDGain;
		tAe.again_se = stExpInfo.u32AGainSF;
		tAe.dgain_se = stExpInfo.u32DGainSF;
		tAe.ispgain_se = stExpInfo.u32ISPDGainSF;
		tAe.lum_avg = stExpInfo.u8AveLum;
		tAe.hist_err = stExpInfo.s16HistError;
		tAe.fps_x100 = (uint16_t)(stExpInfo.u32Fps & 0xFFFFU);
		tAe.iso_le = stExpInfo.u32ISO;
		tAe.iso_se = stExpInfo.u32ISOSF;
		tAe.wdr_exp_ratio = stExpInfo.u32WDRExpRatio;
		tAe.light_value_x100 = (int32_t)(stExpInfo.fLightValue * 100);

		tlm_send_packet(ISPD2_TLM_MSG_AE, (uint8_t)ViPipe,
			ISPD2_TLM_FLAG_ENABLED, u32FrameId, &tAe, sizeof(tAe));
	} else {
		ISP_DAEMON2_DEBUG_EX(LOG_WARNING, "telemetry QueryExposureInfo(%d) fail", ViPipe);
	}

	// msg 0x20 DRC
	{
		ispd2_tlm_drc_t tDrc;
		ISP_DRC_ATTR_S stDrcAttr = {};

		memset(&tDrc, 0, sizeof(tDrc));
		u8Flags = ptNode->drc_cfg.drc_enable ? ISPD2_TLM_FLAG_ENABLED : 0;

		if (u8Flags) {
			if (CVI_ISP_GetDRCAttr(ViPipe, &stDrcAttr) == CVI_SUCCESS) {
				// 0=manual 1=auto per spec §3.3
				tDrc.auto_mode = (stDrcAttr.enOpType == OP_TYPE_AUTO) ? 1 : 0;
			} else {
				ISP_DAEMON2_DEBUG_EX(LOG_DEBUG, "telemetry GetDRCAttr(%d) fail, auto_mode=0",
					ViPipe);
				// auto_mode stays 0 (memset above) on failure
			}
			tDrc.strength = (uint32_t)ptNode->drc_cfg.drc_strength;
			tlm_drc_fill_outbld(&ptNode->drc_cfg, &tDrc);

			// cv190x has no DRC hist hw (kernel chain deleted in
			// vendor 53194bfb), wire carries no hist section
		}

		tlm_send_packet(ISPD2_TLM_MSG_DRC, (uint8_t)ViPipe, u8Flags,
			u32FrameId, &tDrc, (u8Flags ? (uint16_t)sizeof(tDrc) : 0));
	}

	// msg 0x30 GAMMA
	{
		ispd2_tlm_gamma_t tGamma;

		memset(&tGamma, 0, sizeof(tGamma));
		u8Flags = ptNode->gamma_cfg.enable ? ISPD2_TLM_FLAG_ENABLED : 0;

		if (u8Flags) {
			// cv190x gamma lut is 82 entries (cv184x: 256); the wire
			// lut[82] is an exact fit, this is a full copy of the live
			// lut (memset above covers the disabled case)
			memcpy(tGamma.lut, ptNode->gamma_cfg.lut, sizeof(ptNode->gamma_cfg.lut));
		}

		tlm_send_packet(ISPD2_TLM_MSG_GAMMA, (uint8_t)ViPipe, u8Flags,
			u32FrameId, &tGamma, (u8Flags ? (uint16_t)sizeof(tGamma) : 0));
	}

	// msg 0x40 DCI
	{
		ispd2_tlm_dci_t tDci;

		memset(&tDci, 0, sizeof(tDci));
		u8Flags = ptNode->dci_cfg.dci_enable ? ISPD2_TLM_FLAG_ENABLED : 0;

		if (u8Flags) {
			for (i = 0; i < 256; ++i) {
				tDci.out_lut[i] = ptNode->dci_cfg.dci_ygamma_curve[i];
			}

			// v5: dci_hist with pattern guard (flags bit1)
			if (bInnerOk &&
				tlm_hist_u32_to_u16_checked(stInner.dci_hist,
					tDci.dci_hist, DCI_HIST_BINS_NUM)) {
				u8Flags |= ISPD2_TLM_FLAG_HIST_VALID;
			}
		}

		tlm_send_packet(ISPD2_TLM_MSG_DCI, (uint8_t)ViPipe, u8Flags,
			u32FrameId, &tDci, (u8Flags ? (uint16_t)sizeof(tDci) : 0));
	}

	// msg 0x50 YCUR
	{
		ispd2_tlm_ycur_t tYcur;

		memset(&tYcur, 0, sizeof(tYcur));
		u8Flags = ptNode->ycur_cfg.enable ? ISPD2_TLM_FLAG_ENABLED : 0;

		if (u8Flags) {
			memcpy(tYcur.iir_lut, ptNode->ycur_cfg.lut, sizeof(tYcur.iir_lut));
			tYcur.last_point = ptNode->ycur_cfg.lut_256;
		}

		tlm_send_packet(ISPD2_TLM_MSG_YCUR, (uint8_t)ViPipe, u8Flags,
			u32FrameId, &tYcur, (u8Flags ? (uint16_t)sizeof(tYcur) : 0));
	}

	// msg 0x60 LSC hist (R/G/B), always enabled 1 (stats block always
	// on); v5: pattern guard per channel -- every channel is checked and
	// an invalid one is zeroed individually, but flags bit1 is set only
	// when all three pass (packet-level validity; client draws nothing
	// on bit1=0)
	{
		ispd2_tlm_lsc_hist_t tLscHist;
		CVI_BOOL bHistOkR = CVI_FALSE;
		CVI_BOOL bHistOkG = CVI_FALSE;
		CVI_BOOL bHistOkB = CVI_FALSE;

		memset(&tLscHist, 0, sizeof(tLscHist));
		u8Flags = ISPD2_TLM_FLAG_ENABLED;

		if (bInnerOk) {
			bHistOkR = tlm_hist_u32_to_u16_checked(stInner.rlsc_hist_r,
				tLscHist.rlsc_hist[0], RLSC_HIST_BINS_NUM);
			bHistOkG = tlm_hist_u32_to_u16_checked(stInner.rlsc_hist_g,
				tLscHist.rlsc_hist[1], RLSC_HIST_BINS_NUM);
			bHistOkB = tlm_hist_u32_to_u16_checked(stInner.rlsc_hist_b,
				tLscHist.rlsc_hist[2], RLSC_HIST_BINS_NUM);

			if (bHistOkR && bHistOkG && bHistOkB) {
				u8Flags |= ISPD2_TLM_FLAG_HIST_VALID;
			}
		}

		tlm_send_packet(ISPD2_TLM_MSG_LSC_HIST, (uint8_t)ViPipe,
			u8Flags, u32FrameId, &tLscHist, sizeof(tLscHist));
	}

	// msg 0x80 AWB info, always enabled 1
	{
		ISP_WB_INFO_S stWbInfo = {};
		ispd2_tlm_awb_t tAwb;

		memset(&tAwb, 0, sizeof(tAwb));

		if (CVI_ISP_QueryWBInfo(ViPipe, &stWbInfo) == CVI_SUCCESS) {
			tAwb.wb_gain[0] = stWbInfo.u16Rgain;
			tAwb.wb_gain[1] = stWbInfo.u16Grgain;
			tAwb.wb_gain[2] = stWbInfo.u16Gbgain;
			tAwb.wb_gain[3] = stWbInfo.u16Bgain;
			tAwb.color_temp = stWbInfo.u16ColorTemp;

			tlm_send_packet(ISPD2_TLM_MSG_AWB, (uint8_t)ViPipe,
				ISPD2_TLM_FLAG_ENABLED, u32FrameId, &tAwb, sizeof(tAwb));
		} else {
			ISP_DAEMON2_DEBUG_EX(LOG_WARNING, "telemetry QueryWBInfo(%d) fail", ViPipe);
		}
	}
}

// -----------------------------------------------------------------------------
// ANNOUNCE
// -----------------------------------------------------------------------------
static void tlm_send_announce(const tlm_cfg_t *ptCfg)
{
	ispd2_tlm_announce_t tAnnounce;

	memset(&tAnnounce, 0, sizeof(tAnnounce));
	tAnnounce.interval_frames = ptCfg->u32IntervalFrames;
	tAnnounce.tcp_port = g_tlm_listen_port;	// v7: actual listen port (a
							// client is connected, so
							// the server is up)
	tAnnounce.pipes_bitmask = tlm_get_pipes_bitmask();
	tAnnounce.mode = 0;	// reserved, always 0 (v2 send modes retired)
	tAnnounce.soc_series = ISPD2_TLM_SERIES;	// v8: reserved byte split,
							// memset above keeps the
							// remaining byte zero
	tlm_get_host_ip(tAnnounce.host_ip, sizeof(tAnnounce.host_ip));
	snprintf(tAnnounce.fw_version, sizeof(tAnnounce.fw_version), "%d.%d.%d.%d",
		ISP_DAEMON2_VERSION_MAJOR, ISP_DAEMON2_VERSION_MINOR,
		ISP_DAEMON2_VERSION_REVISION, ISP_DAEMON2_VERSION_BUILD);

	tlm_send_packet(ISPD2_TLM_MSG_ANNOUNCE, 0, ISPD2_TLM_FLAG_ENABLED, 0,
		&tAnnounce, sizeof(tAnnounce));
}

// -----------------------------------------------------------------------------
// libisp mo snapshot gate: mirror the effective MoMap state into the libisp
// shared runtime (per pipe) so post_eof skips the per-frame mo buffer
// invalidate + 2bpp pack + snapshot copy while nobody consumes 0xA0 frames.
// CVI_ISP_SetMmapSnapEnable rejects pipes this process has not mapped (their
// runtime keeps the zero-default gate); called from the RPC thread at the
// SetTelemetryAttr transitions and from start / stop, plus the worker's 1Hz
// ANNOUNCE tick re-push (see tlm_worker) -- all idempotent plain bool
// writes into shared memory (no atomic, no lock)
//
// The RPC-side switch (CVI_ISP_SetMmapSnapEnable JSON handler, gate host is
// this file) is OR-ed in here instead of at the call sites: a snapshot opened
// over RPC must survive the telemetry-side pushes (page switch off / stop /
// 1Hz self-heal), and every call site keeps its own telemetry semantics.
// g_tlm_lock is taken only to snapshot the flag -- never held across the
// apply (callers are lock-free here by contract).
// -----------------------------------------------------------------------------
static void tlm_apply_mo_snap_en(CVI_BOOL bEnable)
{
	CVI_BOOL bRpcEn;

	pthread_mutex_lock(&g_tlm_lock);
	bRpcEn = g_bMoSnapRpcEn;
	pthread_mutex_unlock(&g_tlm_lock);

	if (bRpcEn) {
		bEnable = CVI_TRUE;
	}

	for (VI_PIPE ViPipe = 0; ViPipe < VI_MAX_PIPE_NUM; ++ViPipe) {
		(void)CVI_ISP_SetMmapSnapEnable(ViPipe, bEnable);
	}
}

// RPC gate setter/getter (exported, see cvi_ispd2_telemetry.h). The setter
// re-pushes the resulting effective state -- the current telemetry state OR
// the new RPC bit -- so the libisp runtime converges immediately instead of
// waiting for the worker's 1Hz self-heal tick. tlm_apply_mo_snap_en() must
// not run under g_tlm_lock, hence the unlock before the push.
void CVI_ISPD2_Telemetry_SetMmapSnapRpcEn(CVI_BOOL bEnable)
{
	tlm_cfg_t tCfg;

	bEnable = bEnable ? CVI_TRUE : CVI_FALSE;

	pthread_mutex_lock(&g_tlm_lock);
	g_bMoSnapRpcEn = bEnable;
	tCfg = g_tlm_cfg;
	pthread_mutex_unlock(&g_tlm_lock);

	tlm_apply_mo_snap_en(tCfg.bEnable ? tCfg.bMoMapEn : CVI_FALSE);
}

CVI_BOOL CVI_ISPD2_Telemetry_GetMmapSnapRpcEn(void)
{
	CVI_BOOL bEnable;

	pthread_mutex_lock(&g_tlm_lock);
	bEnable = g_bMoSnapRpcEn;
	pthread_mutex_unlock(&g_tlm_lock);

	return bEnable;
}

// -----------------------------------------------------------------------------
// worker thread
// -----------------------------------------------------------------------------
static void *tlm_worker(void *pvArg)
{
	uint32_t au32LastFid[VI_MAX_PIPE_NUM];
	uint32_t au32LastMoFid[VI_MAX_PIPE_NUM];
	uint32_t u32LastAnnounceMs = 0;

	UNUSED(pvArg);

	prctl(PR_SET_NAME, "ispd2_telemetry");

	memset(au32LastFid, 0, sizeof(au32LastFid));
	memset(au32LastMoFid, 0, sizeof(au32LastMoFid));
	g_tlm_start_ms = tlm_mono_ms();
	u32LastAnnounceMs = g_tlm_start_ms;

	while (g_tlm_running) {
		tlm_cfg_t tCfgSnap;
		struct pollfd astPoll[2 + ISPD2_TLM_MAX_CLIENTS];
		uint32_t u32ClientsBefore = 0;
		CVI_BOOL bAccepted = CVI_FALSE;
		CVI_S32 s32PollRes;
		int s32TimeoutMs;
		uint32_t i;

		pthread_mutex_lock(&g_tlm_lock);
		tCfgSnap = g_tlm_cfg;
		pthread_mutex_unlock(&g_tlm_lock);

		if (!tCfgSnap.bEnable) {
			// defensive park: the stop path joins us shortly
			usleep(100 * 1000);
			continue;
		}

		// build the poll set: [0] wake pipe, [1] listen, [2..] clients
		memset(&astPoll, 0, sizeof(astPoll));
		astPoll[0].fd = g_tlm_wake_pipe[0];
		astPoll[0].events = POLLIN;
		astPoll[1].fd = g_tlm_listen_fd;
		astPoll[1].events = POLLIN;
		for (i = 0; i < ISPD2_TLM_MAX_CLIENTS; ++i) {
			astPoll[2 + i].fd = g_tlm_client_fds[i];
			astPoll[2 + i].events = POLLIN;
			if (g_tlm_client_fds[i] >= 0) {
				++u32ClientsBefore;
			}
		}

		// poll cadence drives the N-frame sampling check (25fps nominal,
		// ~interval/2, clamped); with no client connected acquisition is
		// off, so wait indefinitely for a connect or stop event (parked)
		{
			CVI_U32 u32PollMs = tCfgSnap.u32IntervalFrames * 1000 / 25 / 2;

			if (u32PollMs < 20) {
				u32PollMs = 20;
			}
			if (u32PollMs > 500) {
				u32PollMs = 500;
			}
			// MOTION_MAP samples per frame (33ms period at 30fps): the
			// interval/2 cadence above would drop frames at the source,
			// so poll at 15ms while that group is on -- two wake-ups per
			// frame period still observe every frame_id change, at the
			// worst 15ms extra acquisition latency; GetFrameID is an
			// in-process memory read, the wake-up cost is negligible
			if (tCfgSnap.bMoMapEn && (u32PollMs > 15)) {
				u32PollMs = 15;
			}
			s32TimeoutMs = (u32ClientsBefore > 0) ? (int)u32PollMs : -1;
		}

		s32PollRes = poll(astPoll, (nfds_t)(2 + ISPD2_TLM_MAX_CLIENTS), s32TimeoutMs);

		if (s32PollRes < 0) {
			if (errno == EINTR) {
				continue;
			}
			// unexpected poll failure: back off, never spin
			usleep(100 * 1000);
			continue;
		}

		// stop wake-up: drain the pipe (O_NONBLOCK read, never blocks)
		if (astPoll[0].revents & POLLIN) {
			char szDrain[16];

			while (read(g_tlm_wake_pipe[0], szDrain, sizeof(szDrain)) > 0) {
			}
		}

		// listen socket trouble: not recoverable from here, back off to
		// avoid a hot loop (the RPC start/stop path owns the fd)
		if (astPoll[1].revents & (POLLERR | POLLHUP | POLLNVAL)) {
			ISP_DAEMON2_DEBUG_EX(LOG_ERR,
				"telemetry listen fd poll error (revents=0x%x)",
				(unsigned int)astPoll[1].revents);
			usleep(100 * 1000);
		}

		// new connections (non-blocking accept, drain the backlog)
		if (astPoll[1].revents & POLLIN) {
			for (;;) {
				CVI_S32 s32NewFd = accept(g_tlm_listen_fd, NULL, NULL);

				if (s32NewFd < 0) {
					if (errno == EINTR) {
						continue;
					}
					break;	// EAGAIN = drained; other errors retry next poll
				}

				// non-blocking writes + no Nagle coalescing latency
				{
					int s32Flags = fcntl(s32NewFd, F_GETFL, 0);

					if (s32Flags >= 0) {
						(void)fcntl(s32NewFd, F_SETFL, s32Flags | O_NONBLOCK);
					}
				}
				{
					int s32One = 1;

					if (setsockopt(s32NewFd, IPPROTO_TCP, TCP_NODELAY,
						&s32One, sizeof(s32One)) != 0) {
						// non-fatal: only adds minor coalescing latency
						ISP_DAEMON2_DEBUG_EX(LOG_DEBUG,
							"telemetry TCP_NODELAY fail, errno=%d", errno);
					}
				}
				{
					// headroom for the large-packet all-or-nothing
					// send (MOTION_MAP frames): the kernel doubles
					// the value and wmem_max may clamp it -- read
					// the actual value back once here and cache it
					// per client, the per-frame congestion check
					// then needs no getsockopt (0 on failure ->
					// the guard conservatively skips large frames)
					int s32SndBuf = (int)ISPD2_TLM_SND_BUF_SIZE;
					socklen_t u32OptLen = sizeof(s32SndBuf);

					if (setsockopt(s32NewFd, SOL_SOCKET, SO_SNDBUF,
						&s32SndBuf, sizeof(s32SndBuf)) != 0) {
						// non-fatal: the check still applies against
						// whatever buffer the socket ends up with
						ISP_DAEMON2_DEBUG_EX(LOG_DEBUG,
							"telemetry SO_SNDBUF fail, errno=%d", errno);
					}
					if (getsockopt(s32NewFd, SOL_SOCKET, SO_SNDBUF,
						&s32SndBuf, &u32OptLen) != 0) {
						ISP_DAEMON2_DEBUG_EX(LOG_DEBUG,
							"telemetry SO_SNDBUF readback fail, errno=%d", errno);
						s32SndBuf = 0;
					}

					if (!tlm_client_add(s32NewFd, s32SndBuf)) {
						close(s32NewFd);
						ISP_DAEMON2_DEBUG_EX(LOG_NOTICE,
							"telemetry client limit reached (%u), refusing",
							ISPD2_TLM_MAX_CLIENTS);
						continue;
					}
				}

				bAccepted = CVI_TRUE;
			}

			if (bAccepted) {
				if (u32ClientsBefore == 0) {
					// first connection: reset the per-pipe frame
					// baseline to 0; the first sample then fires once
					// frame_id >= interval_frames -- i.e. on the next
					// cycle when the stream was already running, or
					// after up to interval_frames/25fps (~0.6s at the
					// default 15) when it just started
					memset(au32LastFid, 0, sizeof(au32LastFid));
					memset(au32LastMoFid, 0, sizeof(au32LastMoFid));
				}
				// spec §3.2: a client gets an ANNOUNCE right after
				// connecting (sent to all, cheap)
				tlm_send_announce(&tCfgSnap);
				u32LastAnnounceMs = tlm_mono_ms();
			}
		}

		// prune dead clients: EPOLLHUP / EPOLLERR equivalents, EOF
		for (i = 0; i < ISPD2_TLM_MAX_CLIENTS; ++i) {
			short s16Revents;

			if (g_tlm_client_fds[i] < 0) {
				continue;
			}

			s16Revents = astPoll[2 + i].revents;

			if (s16Revents & (POLLERR | POLLHUP | POLLNVAL)) {
				tlm_client_remove(i, "poll-hup");
				continue;
			}

			if (s16Revents & POLLIN) {
				// clients never send: drain to keep POLLIN clear and
				// detect EOF (recv 0); bounded so a flooding client
				// cannot pin the worker
				char szDrain[256];
				uint32_t u32Drains = 0;
				CVI_BOOL bDead = CVI_FALSE;

				while (u32Drains++ < 32U) {
					ssize_t s32RecvRes = recv(g_tlm_client_fds[i],
						szDrain, sizeof(szDrain), MSG_DONTWAIT);

					if (s32RecvRes == 0) {
						bDead = CVI_TRUE;	// orderly shutdown
						break;
					}
					if (s32RecvRes < 0) {
						if ((errno == EAGAIN) || (errno == EWOULDBLOCK) ||
							(errno == EINTR)) {
							break;
						}
						bDead = CVI_TRUE;
						break;
					}
				}

				if (bDead) {
					tlm_client_remove(i, "closed");
				}
			}
		}

		// connection-driven: no client, no acquisition (listen stays up)
		if (g_tlm_client_count == 0) {
			continue;
		}

		// ANNOUNCE heartbeat, 1Hz while connected
		{
			uint32_t u32NowMs = tlm_mono_ms();

			if ((u32NowMs - u32LastAnnounceMs) >= ISPD2_TLM_ANNOUNCE_PERIOD_MS) {
				u32LastAnnounceMs = u32NowMs;
				tlm_send_announce(&tCfgSnap);

				// gate self-heal re-push, same 1Hz cadence: the one-shot
				// pushes (SetTelemetryAttr / start / stop) can be lost
				// silently -- a push while the pipe is not yet mapped is
				// rejected by CVI_ISP_SetMmapSnapEnable, and a pipe (re)init
				// afterwards memsets the runtime gate back to FALSE, so
				// late-starting and restarted pipes end up with 0xA0
				// sampling dead and nobody left to re-push. Re-pushing the
				// effective value (Enable AND MoMap) here converges both
				// cases within 1s; worker-thread context, no lock
				// contention (per-pipe plain bool write, unmapped pipes
				// are harmlessly rejected API-side)
				tlm_apply_mo_snap_en(tCfgSnap.bEnable ?
					tCfgSnap.bMoMapEn : CVI_FALSE);
			}
		}

		// both module groups off: nothing to sample, only the 1Hz
		// ANNOUNCE heartbeat above keeps going
		if (!tCfgSnap.bIspInfoEn && !tCfgSnap.bMoMapEn) {
			continue;
		}

		// frame-triggered sampling, per pipe
		for (VI_PIPE ViPipe = 0; ViPipe < VI_MAX_PIPE_NUM; ++ViPipe) {
			CVI_U32 u32FrameId = 0;

			if (g_tlm_client_count == 0) {
				break;
			}

			// Dependency (do not reorder): CVI_ISP_GetFrameID() success is
			// the ONLY door into tlm_collect_and_send_pipe(). libisp's
			// isp_tun_buf_unmap() does NOT clear post_vir[], so after a pipe
			// is stopped/unmapped get_post_tuning_buf_addr() may still return
			// a stale pointer; GetFrameID fails for such a pipe and skips
			// collection before we dereference the tuning mirror. We cannot
			// fix libisp from here (out of scope), so this gate is load-bearing.
			if (get_post_tuning_buf_addr(ViPipe) == NULL) {
				au32LastFid[ViPipe] = 0;
				au32LastMoFid[ViPipe] = 0;
				continue;
			}

			if (CVI_ISP_GetFrameID(ViPipe, &u32FrameId) != CVI_SUCCESS) {
				continue;
			}

			// MOTION_MAP ignores interval_frames: sample on every
			// frame_id change so the overlay refreshes per frame; the
			// switch off also stops the collection (no CPU is spent
			// packing a map nobody reads; the libisp-side snapshot gate
			// is switched off with it, see tlm_apply_mo_snap_en).
			// Send order (do not reorder, see the constraint note in
			// tlm_send_packet): this guarded large frame goes out BEFORE
			// the unguarded small packets of the hist / curve group
			// below in the same iteration
			if (tCfgSnap.bMoMapEn) {
				if (au32LastMoFid[ViPipe] != u32FrameId) {
					au32LastMoFid[ViPipe] = u32FrameId;
					tlm_send_motion_map(ViPipe);
				}
			} else {
				au32LastMoFid[ViPipe] = u32FrameId;
			}

			// hist / curve group: legacy interval gating
			if ((uint32_t)(u32FrameId - au32LastFid[ViPipe]) < tCfgSnap.u32IntervalFrames) {
				continue;
			}

			au32LastFid[ViPipe] = u32FrameId;

			if (tCfgSnap.bIspInfoEn) {
				tlm_collect_and_send_pipe(ViPipe, u32FrameId);
			}
		}
	}

	return NULL;
}

// -----------------------------------------------------------------------------
// start / stop (RPC thread context)
// -----------------------------------------------------------------------------
static CVI_S32 tlm_start_internal(CVI_U32 u32Port)
{
	struct sockaddr_in stLocalAddr;
	tlm_cfg_t tCfgSnap;
	CVI_S32 s32ListenFd;
	int s32One = 1;
	int s32Ret;
	uint32_t i;

	if (g_tlm_thread_valid) {
		return CVI_SUCCESS;
	}

	pthread_mutex_lock(&g_tlm_lock);
	tCfgSnap = g_tlm_cfg;
	pthread_mutex_unlock(&g_tlm_lock);

	s32ListenFd = socket(AF_INET, SOCK_STREAM, 0);

	if (s32ListenFd < 0) {
		ISP_DAEMON2_DEBUG_EX(LOG_ERR, "telemetry socket fail, errno=%d", errno);
		return CVI_FAILURE;
	}

	// survive quick enable toggles through TIME_WAIT
	(void)setsockopt(s32ListenFd, SOL_SOCKET, SO_REUSEADDR, &s32One, sizeof(s32One));

	// accept() is only called on poll-readable; non-blocking anyway
	{
		int s32Flags = fcntl(s32ListenFd, F_GETFL, 0);

		if (s32Flags >= 0) {
			(void)fcntl(s32ListenFd, F_SETFL, s32Flags | O_NONBLOCK);
		}
	}

	memset(&stLocalAddr, 0, sizeof(stLocalAddr));
	stLocalAddr.sin_family = AF_INET;
	stLocalAddr.sin_addr.s_addr = htonl(INADDR_ANY);
	stLocalAddr.sin_port = htons((uint16_t)u32Port);

	if (bind(s32ListenFd, (const struct sockaddr *)&stLocalAddr, sizeof(stLocalAddr)) != 0) {
		// fatal for a TCP server: no listen without a port
		ISP_DAEMON2_DEBUG_EX(LOG_ERR, "telemetry bind port %u fail, errno=%d",
			u32Port, errno);
		close(s32ListenFd);
		return CVI_FAILURE;
	}

	if (listen(s32ListenFd, (int)ISPD2_TLM_MAX_CLIENTS) != 0) {
		ISP_DAEMON2_DEBUG_EX(LOG_ERR, "telemetry listen fail, errno=%d", errno);
		close(s32ListenFd);
		return CVI_FAILURE;
	}

	if (pipe(g_tlm_wake_pipe) != 0) {
		ISP_DAEMON2_DEBUG_EX(LOG_ERR, "telemetry pipe fail, errno=%d", errno);
		close(s32ListenFd);
		return CVI_FAILURE;
	}

	// both ends non-blocking: the stop-path wake write must never block
	// the RPC thread, the drain read must never block the worker
	{
		int s32Flags = fcntl(g_tlm_wake_pipe[0], F_GETFL, 0);

		if (s32Flags >= 0) {
			(void)fcntl(g_tlm_wake_pipe[0], F_SETFL, s32Flags | O_NONBLOCK);
		}
		s32Flags = fcntl(g_tlm_wake_pipe[1], F_GETFL, 0);
		if (s32Flags >= 0) {
			(void)fcntl(g_tlm_wake_pipe[1], F_SETFL, s32Flags | O_NONBLOCK);
		}
	}

	g_tlm_listen_fd = s32ListenFd;
	g_tlm_listen_port = u32Port;
	for (i = 0; i < ISPD2_TLM_MAX_CLIENTS; ++i) {
		g_tlm_client_fds[i] = -1;
	}
	g_tlm_client_count = 0;
	memset(g_tlm_seq, 0, sizeof(g_tlm_seq));
	g_tlm_running = CVI_TRUE;

	s32Ret = pthread_create(&g_tlm_thread, NULL, tlm_worker, NULL);

	if (s32Ret != 0) {
		ISP_DAEMON2_DEBUG_EX(LOG_ERR, "telemetry pthread_create fail, ret=%d", s32Ret);
		g_tlm_running = CVI_FALSE;
		close(s32ListenFd);
		close(g_tlm_wake_pipe[0]);
		close(g_tlm_wake_pipe[1]);
		g_tlm_listen_fd = -1;
		g_tlm_listen_port = 0;
		g_tlm_wake_pipe[0] = -1;
		g_tlm_wake_pipe[1] = -1;
		return CVI_FAILURE;
	}

	g_tlm_thread_valid = CVI_TRUE;

	// worker is up: push the latched MoMap switch to the libisp snapshot
	// gate so 0xA0 sampling and snapshot production start in sync (fresh
	// config defaults to off; no-op plain bool write, idempotent)
	tlm_apply_mo_snap_en(tCfgSnap.bMoMapEn);

	ISP_DAEMON2_DEBUG_EX(LOG_NOTICE, "telemetry started (tcp_port=%u, interval=%u)",
		g_tlm_listen_port, tCfgSnap.u32IntervalFrames);

	return CVI_SUCCESS;
}

static void tlm_stop_internal(void)
{
	uint32_t i;

	if (!g_tlm_thread_valid) {
		return;
	}

	g_tlm_running = CVI_FALSE;

	// wake the worker out of poll(); the write end is O_NONBLOCK so this
	// never blocks the RPC thread (EAGAIN = wake already pending)
	if (g_tlm_wake_pipe[1] >= 0) {
		ssize_t sWriteRes = write(g_tlm_wake_pipe[1], "x", 1);

		(void)sWriteRes;
	}

	pthread_join(g_tlm_thread, NULL);
	g_tlm_thread_valid = CVI_FALSE;

	// worker is gone: close listen, wake pipe and client leftovers
	// (clients see the drop on their next write/read = ECONNRESET)
	for (i = 0; i < ISPD2_TLM_MAX_CLIENTS; ++i) {
		if (g_tlm_client_fds[i] >= 0) {
			close(g_tlm_client_fds[i]);
			g_tlm_client_fds[i] = -1;
		}
		g_tlm_client_sndbuf[i] = 0;
	}
	g_tlm_client_count = 0;

	// no consumer left: switch the libisp mo snapshot gate off so the
	// post_eof real-time path stops paying for snapshots (idempotent)
	tlm_apply_mo_snap_en(CVI_FALSE);

	if (g_tlm_listen_fd >= 0) {
		close(g_tlm_listen_fd);
		g_tlm_listen_fd = -1;
	}
	g_tlm_listen_port = 0;

	if (g_tlm_wake_pipe[0] >= 0) {
		close(g_tlm_wake_pipe[0]);
		g_tlm_wake_pipe[0] = -1;
	}
	if (g_tlm_wake_pipe[1] >= 0) {
		close(g_tlm_wake_pipe[1]);
		g_tlm_wake_pipe[1] = -1;
	}

	ISP_DAEMON2_DEBUG(LOG_NOTICE, "telemetry stopped");
}

uint32_t CVI_ISPD2_Telemetry_GetClientCount(void)
{
	// written by the worker only; diagnostic-grade read without a lock
	return (uint32_t)g_tlm_client_count;
}

// effective listen port for the RPC echo: the actual bound port while the
// server is up, the default otherwise (v7 spec §3.3 -- TcpPort mirrors the
// live port; a caller that never set one keeps seeing the default). RPC
// thread only, same access pattern as g_tlm_thread_valid above.
static CVI_U32 tlm_get_listen_port(void)
{
	return g_tlm_thread_valid ? g_tlm_listen_port : ISPD2_TLM_TCP_PORT;
}

void CVI_ISPD2_Telemetry_Uninit(void)
{
	pthread_mutex_lock(&g_tlm_lock);
	g_tlm_cfg.bEnable = CVI_FALSE;
	// daemon lifetime ends here: the RPC gate must not outlive it. The exit
	// path deliberately does NOT push the gate off itself -- destroy_pipe()
	// runs before isp_daemon2_uninit(), and CVI_ISP_SetMmapSnapEnable would
	// then write into a torn-down shared runtime (get_post_tuning_buf_addr()
	// still returns the stale pointer, so it is no guard). No consumer is
	// left either way: the process exits, and the next pipe init memsets the
	// runtime gate back to FALSE. If telemetry did start, tlm_stop_internal()
	// below is the one that closes the gate with its own push.
	g_bMoSnapRpcEn = CVI_FALSE;
	pthread_mutex_unlock(&g_tlm_lock);

	tlm_stop_internal();
}

// -----------------------------------------------------------------------------
// RPC: CVI_SetTelemetryAttr / CVI_GetTelemetryAttr (registered in
// cvi_ispd2_config_handler.c under the Daemon section)
// -----------------------------------------------------------------------------
static CVI_BOOL tlm_json_get_int(JSONObject *pJsonParams, const char *pszPath, CVI_S32 *ps32Val)
{
	JSONObject *pTempPtr = NULL;

	if (ISPD2_json_pointer_get(pJsonParams, pszPath, &pTempPtr) != 0) {
		return CVI_FALSE;
	}

	*ps32Val = ISPD2_json_object_get_int(pTempPtr);

	return CVI_TRUE;
}

static CVI_BOOL tlm_json_get_str(JSONObject *pJsonParams, const char *pszPath,
	const char **ppszVal)
{
	JSONObject *pTempPtr = NULL;

	if (ISPD2_json_pointer_get(pJsonParams, pszPath, &pTempPtr) != 0) {
		return CVI_FALSE;
	}

	// points into the params json object, valid through this callback only
	*ppszVal = ISPD2_json_object_get_string(pTempPtr);

	return (*ppszVal != NULL) ? CVI_TRUE : CVI_FALSE;
}

CVI_S32 CVI_ISPD2_CBFunc_SetTelemetryAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	tlm_cfg_t tNewCfg;
	CVI_S32 s32TmpInt = 0;
	const char *pszTmpStr = NULL;
	CVI_BOOL bPortPresent = CVI_FALSE;
	CVI_U32 u32Port = 0;
	char szErrMsg[128];

	pthread_mutex_lock(&g_tlm_lock);
	tNewCfg = g_tlm_cfg;
	pthread_mutex_unlock(&g_tlm_lock);

	// partial update: every key optional, missing keys keep current values
	if (tlm_json_get_int(ptContentIn->pParams, "/Enable", &s32TmpInt)) {
		tNewCfg.bEnable = s32TmpInt ? CVI_TRUE : CVI_FALSE;
	}

	if (tlm_json_get_int(ptContentIn->pParams, "/IntervalFrames", &s32TmpInt)) {
		if (s32TmpInt < 1) {
			snprintf(szErrMsg, sizeof(szErrMsg),
				"Invalid IntervalFrames : %d (>= 1 required)", s32TmpInt);
			CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INVALID_PARAMS, szErrMsg);
			return CVI_FAILURE;
		}
		tNewCfg.u32IntervalFrames = (CVI_U32)s32TmpInt;
	}

	// v7: optional listen port. Valid only when the resulting state is
	// enabled; a disable request ignores Port entirely (spec §3.3)
	bPortPresent = tlm_json_get_int(ptContentIn->pParams, "/Port", &s32TmpInt);
	if (bPortPresent) {
		u32Port = (CVI_U32)s32TmpInt;
	}
	if (bPortPresent && tNewCfg.bEnable &&
		((u32Port < 1024U) || (u32Port > 65535U))) {
		snprintf(szErrMsg, sizeof(szErrMsg),
			"Invalid Port : %d (1024 - 65535 required)", s32TmpInt);
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INVALID_PARAMS, szErrMsg);
		return CVI_FAILURE;
	}

	// page switches: which message groups this board sends. Missing keys
	// keep the current values; on a fresh config IspInfo defaults on (the
	// legacy stream, unchanged for old clients) and MoMap defaults off --
	// 0xA0 frames are 32KB class and would overflow the 4KB frame cap of
	// old qplayer builds, so the new client opts in explicitly (tab enters
	// the MOTION page -> SetTelemetryAttr MoMap=1)
	if (tlm_json_get_int(ptContentIn->pParams, "/IspInfo", &s32TmpInt)) {
		tNewCfg.bIspInfoEn = s32TmpInt ? CVI_TRUE : CVI_FALSE;
	}

	if (tlm_json_get_int(ptContentIn->pParams, "/MoMap", &s32TmpInt)) {
		tNewCfg.bMoMapEn = s32TmpInt ? CVI_TRUE : CVI_FALSE;
	}

	// v2 compatibility: Mode / DstIp / DstPort are parsed but ignored; the
	// v6 transport is a TCP server on the (v7 configurable) listen port
	// (spec §3.3)
	(void)tlm_json_get_str(ptContentIn->pParams, "/Mode", &pszTmpStr);
	(void)tlm_json_get_str(ptContentIn->pParams, "/DstIp", &pszTmpStr);
	(void)tlm_json_get_int(ptContentIn->pParams, "/DstPort", &s32TmpInt);

	pthread_mutex_lock(&g_tlm_lock);
	g_tlm_cfg = tNewCfg;
	pthread_mutex_unlock(&g_tlm_lock);

	// live transitions outside the lock (join must not deadlock):
	// false -> close listen + drop all connections; true -> (re)create.
	// v7 rebind: already listening + explicit different port -> restart on
	// the new port; same port or no Port key -> no-op (idempotent enable);
	// a fresh start without Port uses the ISPD2_TLM_TCP_PORT default
	if (!tNewCfg.bEnable) {
		if (g_tlm_thread_valid) {
			tlm_stop_internal();
		}
	} else {
		if (g_tlm_thread_valid && bPortPresent && (u32Port != g_tlm_listen_port)) {
			tlm_stop_internal();
		}
		if (!g_tlm_thread_valid) {
			if (tlm_start_internal(bPortPresent ? u32Port : ISPD2_TLM_TCP_PORT)
				!= CVI_SUCCESS) {
				CVI_ISPD2_Utils_ComposeAPIErrorMessage(ptContentOut);
				return CVI_FAILURE;
			}
		}
	}

	// push the MoMap page switch into the libisp shared runtime (the
	// snapshot gate, see tlm_apply_mo_snap_en): only after validation and
	// the enable transitions, so a request that fails validation never
	// touches the gate, and the pushed value mirrors the effective worker
	// state (Enable AND MoMap -- a disabled server has no consumer, the
	// disable path above already pushed FALSE via tlm_stop_internal()).
	// Idempotent plain bool writes
	tlm_apply_mo_snap_en(tNewCfg.bEnable ? tNewCfg.bMoMapEn : CVI_FALSE);

	// response mirrors CVI_GetTelemetryAttr
	JSONObject *pDataOut = ISPD2_json_object_new_object();

	SET_INT_TO_JSON("Enable", tNewCfg.bEnable ? 1 : 0, pDataOut);
	SET_INT_TO_JSON("IntervalFrames", tNewCfg.u32IntervalFrames, pDataOut);
	SET_INT_TO_JSON("IspInfo", tNewCfg.bIspInfoEn ? 1 : 0, pDataOut);
	SET_INT_TO_JSON("MoMap", tNewCfg.bMoMapEn ? 1 : 0, pDataOut);
	SET_INT_TO_JSON("TcpPort", tlm_get_listen_port(), pDataOut);
	SET_INT_TO_JSON("PipesBitmask", tlm_get_pipes_bitmask(), pDataOut);

	ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);

	ptContentOut->s32StatusCode = JSONRPC_CODE_OK;

	return CVI_SUCCESS;
}

CVI_S32 CVI_ISPD2_CBFunc_GetTelemetryAttr(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	tlm_cfg_t tCfg;

	UNUSED(ptContentIn);

	pthread_mutex_lock(&g_tlm_lock);
	tCfg = g_tlm_cfg;
	pthread_mutex_unlock(&g_tlm_lock);

	JSONObject *pDataOut = ISPD2_json_object_new_object();

	SET_INT_TO_JSON("Enable", tCfg.bEnable ? 1 : 0, pDataOut);
	SET_INT_TO_JSON("IntervalFrames", tCfg.u32IntervalFrames, pDataOut);
	SET_INT_TO_JSON("IspInfo", tCfg.bIspInfoEn ? 1 : 0, pDataOut);
	SET_INT_TO_JSON("MoMap", tCfg.bMoMapEn ? 1 : 0, pDataOut);
	SET_INT_TO_JSON("TcpPort", tlm_get_listen_port(), pDataOut);
	SET_INT_TO_JSON("PipesBitmask", tlm_get_pipes_bitmask(), pDataOut);

	ISPD2_json_object_object_add(pJsonResponse, GET_RESPONSE_KEY_NAME, pDataOut);

	ptContentOut->s32StatusCode = JSONRPC_CODE_OK;

	return CVI_SUCCESS;
}

// -----------------------------------------------------------------------------
// RPC: CVI_ISP_SetMmapSnapEnable (registered in cvi_ispd2_config_handler.c).
// Gate only: it lives next to the libisp snapshot gate it drives
// (tlm_apply_mo_snap_en). The snapshot itself is fetched through the apps-side
// CVI_ISP_GetMmapSts / CVI_ISP_GetMmapStsData pair.
// -----------------------------------------------------------------------------
CVI_S32 CVI_ISPD2_CBFunc_ISP_SetMmapSnapEnable(TJSONRpcContentIn *ptContentIn,
	TJSONRpcContentOut *ptContentOut, JSONObject *pJsonResponse)
{
	JSONObject *pEnableJson = NULL;
	CVI_BOOL bOldEn;
	CVI_BOOL bNewEn;

	UNUSED(pJsonResponse);

	if (ptContentIn->pParams == NULL) {
		CVI_ISPD2_Utils_ComposeMissParameterErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	if (ISPD2_json_pointer_get(ptContentIn->pParams, "/Enable", &pEnableJson) != 0) {
		CVI_ISPD2_Utils_ComposeMissParameterErrorMessage(ptContentOut);
		return CVI_FAILURE;
	}

	// strict integer type: a missing key is handled above, but a string /
	// boolean value would otherwise be read as 0 and silently switch the
	// per-frame snapshot off -- "off" is the dangerous direction (it looks
	// like success while dropping a per-frame gate others may rely on: the
	// ~127KB invalidate + 2bpp pack + ~32KB snapshot copy)
	if (!ISPD2_json_object_is_type(pEnableJson, cvi_json_type_int)) {
		CVI_ISPD2_Utils_ComposeMessage(ptContentOut, JSONRPC_CODE_INVALID_PARAMS,
			"Invalid Enable (integer required)");
		return CVI_FAILURE;
	}

	// non-zero means TRUE, same parsing rule as SetTelemetryAttr "/Enable"
	bNewEn = ISPD2_json_object_get_int(pEnableJson) ? CVI_TRUE : CVI_FALSE;
	bOldEn = CVI_ISPD2_Telemetry_GetMmapSnapRpcEn();

	CVI_ISPD2_Telemetry_SetMmapSnapRpcEn(bNewEn);

	ISP_DAEMON2_DEBUG_EX(LOG_NOTICE, "mo snapshot rpc gate: %s -> %s",
		bOldEn ? "on" : "off", bNewEn ? "on" : "off");

	ptContentOut->s32StatusCode = JSONRPC_CODE_OK;

	return CVI_SUCCESS;
}
