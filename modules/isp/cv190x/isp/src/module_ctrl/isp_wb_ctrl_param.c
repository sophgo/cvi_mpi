
#include "cvi_comm_isp.h"
#include "isp_main_local.h"
#include "isp_debug.h"
#include "isp_defines.h"
#include "isp_defines.h"
#include "isp_mgr_buf.h"

struct isp_wb_ctrl_runtime  *_get_wb_ctrl_runtime(VI_PIPE ViPipe)
{
	CVI_BOOL isVipipeValid = ((ViPipe >= 0) && (ViPipe < VI_MAX_PIPE_NUM));

	if (!isVipipeValid) {
		ISP_LOG_WARNING("Wrong ViPipe(%d)\n", ViPipe);
		return NULL;
	}

	struct isp_wb_ctrl_runtime *p_wb_rt = CVI_NULL;

	isp_mgr_buf_get_runtime_addr(ViPipe, ISP_IQ_BLOCK_WBGAIN, (CVI_VOID *) &p_wb_rt);

	return p_wb_rt;
}

//-----------------------------------------------------------------------------
//  private functions
//-----------------------------------------------------------------------------
static CVI_S32 isp_wb_ctrl_check_wb_colortone_attr_valid(const ISP_COLOR_TONE_ATTR_S *pstColorToneAttr)
{
	CVI_S32 ret = CVI_SUCCESS;

	CHECK_VALID_CONST(pstColorToneAttr, u16RedCastGain, 0x0, 0x1000);
	CHECK_VALID_CONST(pstColorToneAttr, u16GreenCastGain, 0x0, 0x1000);
	CHECK_VALID_CONST(pstColorToneAttr, u16BlueCastGain, 0x0, 0x1000);

	return ret;
}

//-----------------------------------------------------------------------------
//  public functions, set or get param
//-----------------------------------------------------------------------------
CVI_S32 isp_wb_ctrl_get_wb_colortone_attr(VI_PIPE ViPipe, const ISP_COLOR_TONE_ATTR_S **pstColorToneAttr)
{
	if (pstColorToneAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	struct isp_wb_shared_buffer *shared_buffer = CVI_NULL;

	isp_mgr_buf_get_attr_addr(ViPipe, ISP_IQ_BLOCK_WBGAIN, (CVI_VOID *) &shared_buffer);

	*pstColorToneAttr = &shared_buffer->stColorToneAttr;

	isp_mgr_buf_invalid_module_attr_cache(ViPipe, ISP_IQ_BLOCK_WBGAIN);

	return ret;
}

CVI_S32 isp_wb_ctrl_set_wb_colortone_attr(VI_PIPE ViPipe, const ISP_COLOR_TONE_ATTR_S *pstColorToneAttr)
{
	if (pstColorToneAttr == CVI_NULL) {
		return CVI_FAILURE;
	}

	CVI_S32 ret = CVI_SUCCESS;
	struct isp_wb_ctrl_runtime *runtime = _get_wb_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	ret = isp_wb_ctrl_check_wb_colortone_attr_valid(pstColorToneAttr);
	if (ret != CVI_SUCCESS)
		return ret;

	const ISP_COLOR_TONE_ATTR_S *p = CVI_NULL;

	isp_wb_ctrl_get_wb_colortone_attr(ViPipe, &p);
	memcpy((CVI_VOID *) p, pstColorToneAttr, sizeof(*pstColorToneAttr));

	runtime->preprocess_updated = CVI_TRUE;

	isp_mgr_buf_flush_module_attr_cache(ViPipe, ISP_IQ_BLOCK_WBGAIN);

	return ret;
}

