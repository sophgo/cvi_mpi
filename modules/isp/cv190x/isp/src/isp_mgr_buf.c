/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2021. All rights reserved.
 *
 * File Name: isp_mgr_buf.c
 * Description:
 *
 */
#include "stdio.h"
#include "stdlib.h"
#include "stdint.h"
#include <inttypes.h>

#include "cvi_sys.h"
#include "isp_debug.h"
#include "isp_mgr_buf.h"
#include "isp_feature.h"
#include "isp_sts_ctrl.h"
#include "isp_tun_buf_ctrl.h"
#include "clog_ringbuf.h"

#include <inttypes.h>

#define INVALID_MODULE_ATTR_CACHE(STRUCT_NAME, STRUCT_INST) \
{\
		vaddr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, STRUCT_INST));\
		paddr = runtime->paddr + offsetof(struct isp_shared_buffer, STRUCT_INST);\
		p_len = sizeof(struct STRUCT_NAME);\
		ret = CVI_SYS_IonInvalidateCache(paddr, vaddr, p_len);\
		break;\
}

#define FLUSH_MODULE_ATTR_CACHE(STRUCT_NAME, STRUCT_INST) \
{\
		vaddr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, STRUCT_INST));\
		paddr = runtime->paddr + offsetof(struct isp_shared_buffer, STRUCT_INST);\
		p_len = sizeof(struct STRUCT_NAME);\
		ret = CVI_SYS_IonFlushCache(paddr, vaddr, p_len);\
		break;\
}

#define INVALID_3A_ATTR_CACHE(STRUCT_NAME, STRUCT_INST) \
{\
		vaddr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, isp_3a) +\
				offsetof(struct isp_3a_shared_buffer, STRUCT_INST));\
		paddr = runtime->paddr + offsetof(struct isp_shared_buffer, isp_3a) +\
				offsetof(struct isp_3a_shared_buffer, STRUCT_INST);\
		p_len = sizeof(STRUCT_NAME);\
		ret = CVI_SYS_IonInvalidateCache(paddr, vaddr, p_len);\
		break;\
}

#define FLUSH_3A_ATTR_CACHE(STRUCT_NAME, STRUCT_INST) \
{\
		vaddr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, isp_3a) +\
				offsetof(struct isp_3a_shared_buffer, STRUCT_INST));\
		paddr = runtime->paddr + offsetof(struct isp_shared_buffer, isp_3a) +\
				offsetof(struct isp_3a_shared_buffer, STRUCT_INST);\
		p_len = sizeof(STRUCT_NAME);\
		ret = CVI_SYS_IonFlushCache(paddr, vaddr, p_len);\
		break;\
}

ISP_CTX_S *g_astIspCtx[VI_MAX_PIPE_NUM];

struct isp_shared_buffer {

	CVI_U32 u32Offsetofispctx ISP_CACHE_ALIGNED;

	struct isp_tun_buf_ctrl_runtime tun_buf ISP_CACHE_ALIGNED;
	struct isp_sts_ctrl_runtime sts_ctrl ISP_CACHE_ALIGNED;
	ISP_CMOS_NOISE_CALIBRATION_S np ISP_CACHE_ALIGNED;
	struct isp_3a_shared_buffer isp_3a ISP_CACHE_ALIGNED;

	/* ---------------------------------------------- */
	struct isp_mlsc_shared_buffer mlsc ISP_CACHE_ALIGNED;
	struct isp_rlsc_shared_buffer rlsc ISP_CACHE_ALIGNED;
	struct isp_dpc_shared_buffer dpc ISP_CACHE_ALIGNED;
	struct isp_demosaic_shared_buffer demosaic ISP_CACHE_ALIGNED;
	struct isp_drc_shared_buffer drc ISP_CACHE_ALIGNED;
	struct isp_rgbgamma_shared_buffer rgbgamma ISP_CACHE_ALIGNED;
	struct isp_ldci_shared_buffer ldci ISP_CACHE_ALIGNED;
	struct isp_dci_shared_buffer dci ISP_CACHE_ALIGNED;
	struct isp_tnr_shared_buffer tnr ISP_CACHE_ALIGNED;
	struct isp_bnr_shared_buffer bnr ISP_CACHE_ALIGNED;
	struct isp_presharpen_shared_buffer presharpen ISP_CACHE_ALIGNED;
	struct isp_sharpen_shared_buffer sharpen ISP_CACHE_ALIGNED;
	struct isp_blc_shared_buffer blc ISP_CACHE_ALIGNED;
	struct isp_ca_shared_buffer ca ISP_CACHE_ALIGNED;
	struct isp_csc_shared_buffer csc ISP_CACHE_ALIGNED;
	struct isp_crosstalk_shared_buffer crosstalk ISP_CACHE_ALIGNED;
	struct isp_ca2_shared_buffer ca2 ISP_CACHE_ALIGNED;
	struct isp_wb_shared_buffer wb ISP_CACHE_ALIGNED;
	struct isp_ccm_shared_buffer ccm ISP_CACHE_ALIGNED;
	struct isp_mono_shared_buffer mono ISP_CACHE_ALIGNED;
	struct isp_cnr_shared_buffer cnr ISP_CACHE_ALIGNED;
	struct isp_ycontrast_shared_buffer ycontrast ISP_CACHE_ALIGNED;

