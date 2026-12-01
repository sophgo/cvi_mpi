CVI_ISP_COMM_SET = \
"""
CVI_S32 CVI_ISP_Set{struct_name}Attr(VI_PIPE ViPipe, const {module_struct_name} *{struct_pointer})
{{
	ISP_LOG_DEBUG("+\n");
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {{
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}}

	if ({struct_pointer} == CVI_NULL) {{
		return CVI_FAILURE;
	}}

	CVI_S32 ret = CVI_SUCCESS;

	ret = isp_{module_name}_ctrl_set_{sub_struct_name}_attr(ViPipe, {struct_pointer});

	return ret;
}}
"""

CVI_ISP_COMM_SET = \
"""
CVI_S32 CVI_ISP_Get{struct_name}Attr(VI_PIPE ViPipe, {module_struct_name} *{struct_pointer})
{{
	if ((ViPipe < 0) || (ViPipe >= VI_MAX_PIPE_NUM)) {{
		ISP_LOG_ERR("ViPipe %d value error\n", ViPipe);
		return -ENODEV;
	}}

	if ({struct_pointer} == CVI_NULL) {{
		return CVI_FAILURE;
	}}

	CVI_S32 ret = CVI_SUCCESS;
	const {module_struct_name} *pTemp = NULL;

	ret = isp_{module_name}_ctrl_get_{sub_struct_name}_attr(ViPipe, &pTemp);
	if (pTemp != NULL) {{
		memcpy(struct_pointer, pTemp, sizeof(module_struct_name));
	}}

	return ret;
}}
"""
