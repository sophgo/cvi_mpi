ISP_PARAM_LINE_V = "\tINIT_V((*attr), {param_name}, {param_value});\n"
ISP_PARAM_LINE_V_A = "\tINIT_V_ARRAY((*attr), {param_name},{param_value});\n"

ISP_PARAM_LINE_1D_ISO = "\tINIT_A((*attr), {param_name}, {param_value});\n"
ISP_PARAM_LINE_2D_ISO = "\tINIT_A_LUT_T((*attr), {param_name}, {lut_num},{param_value});\n"

ISP_PARAM_LINE_1D_LV = "\tINIT_LV_A((*attr), {param_name}, {param_value});\n"
ISP_PARAM_LINE_2D_LV = "\tINIT_LV_A_LUT_T((*attr), {param_name}, {lut_num},{param_value});\n"

ISP_PARAM_LINE_CALL_FUNC = "\t{isp_param_struct_func}(ViPipe, param);\n"
ISP_PARAM_LINE_CALL_FUNC_WDR = "\t{isp_param_struct_func}(ViPipe, wdrEn, param);\n"

ISP_PARAM_SDR_WDR_BLOCK = \
"""\
	if (wdrEn) {{
	{line_wdr}\
	}} else {{
	{line_sdr}\
	}}
"""

ISP_PARAM_STRUCT_BLOCK = \
"""\
	{struct_name} {param_name}{lut_str} =
{init_block};

	memcpy(&(attr->{param_name}), &{param_name}, sizeof({struct_name}));
"""

ISP_PARAM_FUNC = \
"""\
static CVI_VOID set{module_name_title}Default(VI_PIPE ViPipe, U_ISP_PARAM_DEFAULT *param)
{{
	ISP_LOG_DEBUG("(%d)\\n", ViPipe);

{param_func_body}\
}}
"""

ISP_PARAM_STRUCT_FUNC = \
"""\
static CVI_VOID set{struct_name_title}(VI_PIPE ViPipe, U_ISP_PARAM_DEFAULT *param)
{{
	ISP_LOG_DEBUG("(%d)\\n", ViPipe);

	{struct_name} *attr = &param->{union_struct_name};
	memset(attr, 0, sizeof({struct_name}));

{param_func_struct_body}
	{isp_inner_set_func}(ViPipe, attr);
}}
"""

ISP_PARAM_FUNC_WDR = \
"""\
static CVI_VOID set{module_name_title}Default(VI_PIPE ViPipe, CVI_U32 wdrEn, U_ISP_PARAM_DEFAULT *param)
{{
	ISP_LOG_DEBUG("(%d)\\n", ViPipe);

{param_func_body}\
}}
"""

ISP_PARAM_STRUCT_FUNC_WDR = \
"""\
static CVI_VOID set{struct_name_title}(VI_PIPE ViPipe, CVI_U32 wdrEn, U_ISP_PARAM_DEFAULT *param)
{{
	ISP_LOG_DEBUG("(%d)\\n", ViPipe);

	{struct_name} *attr = &param->{union_struct_name};
	memset(attr, 0, sizeof({struct_name}));

{param_func_struct_body}
	{isp_inner_set_func}(ViPipe, attr);
}}
"""

ISP_PARAM_MODULE_UNION = \
"""\
typedef union {{
{union_body}\
}} U_ISP_PARAM_DEFAULT;

"""

ISP_PARAM_MODULE_DEFAULT = \
"""\
static CVI_S32 setIspIqParamModuleDefault(VI_PIPE ViPipe, CVI_U32 wdrEn, U_ISP_PARAM_DEFAULT *param)
{{
{func_caller_body}
	return 0;
}}
"""