	struct isp_cctrl_shared_buffer cctrl ISP_CACHE_ALIGNED;
	struct isp_cadj_shared_buffer cadj ISP_CACHE_ALIGNED;

	struct isp_module_ctrl_runtime module_ctrl_rt ISP_CACHE_ALIGNED;

	clog_ringbuf_shared_t clog_ringbuf_shared ISP_CACHE_ALIGNED;
	ISP_CTX_S ispCtx ISP_CACHE_ALIGNED;
} ISP_CACHE_ALIGNED;

struct isp_mgr_buf_runtime {
	CVI_BOOL isClient;
	CVI_U64 paddr;
	CVI_VOID *vaddr;
	CVI_U32 len;
};

#define ISP_SHARED_BUFFER_NAME "ISP_SHARED_BUFFER"

static struct isp_mgr_buf_runtime *mgr_buf_runtime[VI_MAX_PIPE_NUM];

static struct isp_mgr_buf_runtime  *_get_mgr_buf_runtime(VI_PIPE ViPipe);

CVI_S32 isp_mgr_buf_init(VI_PIPE ViPipe, CVI_U64 u64PhyAddr)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_shared_buffer *shared_buffer = NULL;
	struct isp_mgr_buf_runtime *runtime = _get_mgr_buf_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (runtime->paddr != CVI_NULL) {
		return CVI_SUCCESS;
	}

	if (u64PhyAddr == 0) {
		runtime->isClient = CVI_FALSE;
	} else {
		runtime->isClient = CVI_TRUE;
	}

	runtime->len = sizeof(struct isp_shared_buffer);

	if (runtime->isClient) {
		runtime->paddr = u64PhyAddr;

		runtime->vaddr = CVI_SYS_MmapCache(u64PhyAddr, runtime->len);
		//runtime->vaddr = CVI_SYS_Mmap(u64PhyAddr, runtime->len);

		printf("ISP Vipipe(%d) mmap pa(%#"PRIx64") va(0x%p) size(%d)\n",
				ViPipe, runtime->paddr, runtime->vaddr, runtime->len);
	} else {
		CVI_CHAR ion_name[32];

		memset(ion_name, 0, sizeof(ion_name));
		snprintf(ion_name, sizeof(ion_name), "%s_%d", ISP_SHARED_BUFFER_NAME, ViPipe);

		if (CVI_SYS_IonAlloc_Cached(&(runtime->paddr), &(runtime->vaddr),
				ion_name, runtime->len) < 0) {
			printf("ISP Vipipe(%d) Allocate %s failed\n", ViPipe, ion_name);
			ret = CVI_FAILURE;
		} else {
			//printf("ISP Vipipe(%d) Allocate pa(%#"PRIx64") va(0x%p) size(%d)\n",
			//	ViPipe, runtime->paddr, runtime->vaddr, runtime->len);
		}

		memset(runtime->vaddr, 0, runtime->len);

		shared_buffer = (struct isp_shared_buffer *) ((CVI_U8 *) runtime->vaddr);
		shared_buffer->u32Offsetofispctx = offsetof(struct isp_shared_buffer, ispCtx);
		isp_mgr_buf_flush_cache(ViPipe);
	}

	g_astIspCtx[ViPipe] = (ISP_CTX_S *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, ispCtx));

	return ret;
}

