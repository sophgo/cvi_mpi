#include "cvi_comm_isp.h"
#include "isp_3a.h"
#include "isp_main_local.h"
#include "isp_debug.h"
#include "isp_defines.h"
#include "isp_mgr_buf.h"
#include "isp_sts_ctrl.h"

static struct isp_sts_ctrl_runtime *sts_ctrl_runtime[VI_MAX_PIPE_NUM];

struct isp_sts_ctrl_runtime  **_get_sts_ctrl_runtime(VI_PIPE ViPipe)
{
	CVI_BOOL isVipipeValid = ((ViPipe >= 0) && (ViPipe < VI_MAX_PIPE_NUM));

	if (!isVipipeValid) {
		ISP_LOG_WARNING("Wrong ViPipe(%d)\n", ViPipe);
		return NULL;
	}

	if (sts_ctrl_runtime[ViPipe] == CVI_NULL) {
		isp_mgr_buf_get_sts_ctrl_runtime_addr(ViPipe,
			(CVI_VOID *) &sts_ctrl_runtime[ViPipe]);
	}

	return &sts_ctrl_runtime[ViPipe];
}

// 1822 AE footprint
//  AE	 : 6 * AE_ZONE_ROW * (256 / 8) =  2880 = 0x0B40 byte (Assume AE_ZONE_ROW = 15)
//  AE_HIST:							 =  8192 = 0x2000 byte
//  FACE_AE:							 =   128 = 0x0080 byte
//  TOTAL  : (AE + AE_HIST + FACE_AE) * 2= 22670 = 0x588E byte
CVI_S32 isp_sts_ctrl_get_ae_sts(VI_PIPE ViPipe, ISP_AE_STATISTICS_COMPAT_S **ae_sts)
{
	if (ae_sts == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	*ae_sts = &(runtime->ae_sts);

	return ret;
}

CVI_S32 isp_sts_ctrl_get_awb_sts(VI_PIPE ViPipe, ISP_WB_STATISTICS_S **awb_sts)
{
	if (awb_sts == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	*awb_sts = &(runtime->awb_sts);

	return ret;
}

CVI_S32 isp_sts_ctrl_get_af_sts(VI_PIPE ViPipe, ISP_AF_STATISTICS_S **af_sts)
{
	if (af_sts == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	*af_sts = &(runtime->af_sts);

	return ret;
}

CVI_S32 isp_sts_ctrl_get_dci_sts(VI_PIPE ViPipe, ISP_DCI_STATISTICS_S **dciStatsInfo)
{
	if (dciStatsInfo == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	*dciStatsInfo = &(runtime->dci_sts);

	return ret;
}

CVI_S32 isp_sts_ctrl_get_drc_sts(VI_PIPE ViPipe, ISP_DRC_STATISTICS_S **drcStatsInfo)
{
	if (drcStatsInfo == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	*drcStatsInfo = &(runtime->drc_sts);

	return ret;
}


CVI_S32 isp_sts_ctrl_get_rlsc_sts(VI_PIPE ViPipe, ISP_RLSC_STATISTICS_S **rlscStatsInfo)
{
	if (rlscStatsInfo == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	*rlscStatsInfo = &(runtime->rlsc_sts);

	return ret;
}

// latest TNR MO motion map snapshot (see isp_sts_ctrl_set_mo_sts); single
// slot, overwritten in place by the ISP event thread, no lock: the caller
// may observe a torn frame (see the mo_snap comment in isp_sts_ctrl.h)
CVI_S32 isp_sts_ctrl_get_mo_sts(VI_PIPE ViPipe, struct isp_mo_snapshot **mo_sts)
{
	if (mo_sts == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	struct isp_sts_ctrl_runtime **runtime_ptr = _get_sts_ctrl_runtime(ViPipe);
	struct isp_sts_ctrl_runtime *runtime = *runtime_ptr;

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	// single snapshot slot, no index and no atomic hand-off: the writer
	// overwrites it in place, so this pointer can race with an in-flight
	// frame (torn read). Accepted -- debug MoMap display only
	*mo_sts = &runtime->mo_snap;

	return ret;
}


