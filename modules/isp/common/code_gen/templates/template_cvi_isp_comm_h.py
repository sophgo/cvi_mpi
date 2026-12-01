CVI_COMM_HEADER_ENUM = \
"""\
typedef enum _{enum_name} {{
{enum_body}
}} {enum_name};
"""

CVI_COMM_HEADER_STRUCT = \
"""\
typedef struct _{struct_name} {{
{struct_body}
}} {struct_name};
"""

CVI_COMM_HEADER_MANUAL_STRUCT = \
"""\
typedef struct _{struct_man_name} {{
{struct_man_body}
}} {struct_man_name};
"""

CVI_COMM_HEADER_AUTO_STRUCT = \
"""\
typedef struct _{struct_auto_name} {{
{struct_auto_body}
}} {struct_auto_name};
"""
DEFINE_LINE = "#define {define_name} ({define_value})\n"

ENUM_LINE_V1 = "\t{enum_ele_name},\n"

ENUM_LINE_V2 = "\t{enum_ele_name} = {enum_ele_value},\n"

RANGE_COMMENT = " /*RW; Range: [{range_min}, {range_max}]*/"

STRUCT_LINE = "\t{d_type} {param_name};{range_comment}\n"

STRUCT_LINE_1D_ISO = "\t{d_type} {param_name}[ISP_AUTO_ISO_STRENGTH_NUM];{range_comment}\n"

STRUCT_LINE_1D_LV = "\t{d_type} {param_name}[ISP_AUTO_LV_NUM];{range_comment}\n"

STRUCT_LINE_1D = "\t{d_type} {param_name}[{lut_num}];{range_comment}\n"

STRUCT_LINE_2D_ISO = "\t{d_type} {param_name}[ISP_AUTO_ISO_STRENGTH_NUM][{lut_num}];{range_comment}\n"

STRUCT_LINE_2D_LV = "\t{d_type} {param_name}[ISP_AUTO_LV_NUM][{lut_num}];{range_comment}\n"

STRUCT_LINE_MAN = "\t{struct_man_name} stManual;\n"

STRUCT_LINE_AUTO = "\t{struct_auto_name} stAuto;\n"