CVI_S32 isp_mgr_buf_uninit(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mgr_buf_runtime *runtime = _get_mgr_buf_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	if (runtime->isClient && runtime->paddr) {
		printf("ISP Vipipe(%d) mmumap pa(%#"PRIx64") va(0x%p)\n", ViPipe,
			runtime->paddr, runtime->vaddr);
		CVI_SYS_Munmap(runtime->vaddr, runtime->len);
	} else {
		printf("ISP Vipipe(%d) Free pa(%#"PRIx64") va(0x%p)\n", ViPipe,
			runtime->paddr, runtime->vaddr);
		if (CVI_SYS_IonFree(runtime->paddr, runtime->vaddr) < 0) {
			ISP_LOG_ERR("Vipipe(%d) destroy shared buffer failed\n", ViPipe);
			ret = CVI_FAILURE;
		}
	}

	runtime->paddr = 0x0;
	runtime->vaddr = CVI_NULL;

	g_astIspCtx[ViPipe] = CVI_NULL;

	ISP_RELEASE_MEMORY(runtime);
	mgr_buf_runtime[ViPipe] = CVI_NULL;

	return ret;
}

CVI_BOOL isp_mgr_buf_is_client(VI_PIPE ViPipe)
{
	struct isp_mgr_buf_runtime *runtime = _get_mgr_buf_runtime(ViPipe);

	return runtime->isClient;
}

CVI_S32 isp_mgr_buf_get_shared_buf_paddr(VI_PIPE ViPipe, CVI_U64 *paddr)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mgr_buf_runtime *runtime = _get_mgr_buf_runtime(ViPipe);

	if (runtime->paddr != 0x00) {
		*paddr = runtime->paddr;
	} else {
		*paddr = 0x00;
		ret = CVI_FAILURE;
	}

	return ret;
}

CVI_S32 isp_mgr_buf_get_attr_addr(VI_PIPE ViPipe, ISP_IQ_BLOCK_LIST_E block, CVI_VOID **addr)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mgr_buf_runtime *runtime = _get_mgr_buf_runtime(ViPipe);

	switch (block) {
	case ISP_IQ_BLOCK_MLSC:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, mlsc));
		break;
	case ISP_IQ_BLOCK_RLSC:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, rlsc));
		break;
	case ISP_IQ_BLOCK_DPC:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, dpc));
		break;
	case ISP_IQ_BLOCK_DEMOSAIC:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, demosaic));
		break;
	case ISP_IQ_BLOCK_DRC:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, drc));
		break;
	case ISP_IQ_BLOCK_RGBGAMMA:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, rgbgamma));
		break;
	case ISP_IQ_BLOCK_LDCI:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, ldci));
		break;
	case ISP_IQ_BLOCK_DCI:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, dci));
		break;
	case ISP_IQ_BLOCK_BNR:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, bnr));
		break;
	case ISP_IQ_BLOCK_PREYEE:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, presharpen));
		break;
	case ISP_IQ_BLOCK_YEE:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, sharpen));
		break;
	case ISP_IQ_BLOCK_BLC:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, blc));
		break;
	case ISP_IQ_BLOCK_CA:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, ca));
		break;
	case ISP_IQ_BLOCK_CSC:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, csc));
		break;
	case ISP_IQ_BLOCK_CROSSTALK:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, crosstalk));
		break;
	case ISP_IQ_BLOCK_CA2:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, ca2));
		break;
	case ISP_IQ_BLOCK_WBGAIN:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, wb));
		break;
	case ISP_IQ_BLOCK_MONO:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, mono));
		break;
	case ISP_IQ_BLOCK_CCM:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, ccm));
		break;
	case ISP_IQ_BLOCK_CNR:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, cnr));
		break;
	case ISP_IQ_BLOCK_TNR:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, tnr));
		break;
	case ISP_IQ_BLOCK_YCONTRAST:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, ycontrast));
		break;
	case ISP_IQ_BLOCK_CCTRL:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, cctrl));
		break;
	case ISP_IQ_BLOCK_CADJ:
		*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, cadj));
		break;
	default:
		ret = CVI_FAILURE;
		ISP_LOG_ERR("Vipipe(%d) unknown iq block(%d)\n", ViPipe, block);
		break;
	}

	return ret;
}

