JSON_STRUCT_ENUM_FUNC = \
"""\
static void {enum_name}_JSON(int r_w_flag, JSON *j, char *key, {enum_name} *value)
{{
	JSON *obj = 0;

	if (r_w_flag == R_FLAG) {{
		if (cvi_json_object_object_get_ex2(j, key, &obj)) {{
			int temp;

			temp = cvi_json_object_get_int(obj);
			JSON_CHECK_RANGE(key, &temp, {enum_first_ele}, {enum_last_ele});
			*value = temp;
		}} else {{
			JSON_PRINT_ERR_NOT_EXIST(key);
		}}
	}} else {{
		obj = cvi_json_object_new_int(*value);
		if (cvi_json_object_is_type(j, cvi_json_type_array)) {{
			cvi_json_object_array_add(j, obj);
		}} else {{
			cvi_json_object_object_add(j, key, obj);
		}}
	}}
}}
"""

JSON_STRUCT_STRUCT_FUNC = \
"""\
void {struct_name}_JSON(int r_w_flag, JSON *j, char *key, {struct_name} *data)
{{
	 JSON_START(r_w_flag);

{struct_body}
	JSON_END(r_w_flag);
}}
"""

JSON_STRUCT_MAN_STRUCT_FUNC = \
"""\
static void {struct_man_name}_JSON(int r_w_flag, JSON *j, char *key, {struct_man_name} *data)
{{
	JSON_START(r_w_flag);

{struct_man_body}
	JSON_END(r_w_flag);
}}
"""

JSON_STRUCT_AUTO_STRUCT_FUNC = \
"""\
static void {struct_auto_name}_JSON(int r_w_flag, JSON *j, char *key, {struct_auto_name} *data)
{{
	JSON_START(r_w_flag);

{struct_auto_body}
	JSON_END(r_w_flag);
}}
"""

JSON_STRUCT_LINE_V = "\tJSON(r_w_flag, {d_type}, {param_name});\n"

JSON_STRUCT_LINE_A = "\tJSON_A(r_w_flag, {d_type}, {param_name}, {array_num_exp});\n"

JSON_STRUCT_LINE_MAN = "\tJSON(r_w_flag, {struct_man_name}, stManual);\n"

JSON_STRUCT_LINE_AUTO = "\tJSON(r_w_flag, {struct_auto_name}, stAuto);\n"
