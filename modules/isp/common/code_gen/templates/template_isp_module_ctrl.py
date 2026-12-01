ISP_MODULE_CTRL_INCLUDE = \
"""\
#include "cvi_comm_isp.h"
#include "isp_main_local.h"
#include "isp_debug.h"
#include "isp_defines.h"
#include "isp_mgr_buf.h"
"""

ISP_MODULE_CTRL_GET_RUNTIME = \
"""
struct isp_{module_name}_ctrl_runtime  *_get_{module_name}_ctrl_runtime(VI_PIPE ViPipe)
{{
	CVI_BOOL isVipipeValid = ((ViPipe >= 0) && (ViPipe < VI_MAX_PIPE_NUM));

	if (!isVipipeValid) {{
		ISP_LOG_WARNING("Wrong ViPipe(%d)\\n", ViPipe);
		return NULL;
	}}

	struct isp_{module_name}_ctrl_runtime *p_{module_name}_rt = CVI_NULL;

	isp_mgr_buf_get_runtime_addr(ViPipe, {module_block_name}, (CVI_VOID *)&p_{module_name}_rt);

	return p_{module_name}_rt;
}}
"""

ISP_MODULE_CTRL_VALID = \
"""
static CVI_S32 isp_{module_name}_ctrl_check_{struct_name_brief_lower}_attr_valid(const {struct_name} *{struct_pointer})
{{
	CVI_S32 ret = CVI_SUCCESS;

{valid_body}
	return ret;
}}
"""

ISP_MODULE_CTRL_VALID_LINE_CONST = "\tCHECK_VALID_CONST({struct_pointer}, {param_name}, {range_min}, {range_max});\n"
ISP_MODULE_CTRL_VALID_LINE_1D_A = "\tCHECK_VALID_ARRAY_1D({struct_pointer}, {param_name}, {lut}, {range_min}, {range_max});\n"

ISP_MODULE_CTRL_VALID_LINE_1D_ISO = "\tCHECK_VALID_AUTO_ISO_1D({struct_pointer}, {param_name}, {range_min}, {range_max});\n"
ISP_MODULE_CTRL_VALID_LINE_2D_ISO = "\tCHECK_VALID_AUTO_ISO_2D({struct_pointer}, {param_name}, {lut}, {range_min}, {range_max});\n"

ISP_MODULE_CTRL_VALID_LINE_1D_LV = "\tCHECK_VALID_AUTO_LV_1D({struct_pointer}, {param_name}, {range_min}, {range_max});\n"
ISP_MODULE_CTRL_VALID_LINE_2D_LV = "\tCHECK_VALID_AUTO_LV_2D({struct_pointer}, {param_name}, {lut}, {range_min}, {range_max});\n"

ISP_MODULE_CTRL_GET_ATTR = \
"""
CVI_S32 isp_{module_name}_ctrl_get_{struct_name_brief_lower}_attr(VI_PIPE ViPipe, const {struct_name} **{struct_addr_pointer})
{{
	if ({struct_addr_pointer} == CVI_NULL) {{
		return CVI_FAILURE;
	}}

	CVI_S32 ret = CVI_SUCCESS;

	struct isp_{module_name}_shared_buffer *shared_buffer = CVI_NULL;

	isp_mgr_buf_get_attr_addr(ViPipe, {module_block_name}, (CVI_VOID *) &shared_buffer);
	*{struct_addr_pointer} = &(shared_buffer->{module_shared_buffer_struct_instance});

	isp_mgr_buf_invalid_module_attr_cache(ViPipe, {module_block_name});

	return ret;
}}
"""

ISP_MODULE_CTRL_SET_ATTR = \
"""
CVI_S32 isp_{module_name}_ctrl_set_{struct_name_brief_lower}_attr(VI_PIPE ViPipe, const {struct_name} *{struct_pointer})
{{
	if ({struct_pointer} == CVI_NULL) {{
		return CVI_FAILURE;
	}}

	CVI_S32 ret = CVI_SUCCESS;
	struct isp_{module_name}_ctrl_runtime *runtime = _get_{module_name}_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {{
		return CVI_FAILURE;
	}}

	ret = isp_{module_name}_ctrl_check_{struct_name_brief_lower}_attr_valid({struct_pointer});
	if (ret != CVI_SUCCESS)
		return ret;

	const {struct_name} *p = CVI_NULL;

	isp_{module_name}_ctrl_get_{struct_name_brief_lower}_attr(ViPipe, &p);
	memcpy((void *)p, {struct_pointer}, sizeof(*{struct_pointer}));

	runtime->preprocess_updated = CVI_TRUE;
{set_attr_post_hook}
	isp_mgr_buf_flush_module_attr_cache(ViPipe, {module_block_name});

	return ret;
}}
"""