CVI_S32 isp_mgr_buf_get_runtime_addr(VI_PIPE ViPipe, ISP_IQ_BLOCK_LIST_E block, CVI_VOID **addr)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mgr_buf_runtime *runtime = _get_mgr_buf_runtime(ViPipe);
	CVI_VOID *isp_module_ctrl_runtime_base_addr =
		(CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, module_ctrl_rt));

	switch (block) {
	case ISP_IQ_BLOCK_MLSC:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, mlsc_rt));
		break;
	case ISP_IQ_BLOCK_RLSC:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, rlsc_rt));
		break;
	case ISP_IQ_BLOCK_DPC:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, dpc_rt));
		break;
	case ISP_IQ_BLOCK_DEMOSAIC:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, demosaic_rt));
		break;
	case ISP_IQ_BLOCK_DRC:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, drc_rt));
		break;
	case ISP_IQ_BLOCK_RGBGAMMA:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, rgbgamma_rt));
		break;
	case ISP_IQ_BLOCK_LDCI:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, ldci_rt));
		break;
	case ISP_IQ_BLOCK_DCI:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, dci_rt));
		break;
	case ISP_IQ_BLOCK_BNR:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, bnr_rt));
		break;
	case ISP_IQ_BLOCK_PREYEE:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, presharpen_rt));
		break;
	case ISP_IQ_BLOCK_YEE:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, sharpen_rt));
		break;
	case ISP_IQ_BLOCK_BLC:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, blc_rt));
		break;
	case ISP_IQ_BLOCK_CA:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, ca_rt));
		break;
	case ISP_IQ_BLOCK_CSC:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, csc_rt));
		break;
	case ISP_IQ_BLOCK_CROSSTALK:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, crosstalk_rt));
		break;
	case ISP_IQ_BLOCK_CA2:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, ca2_rt));
		break;
	case ISP_IQ_BLOCK_WBGAIN:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, wb_rt));
		break;
	case ISP_IQ_BLOCK_MONO:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, mono_rt));
		break;
	case ISP_IQ_BLOCK_CCM:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, ccm_rt));
		break;
	case ISP_IQ_BLOCK_CNR:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, cnr_rt));
		break;
	case ISP_IQ_BLOCK_TNR:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, tnr_rt));
		break;
	case ISP_IQ_BLOCK_YCONTRAST:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, ycontrast_rt));
		break;
	case ISP_IQ_BLOCK_CCTRL:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, cctrl_rt));
		break;
	case ISP_IQ_BLOCK_CADJ:
		*addr = (CVI_VOID *) ((CVI_U8 *)isp_module_ctrl_runtime_base_addr + offsetof(struct isp_module_ctrl_runtime, cadj_rt));
		break;
	default:
		ret = CVI_FAILURE;
		ISP_LOG_ERR("Vipipe(%d) unknown iq block(%d)\n", ViPipe, block);
		break;
	}

	return ret;
}

CVI_S32 isp_mgr_buf_invalid_module_attr_cache(VI_PIPE ViPipe, ISP_IQ_BLOCK_LIST_E block)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mgr_buf_runtime *runtime = _get_mgr_buf_runtime(ViPipe);
	CVI_VOID *vaddr = NULL;
	CVI_U64 paddr = 0;
	CVI_U64 p_len = 0;

	switch (block) {
	case ISP_IQ_BLOCK_MLSC:
		INVALID_MODULE_ATTR_CACHE(isp_mlsc_shared_buffer, mlsc);
	case ISP_IQ_BLOCK_RLSC:
		INVALID_MODULE_ATTR_CACHE(isp_rlsc_shared_buffer, rlsc);
	case ISP_IQ_BLOCK_DPC:
		INVALID_MODULE_ATTR_CACHE(isp_dpc_shared_buffer, dpc);
	case ISP_IQ_BLOCK_DEMOSAIC:
		INVALID_MODULE_ATTR_CACHE(isp_demosaic_shared_buffer, demosaic);
	case ISP_IQ_BLOCK_DRC:
		INVALID_MODULE_ATTR_CACHE(isp_drc_shared_buffer, drc);
	case ISP_IQ_BLOCK_RGBGAMMA:
		INVALID_MODULE_ATTR_CACHE(isp_rgbgamma_shared_buffer, rgbgamma);
	case ISP_IQ_BLOCK_LDCI:
		INVALID_MODULE_ATTR_CACHE(isp_ldci_shared_buffer, ldci);
	case ISP_IQ_BLOCK_DCI:
		INVALID_MODULE_ATTR_CACHE(isp_dci_shared_buffer, dci);
	case ISP_IQ_BLOCK_BNR:
		INVALID_MODULE_ATTR_CACHE(isp_bnr_shared_buffer, bnr);
	case ISP_IQ_BLOCK_PREYEE:
		INVALID_MODULE_ATTR_CACHE(isp_presharpen_shared_buffer, presharpen);
	case ISP_IQ_BLOCK_YEE:
		INVALID_MODULE_ATTR_CACHE(isp_sharpen_shared_buffer, sharpen);
	case ISP_IQ_BLOCK_BLC:
		INVALID_MODULE_ATTR_CACHE(isp_blc_shared_buffer, blc);
	case ISP_IQ_BLOCK_CA:
		INVALID_MODULE_ATTR_CACHE(isp_ca_shared_buffer, ca);
	case ISP_IQ_BLOCK_CSC:
		INVALID_MODULE_ATTR_CACHE(isp_csc_shared_buffer, csc);
	case ISP_IQ_BLOCK_CROSSTALK:
		INVALID_MODULE_ATTR_CACHE(isp_crosstalk_shared_buffer, crosstalk);
	case ISP_IQ_BLOCK_CA2:
		INVALID_MODULE_ATTR_CACHE(isp_ca2_shared_buffer, ca2);
	case ISP_IQ_BLOCK_WBGAIN:
		INVALID_MODULE_ATTR_CACHE(isp_wb_shared_buffer, wb);
	case ISP_IQ_BLOCK_MONO:
		INVALID_MODULE_ATTR_CACHE(isp_mono_shared_buffer, mono);
	case ISP_IQ_BLOCK_CCM:
		INVALID_MODULE_ATTR_CACHE(isp_ccm_shared_buffer, ccm);
	case ISP_IQ_BLOCK_CNR:
		INVALID_MODULE_ATTR_CACHE(isp_cnr_shared_buffer, cnr);
	case ISP_IQ_BLOCK_TNR:
		INVALID_MODULE_ATTR_CACHE(isp_tnr_shared_buffer, tnr);
	case ISP_IQ_BLOCK_YCONTRAST:
		INVALID_MODULE_ATTR_CACHE(isp_ycontrast_shared_buffer, ycontrast);
	case ISP_IQ_BLOCK_CCTRL:
		INVALID_MODULE_ATTR_CACHE(isp_cctrl_shared_buffer, cctrl);
	case ISP_IQ_BLOCK_CADJ:
		INVALID_MODULE_ATTR_CACHE(isp_cadj_shared_buffer, cadj);
	default:
		ret = CVI_FAILURE;
		ISP_LOG_ERR("Vipipe(%d) unknown iq block(%d)\n", ViPipe, block);
		break;
	}

	return ret;
}

CVI_S32 isp_mgr_buf_flush_module_attr_cache(VI_PIPE ViPipe, ISP_IQ_BLOCK_LIST_E block)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mgr_buf_runtime *runtime = _get_mgr_buf_runtime(ViPipe);
	CVI_VOID *vaddr = NULL;
	CVI_U64 paddr = 0;
	CVI_U64 p_len = 0;

	switch (block) {
	case ISP_IQ_BLOCK_MLSC:
		FLUSH_MODULE_ATTR_CACHE(isp_mlsc_shared_buffer, mlsc);
	case ISP_IQ_BLOCK_RLSC:
		FLUSH_MODULE_ATTR_CACHE(isp_rlsc_shared_buffer, rlsc);
	case ISP_IQ_BLOCK_DPC:
		FLUSH_MODULE_ATTR_CACHE(isp_dpc_shared_buffer, dpc);
	case ISP_IQ_BLOCK_DEMOSAIC:
		FLUSH_MODULE_ATTR_CACHE(isp_demosaic_shared_buffer, demosaic);
	case ISP_IQ_BLOCK_DRC:
		FLUSH_MODULE_ATTR_CACHE(isp_drc_shared_buffer, drc);
	case ISP_IQ_BLOCK_RGBGAMMA:
		FLUSH_MODULE_ATTR_CACHE(isp_rgbgamma_shared_buffer, rgbgamma);
	case ISP_IQ_BLOCK_LDCI:
		FLUSH_MODULE_ATTR_CACHE(isp_ldci_shared_buffer, ldci);
	case ISP_IQ_BLOCK_DCI:
		FLUSH_MODULE_ATTR_CACHE(isp_dci_shared_buffer, dci);
	case ISP_IQ_BLOCK_BNR:
		FLUSH_MODULE_ATTR_CACHE(isp_bnr_shared_buffer, bnr);
	case ISP_IQ_BLOCK_PREYEE:
		FLUSH_MODULE_ATTR_CACHE(isp_presharpen_shared_buffer, presharpen);
	case ISP_IQ_BLOCK_YEE:
		FLUSH_MODULE_ATTR_CACHE(isp_sharpen_shared_buffer, sharpen);
	case ISP_IQ_BLOCK_BLC:
		FLUSH_MODULE_ATTR_CACHE(isp_blc_shared_buffer, blc);
	case ISP_IQ_BLOCK_CA:
		FLUSH_MODULE_ATTR_CACHE(isp_ca_shared_buffer, ca);
	case ISP_IQ_BLOCK_CSC:
		FLUSH_MODULE_ATTR_CACHE(isp_csc_shared_buffer, csc);
	case ISP_IQ_BLOCK_CROSSTALK:
		FLUSH_MODULE_ATTR_CACHE(isp_crosstalk_shared_buffer, crosstalk);
	case ISP_IQ_BLOCK_CA2:
		FLUSH_MODULE_ATTR_CACHE(isp_ca2_shared_buffer, ca2);
	case ISP_IQ_BLOCK_WBGAIN:
		FLUSH_MODULE_ATTR_CACHE(isp_wb_shared_buffer, wb);
	case ISP_IQ_BLOCK_MONO:
		FLUSH_MODULE_ATTR_CACHE(isp_mono_shared_buffer, mono);
	case ISP_IQ_BLOCK_CCM:
		FLUSH_MODULE_ATTR_CACHE(isp_ccm_shared_buffer, ccm);
	case ISP_IQ_BLOCK_CNR:
		FLUSH_MODULE_ATTR_CACHE(isp_cnr_shared_buffer, cnr);
	case ISP_IQ_BLOCK_TNR:
		FLUSH_MODULE_ATTR_CACHE(isp_tnr_shared_buffer, tnr);
	case ISP_IQ_BLOCK_YCONTRAST:
		FLUSH_MODULE_ATTR_CACHE(isp_ycontrast_shared_buffer, ycontrast);
	case ISP_IQ_BLOCK_CCTRL:
		FLUSH_MODULE_ATTR_CACHE(isp_cctrl_shared_buffer, cctrl);
	case ISP_IQ_BLOCK_CADJ:
		FLUSH_MODULE_ATTR_CACHE(isp_cadj_shared_buffer, cadj);
	default:
		ret = CVI_FAILURE;
		ISP_LOG_ERR("Vipipe(%d) unknown iq block(%d)\n", ViPipe, block);
		break;
	}

	return ret;
}

CVI_S32 isp_mgr_buf_get_ctx_addr(VI_PIPE ViPipe, CVI_VOID **addr)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mgr_buf_runtime *runtime = _get_mgr_buf_runtime(ViPipe);

	*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, ispCtx));

	return ret;
}

CVI_S32 isp_mgr_buf_get_tun_buf_ctrl_runtime_addr(VI_PIPE ViPipe, CVI_VOID **addr)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mgr_buf_runtime *runtime = _get_mgr_buf_runtime(ViPipe);

	*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, tun_buf));

	return ret;
}

CVI_S32 isp_mgr_buf_get_sts_ctrl_runtime_addr(VI_PIPE ViPipe, CVI_VOID **addr)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mgr_buf_runtime *runtime = _get_mgr_buf_runtime(ViPipe);

	*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, sts_ctrl));

	return ret;
}

CVI_S32 isp_mgr_buf_get_clog_shared_phy_addr(VI_PIPE ViPipe, uint64_t *phy_addr)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mgr_buf_runtime *runtime = _get_mgr_buf_runtime(ViPipe);

	*phy_addr = runtime->paddr + offsetof(struct isp_shared_buffer, clog_ringbuf_shared);

	return ret;
}

CVI_S32 isp_mgr_buf_get_np_addr(VI_PIPE ViPipe, CVI_VOID **addr)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mgr_buf_runtime *runtime = _get_mgr_buf_runtime(ViPipe);

	*addr = (CVI_VOID *) ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, np));

	return ret;
}

CVI_S32 isp_mgr_buf_get_3a_attr_addr(VI_PIPE ViPipe, ISP_3A_SHARED_ATTR_LIST_E block, CVI_VOID **addr)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mgr_buf_runtime *runtime = _get_mgr_buf_runtime(ViPipe);

	CVI_U8 *base_addr =  ((CVI_U8 *)runtime->vaddr + offsetof(struct isp_shared_buffer, isp_3a));

	ISP_LOG_ASSERT(base_addr != CVI_NULL);

	switch (block) {
	case AE_EXP_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stExpAttr));
		break;
	case AE_EXP_INFO_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stExpInfo));
		break;
	case AE_WDR_EXP_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stWDRExpAttr));
		break;
	case AE_ROUTE_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stAERouteAttr));
		break;
	case AE_ROUTE_EX_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stAERouteAttrEx));
		break;
	case AE_SMART_EXP_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stSmartExpAttr));
		break;
	case AE_STATISTICS_CFG_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stAeStatCfg));
		break;
	case AE_ROUTE_SF_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stAERouteSFAttr));
		break;
	case AE_ROUTE_SF_EX_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stAERouteSFAttrEx));
		break;
	case AE_IRIS_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stIrisAttr));
		break;
	case AE_DCIRIS_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stDcirisAttr));
		break;
	case AE_FLICKER_DETECT_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stFlickerDetectAttr));
		break;
	case AE_PARAM_UPDATE_FLAG:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, u32AEParamUpdateFlag));
		break;
	case AWB_INFO_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stWB_Q_Info));
		break;
	case AWB_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stWBAttr));
		break;
	case AWB_EX_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stAWBAttrEx));
		break;
	case AWB_CALIB_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stWBCalib));
		break;
	case AWB_CALIB_EX_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stWBCalibEx));
		break;
	case AWB_PARAM_UPDATE_FLAG:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, u32AWBParamUpdateFlag));
		break;
	case AF_INFO_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stFocusQInfo));
		break;
	case AF_FOCUS_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stFocusAttr));
		break;
	case AF_STATISTICS_CFG_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stAfStatCfg));
		break;
	case AF_VCM_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stAfVcmAttr));
		break;
	case AF_ZONE_FOCUS_ATTR:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, stAfZoneFocusAttr));
		break;
	case AF_PARAM_UPDATE_FLAG:
		*addr = (CVI_VOID *) (base_addr + offsetof(struct isp_3a_shared_buffer, u32AFParamUpdateFlag));
		break;
	default:
		ret = CVI_FAILURE;
		ISP_LOG_ERR("Vipipe(%d) unknown 3a attr(%d)\n", ViPipe, block);
		break;
	}
	return ret;
}

CVI_S32 isp_mgr_buf_flush_3a_attr_cache(VI_PIPE ViPipe, ISP_3A_SHARED_ATTR_LIST_E attr)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mgr_buf_runtime *runtime = _get_mgr_buf_runtime(ViPipe);
	CVI_VOID *vaddr = NULL;
	CVI_U64 paddr = 0;
	CVI_U64 p_len = 0;

	switch (attr) {
	case AE_EXP_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_EXPOSURE_ATTR_S, stExpAttr);
	case AE_EXP_INFO_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_EXP_INFO_S, stExpInfo);
	case AE_WDR_EXP_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_WDR_EXPOSURE_ATTR_S, stWDRExpAttr);
	case AE_ROUTE_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_AE_ROUTE_S, stAERouteAttr);
	case AE_ROUTE_EX_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_AE_ROUTE_EX_S, stAERouteAttrEx);
	case AE_SMART_EXP_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_SMART_EXPOSURE_ATTR_S, stSmartExpAttr);
	case AE_STATISTICS_CFG_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_AE_STATISTICS_CFG_S, stAeStatCfg);
	case AE_ROUTE_SF_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_AE_ROUTE_S, stAERouteSFAttr);
	case AE_ROUTE_SF_EX_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_AE_ROUTE_EX_S, stAERouteSFAttrEx);
	case AE_IRIS_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_IRIS_ATTR_S, stIrisAttr);
	case AE_DCIRIS_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_DCIRIS_ATTR_S, stDcirisAttr);
	case AE_FLICKER_DETECT_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_FLICKER_DETECT_S, stFlickerDetectAttr);
	case AE_PARAM_UPDATE_FLAG:
		FLUSH_3A_ATTR_CACHE(CVI_U32, u32AEParamUpdateFlag);
	case AWB_INFO_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_WB_Q_INFO_S, stWB_Q_Info);
	case AWB_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_WB_ATTR_S, stWBAttr);
	case AWB_EX_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_AWB_ATTR_EX_S, stAWBAttrEx);
	case AWB_CALIB_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_AWB_Calibration_Gain_S, stWBCalib);
	case AWB_CALIB_EX_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_AWB_Calibration_Gain_S_EX, stWBCalibEx);
	case AWB_PARAM_UPDATE_FLAG:
		FLUSH_3A_ATTR_CACHE(CVI_U32, u32AWBParamUpdateFlag);
	case AF_INFO_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_FOCUS_Q_INFO_S, stFocusQInfo);
	case AF_FOCUS_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_FOCUS_ATTR_S, stFocusAttr);
	case AF_STATISTICS_CFG_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_FOCUS_STATISTICS_CFG_S, stAfStatCfg);
	case AF_VCM_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_AF_VCM_ATTR_S, stAfVcmAttr);
	case AF_ZONE_FOCUS_ATTR:
		FLUSH_3A_ATTR_CACHE(ISP_AF_ZONE_FOCUS_ATTR_S, stAfZoneFocusAttr);
	case AF_PARAM_UPDATE_FLAG:
		FLUSH_3A_ATTR_CACHE(CVI_U32, u32AFParamUpdateFlag);
	default:
		ret = CVI_FAILURE;
		ISP_LOG_ERR("Vipipe(%d) unknown 3a attr(%d)\n", ViPipe, attr);
		break;
	}

	return ret;
}

CVI_S32 isp_mgr_buf_invalid_3a_attr_cache(VI_PIPE ViPipe, ISP_3A_SHARED_ATTR_LIST_E attr)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mgr_buf_runtime *runtime = _get_mgr_buf_runtime(ViPipe);
	CVI_VOID *vaddr = NULL;
	CVI_U64 paddr = 0;
	CVI_U64 p_len = 0;

	switch (attr) {
	case AE_EXP_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_EXPOSURE_ATTR_S, stExpAttr);
	case AE_EXP_INFO_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_EXP_INFO_S, stExpInfo);
	case AE_WDR_EXP_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_WDR_EXPOSURE_ATTR_S, stWDRExpAttr);
	case AE_ROUTE_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_AE_ROUTE_S, stAERouteAttr);
	case AE_ROUTE_EX_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_AE_ROUTE_EX_S, stAERouteAttrEx);
	case AE_SMART_EXP_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_SMART_EXPOSURE_ATTR_S, stSmartExpAttr);
	case AE_STATISTICS_CFG_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_AE_STATISTICS_CFG_S, stAeStatCfg);
	case AE_ROUTE_SF_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_AE_ROUTE_S, stAERouteSFAttr);
	case AE_ROUTE_SF_EX_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_AE_ROUTE_EX_S, stAERouteSFAttrEx);
	case AE_IRIS_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_IRIS_ATTR_S, stIrisAttr);
	case AE_DCIRIS_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_DCIRIS_ATTR_S, stDcirisAttr);
	case AE_FLICKER_DETECT_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_FLICKER_DETECT_S, stFlickerDetectAttr);
	case AE_PARAM_UPDATE_FLAG:
		INVALID_3A_ATTR_CACHE(CVI_U32, u32AEParamUpdateFlag);
	case AWB_INFO_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_WB_Q_INFO_S, stWB_Q_Info);
	case AWB_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_WB_ATTR_S, stWBAttr);
	case AWB_EX_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_AWB_ATTR_EX_S, stAWBAttrEx);
	case AWB_CALIB_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_AWB_Calibration_Gain_S, stWBCalib);
	case AWB_CALIB_EX_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_AWB_Calibration_Gain_S_EX, stWBCalibEx);
	case AWB_PARAM_UPDATE_FLAG:
		INVALID_3A_ATTR_CACHE(CVI_U32, u32AWBParamUpdateFlag);
	case AF_INFO_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_FOCUS_Q_INFO_S, stFocusQInfo);
	case AF_FOCUS_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_FOCUS_ATTR_S, stFocusAttr);
	case AF_STATISTICS_CFG_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_FOCUS_STATISTICS_CFG_S, stAfStatCfg);
	case AF_VCM_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_AF_VCM_ATTR_S, stAfVcmAttr);
	case AF_ZONE_FOCUS_ATTR:
		INVALID_3A_ATTR_CACHE(ISP_AF_ZONE_FOCUS_ATTR_S, stAfZoneFocusAttr);
	case AF_PARAM_UPDATE_FLAG:
		INVALID_3A_ATTR_CACHE(CVI_U32, u32AFParamUpdateFlag);
	default:
		ret = CVI_FAILURE;
		ISP_LOG_ERR("Vipipe(%d) unknown 3a attr(%d)\n", ViPipe, attr);
		break;
	}

	return ret;
}

CVI_S32 isp_mgr_buf_flush_cache(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mgr_buf_runtime *runtime = _get_mgr_buf_runtime(ViPipe);

	ret = CVI_SYS_IonFlushCache(runtime->paddr, runtime->vaddr, runtime->len);
	return ret;
}

CVI_S32 isp_mgr_buf_invalid_cache(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_mgr_buf_runtime *runtime = _get_mgr_buf_runtime(ViPipe);

	ret = CVI_SYS_IonInvalidateCache(runtime->paddr, runtime->vaddr, runtime->len);
	return ret;
}

static struct isp_mgr_buf_runtime  *_get_mgr_buf_runtime(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	CVI_BOOL isVipipeValid = ((ViPipe >= 0) && (ViPipe < VI_MAX_PIPE_NUM));

	UNUSED(ret);

	if (!isVipipeValid) {
		ISP_LOG_WARNING("Wrong ViPipe(%d)\n", ViPipe);
		return NULL;
	}

	if (mgr_buf_runtime[ViPipe] == CVI_NULL) {
		ISP_CREATE_RUNTIME(mgr_buf_runtime[ViPipe], struct isp_mgr_buf_runtime);
	}

	return mgr_buf_runtime[ViPipe];
}
