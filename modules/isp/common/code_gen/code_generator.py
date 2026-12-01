import yaml
import json
import os
import copy
import time
from copy import deepcopy

from templates.template_cvi_isp import *
from templates.template_cvi_isp_comm_h import *
from templates.template_isp_json_struct import *
from templates.template_isp_module_ctrl import *
from templates.template_isp_param_default import *
from templates.template_layout import *

from code_common import *

from module_param_parse import ModuleParamParse

from openpyxl import load_workbook

class CodeGenerator:
    SAVE_RET = "ret"

    def __init__(self, data, debug = 0):
        self.data = data
        self.pqtool_layout = None
        self.pqtool_level = None
        self.isp_header = None
        self.isp_struct = None
        self.isp_param = None
        self.debug = debug

        self.save_dir = f"{self.SAVE_RET}/{self._get_module_name()}"

        if not os.path.exists(self.save_dir):
            os.makedirs(self.save_dir)

        log_file = self._get_module_name()
        log_file = log_file.replace(" ", "_")
        self.logger = ClassLogger.get_logger(self.__class__.__name__, log_file, log_dir=self.save_dir)

        # dump yaml
        if debug:
            save_data = deepcopy(data)
            save_data = ModuleParamParse._escape_newlines(save_data)
            yaml_save_path = os.path.join(self.save_dir, self._get_module_name() + ".yaml")
            L_D.dump(save_data, yaml_save_path)

        self.line_module_comment_begin = f"//{'-' * 80}\n"\
                              f"// {self._get_module_name()} {'<' * 8}\n"\
                              f"//{'-' * 80}\n"
        self.line_module_comment_end = f"//{'-' * 80}\n"\
                              f"// {self._get_module_name()} {'>' * 8}\n"\
                              f"//{'-' * 80}\n"

        self._sort_struct()

    def _sort_struct(self):
        struct_sort_ls = []
        struct_dict = self._get_struct()

        for struct_name, struct_val in struct_dict.items():
            struct_sort_ls.append(struct_name)

            members = self._get_attr_members(struct_name)
            for member in members.keys():
                d_type = self._get_attr_member_info(struct_name, member, P_TYPE)
                if d_type in struct_dict:
                    if d_type == struct_name:
                        continue
                    if d_type in struct_sort_ls:
                        idx0 = struct_sort_ls.index(d_type)
                        idx1 = struct_sort_ls.index(struct_name)
                        if idx0 > idx1:
                            struct_sort_ls.remove(d_type)
                            struct_sort_ls.insert(idx1, d_type)
                    else:
                        idx = struct_sort_ls.index(struct_name)
                        struct_sort_ls.insert(idx, d_type)

        sort_struct_dict = {struct: self.data[struct] for struct in struct_sort_ls if struct in self.data}
        other_dict = {k: v for k, v in self.data.items() if k not in struct_sort_ls}

        self.data = {**other_dict, **sort_struct_dict}


    @classmethod
    def code_gen_from_yaml(cls, yaml_path, debug=0):
        data = L_D.load(yaml_path)
        if data is None or len(data) == 0:
            print(f"CodeGenerator's data is None, exit!")
            exit(1)
        return cls(data, debug)

    @classmethod
    def code_gen_from_excel(cls, excel_parser, sheet, debug=0):
        data_tmp = excel_parser.parse(sheet)[0]
        if data_tmp is None:
            print(f"CodeGenerator's data is None, exit!")
            exit(1)

        data = {}

        data[M_MODULE] = data_tmp["module_name"]
        api_ls = data_tmp["apis"]

        define_dict = {}
        enum_dict = {}

        for api in api_ls:
            attribute_dict = {}
            api_name = api[P_API]
            attribute = api["attribute"]
            member_ls = api["member"]

            attribute_dict[attribute] = {}
            attribute_dict[attribute][P_TITLE] = attribute
            attribute_dict[attribute][P_API] = api_name
            attribute_dict[attribute][P_MEMBERS] = {}

            for member in member_ls:
                member.pop("describe")
                member.pop("is_key_param")
                member.pop("reg_name")
                member_dict = {member[P_MEMBER]: member}
                attribute_dict[attribute][P_MEMBERS].update(member_dict)

                member_type = member[P_TYPE]
                member_default = member[P_DEFAULT]
                member_range = member[P_RANGE]
                member_length = member[P_LENGTH]

                # get define
                member_length_ls = [i.strip() for i in member_length.split(",")]
                if len(member_length_ls) > 1:
                    define_name = member_length_ls[1]
                    define_value = member_length_ls[0]
                    define_dict.update({define_name: int(define_value)})

                # get enum
                member_range_ls = [i.strip() for i in member_range.split("\n")]

                if len(member_range_ls) <= 1:
                    continue;

                is_enum_type = True
                enum_dict_tmp = {member_type:
                                     {"type": P_ENUM,
                                      P_MEMBERS: {},
                                     },
                                 }

                pre_enum_val = -1
                for range_val in member_range_ls:
                    range_val_ls = [i.strip() for i in range_val.split(",")]
                    if len(range_val_ls) > 1:
                        pre_enum_val = int(range_val_ls[1])
                    else:
                        pre_enum_val += 1
                    enum_dict_tmp[member_type][P_MEMBERS].update({range_val_ls[0]: {"value": pre_enum_val}})
                    if range_val.isnumeric():
                        is_num_type = False
                        break;

                if is_enum_type:
                    enum_dict.update(enum_dict_tmp)

            if len(define_dict) > 0:
                data.update({M_DEFINES: define_dict})

            if len(enum_dict) > 0:
                data.update(enum_dict)

            data.update(attribute_dict)

        return cls(data, debug)

    def _get_module_name(self):
        return self.data.get(M_MODULE)

    def _get_defines(self):
        return self.data.get(M_DEFINES, None)

    def _get_enum(self):
        enum_dict = {}

        for key, val in self.data.items():
            if P_TYPE in val and val[P_TYPE] == P_ENUM:
                enum_dict.update({key: val})

        return enum_dict

    def _get_struct(self):
        struct_dict = {}

        for key, val in self.data.items():
            #if M_ATTR_S in key:
            if P_API in val:
                struct_dict.update({key: val})

        return struct_dict

    def _get_struct_title(self, struct):
        # str
        return self.data[struct][P_TITLE]

    def _get_struct_api(self, struct):
        return self.data[struct][P_API]

    def _get_attr_members(self, attr):
        # dict
        if attr in self.data:
            return self.data[attr][P_MEMBERS]
        else:
            return None

    def _get_attr_member_info(self, attr, member, info_key):
        # val
        member_info_dict = self.data[attr][P_MEMBERS]

        if member not in member_info_dict:
            return None

        info_dict = member_info_dict[member]

        if info_key == P_TYPE or info_key == P_DEFAULT:
            ret = info_dict[info_key]
        elif info_key == P_RANGE:
            range_min = 0xffffff
            range_max = -1
            if info_dict[P_RANGE].lower() == "none":
                ret = [range_min, range_max]
                return ret
            # check the type
            enum_dict = self._get_enum()
            p_type = info_dict[P_TYPE]

            if p_type in enum_dict:
                enum_member = enum_dict[p_type][P_MEMBERS]
                for enum_ele_name, val_dict in enum_member.items():
                    # *_MAX / *_NUM are count sentinels, not selectable values
                    if enum_ele_name.endswith(("_MAX", "_NUM")):
                        continue
                    if val_dict[P_VALUE] < range_min:
                        range_min = val_dict[P_VALUE]
                    elif val_dict[P_VALUE] > range_max:
                        range_max = val_dict[P_VALUE]
            else:
                range_min, range_max = info_dict[P_RANGE].split(",")
                range_min = int(range_min)
                range_max = int(range_max)
            ret = [range_min, range_max]
        elif info_key == P_BY_ISO:
            ret = info_dict.get(P_AUTO_ATTR, "none")
            if ret != P_BY_ISO:
                ret = 0
            else:
                ret = 1
        elif info_key == P_BY_LV:
            ret = info_dict.get(P_AUTO_ATTR, "none")
            if ret != P_BY_LV:
                ret = 0
            else:
                ret = 1
        elif info_key == P_LEVEL:
            ret = info_dict.get(info_key, 0)
            if isinstance(ret, str) and ret.isnumeric():
                ret = int(ret)
                if ret < 0:
                    ret = 0
                elif ret > 3:
                    ret = 3
            else:
                ret = 0
        elif info_key == P_LENGTH:
            len_val = info_dict.get(info_key, "1")
            len_num = 1
            len_define = None

            if "," in len_val:
                len_val_ls = len_val.split(",")
                if len(len_val_ls) > 1 and not len_val_ls[1].isnumeric():
                    len_define = len_val_ls[1]
                    len_num = int(len_val_ls[0])
            else:
                len_num = int(len_val)

            ret = [len_num, len_define]
        else:
            return None

        return ret

    def _new_line_strip(self, input_str, max_keep_new_line_num = 1):
        if max_keep_new_line_num <= 1:
            max_keep_new_line_num = 1

        ret_str = ""
        continue_cnt = 0
        for ch in input_str:
            if ch == "\n":
                continue_cnt += 1
            else:
                continue_cnt = 0

            if continue_cnt <= max_keep_new_line_num:
                ret_str += ch

        return ret_str

    def _format_set_attr_post_hook(self, hook_str):
        if not hook_str:
            return ""
        lines = [ln.strip() for ln in hook_str.splitlines() if ln.strip()]
        return "\n".join("\t" + ln for ln in lines) + "\n"

    def _get_member_struct_path(self, member, struct_name, parent_path=""):
        path_ls = []
        base_path = parent_path if parent_path else member

        members = self._get_attr_members(struct_name)

        if members is None:
            return path_ls

        for member in members.keys():
            d_length = self._get_attr_member_info(struct_name, member, P_LENGTH)
            d_type = self._get_attr_member_info(struct_name, member, P_TYPE)
            len_num, len_define = d_length[0], d_length[1]

            sub_members = self._get_attr_members(d_type)

            full_path = f"{base_path}.{member}"

            if sub_members is None:
                path_ls.append([full_path, struct_name])
            else:
                if len_num == 1:
                    path_ls.extend(self._get_member_struct_path(
                        member, d_type, full_path
                    ))
                else:
                    for i in range(len_num):
                        array_element_path = f"{full_path}[{i}]"
                        path_ls.extend(self._get_member_struct_path(
                            member, d_type, array_element_path
                        ))

        a = path_ls
        return path_ls

    def _generate_layout(self):
        self.logger.debug("generate layout!")

        layout_contents = []
        layout_layouts = []

        struct_dict = self._get_struct()

        for struct_name, struct_val in struct_dict.items():
            # api is none, skip
            struct_api = self._get_struct_api(struct_name)

            if struct_api == "none":
                continue

            layout_title = self._get_struct_title(struct_name)
            layout_members = []

            attr_ls = []
            attr_man_ls = []
            attr_auto_ls = []

            members = self._get_attr_members(struct_name)
            for member in members.keys():
                by_iso = self._get_attr_member_info(struct_name, member, P_BY_ISO)
                by_lv = self._get_attr_member_info(struct_name, member, P_BY_LV)
                d_type = self._get_attr_member_info(struct_name, member, P_TYPE)

                if by_iso or by_lv:
                    member_man_name = f"{struct_name}.stManual.{member}"
                    member_auto_name = f"{struct_name}.stAuto.{member}"
                    attr_man_ls.append(member_man_name)
                    attr_auto_ls.append(member_auto_name)
                else:
                    if d_type in struct_dict.keys():
                        member_sub_name = self._get_member_struct_path(member, d_type)
                        member_sub_name_ls = [f"{struct_name}.{ele[0]}"for ele in member_sub_name]
                        attr_ls.extend(member_sub_name_ls)
                    else:
                        member_name = f"{struct_name}.{member}"
                        attr_ls.append(member_name)

            layout_members = attr_ls + attr_man_ls + attr_auto_ls

            layout_contents.append(struct_name)
            layout_layouts.append({"TITLE": layout_title, "MEMBER": layout_members})

        layout_module_dict = copy.deepcopy(LAYOUT_MODULE_DICT)
        layout_module_dict["ID"] = self._get_module_name()
        layout_module_dict["CONTENTS"]["CONTENT"] = layout_contents
        layout_module_dict["LAYOUTS"]["LAYOUT"] = layout_layouts

        if self.debug:
            save_path = os.path.join(self.save_dir, f"layout_{self._get_module_name()}.json")
            L_D.dump(layout_module_dict, save_path)

        return layout_module_dict

    def _generate_level(self):
        self.logger.debug("generate level!")
        level_dict = {}

        struct_dict = self._get_struct()

        for struct_name, struct_val in struct_dict.items():
            struct_level_dict = {}
            struct_level_ex_dict = {}
            members = self._get_attr_members(struct_name)
            for member in members.keys():
                level = self._get_attr_member_info(struct_name, member, P_LEVEL)
                if level == 0:
                    continue
                by_iso = self._get_attr_member_info(struct_name, member, P_BY_ISO)
                by_lv = self._get_attr_member_info(struct_name, member, P_BY_LV)

                if by_iso or by_lv:
                    struct_level_ex_dict.update({member: level})
                else:
                    struct_level_dict.update({member: level})
            if len(struct_level_dict) > 0:
                level_struct_name = struct_name
                level_dict.update({level_struct_name: struct_level_dict})
            if len(struct_level_ex_dict) > 0:
                level_struct_name = f"@{struct_name}"
                level_dict.update({level_struct_name: struct_level_ex_dict})

        if self.debug:
            save_path = os.path.join(self.save_dir, f"level_{self._get_module_name()}.json")
            L_D.dump(level_dict, save_path)

        return level_dict

    def _generate_isp_header(self):
        self.logger.debug("generate isp header")
        module_name = self._get_module_name()
        define_dict = self._get_defines()
        enum_dict = self._get_enum()
        struct_dict = self._get_struct()
        define_lines = ""
        enum_lines_ls = []
        struct_lines_ls = []

        # define
        if (define_dict is not None):
            for define_name, define_value in define_dict.items():
                define_lines += DEFINE_LINE.format(
                        define_name = define_name,
                        define_value = define_value,
                )

        # enum
        for enum_name, enum_val in enum_dict.items():
            if enum_name == "ISP_OP_TYPE_E":
                continue

            enum_lines = ""
            enum_body = ""

            member_dict = enum_val[P_MEMBERS]
            inc_enum_val = 0
            for member_name, member_val in member_dict.items():
                member_val = member_val[P_VALUE]
                if member_val != inc_enum_val:
                    inc_enum_val = member_val
                    enum_body += ENUM_LINE_V2.format(
                            enum_ele_name = member_name,
                            enum_ele_value = member_val
                    )
                else:
                    enum_body += ENUM_LINE_V1.format(enum_ele_name = member_name)
                inc_enum_val += 1

            enum_lines = CVI_COMM_HEADER_ENUM.format(
                    enum_name = enum_name,
                    enum_body = enum_body.rstrip("\n")
            )
            enum_lines_ls.append(enum_lines)

        # struct
        for struct_name, struct_val in struct_dict.items():
            attr_line_ls = []
            attr_man_line_ls = []
            attr_auto_line_ls = []

            members = self._get_attr_members(struct_name)

            for member in members.keys():
                d_type = self._get_attr_member_info(struct_name, member, P_TYPE)
                d_range = self._get_attr_member_info(struct_name, member, P_RANGE)
                d_length = self._get_attr_member_info(struct_name, member, P_LENGTH)
                by_iso = self._get_attr_member_info(struct_name, member, P_BY_ISO)
                by_lv = self._get_attr_member_info(struct_name, member, P_BY_LV)

                range_comment = RANGE_COMMENT.format(
                        range_min = hex(d_range[0]),
                        range_max = hex(d_range[1])
                        # range_min = str(d_range[0]),
                        # range_max = str(d_range[1])
                )

                if d_type in struct_dict.keys():
                    range_comment = ""

                lut_num, lut_define = d_length[0], d_length[1]

                if lut_num > 1:
                    if lut_define is not None:
                        lut_num = lut_define
                    if by_iso:
                        attr_man_line_ls.append(STRUCT_LINE_1D.format(
                                d_type = d_type,
                                param_name = member,
                                lut_num = lut_num,
                                range_comment = range_comment
                        ))
                        attr_auto_line_ls.append(STRUCT_LINE_2D_ISO.format(
                                d_type = d_type,
                                param_name = member,
                                lut_num = lut_num,
                                range_comment = range_comment
                        ))
                    elif by_lv:
                        attr_man_line_ls.append(STRUCT_LINE_1D.format(
                                d_type = d_type,
                                param_name = member,
                                lut_num = lut_num,
                                range_comment = range_comment
                        ))
                        attr_auto_line_ls.append(STRUCT_LINE_2D_LV.format(
                                d_type = d_type,
                                param_name = member,
                                lut_num = lut_num,
                                range_comment = range_comment
                        ))
                    else:
                        attr_line_ls.append(STRUCT_LINE_1D.format(
                            d_type = d_type,
                            param_name = member,
                            lut_num = lut_num,
                            range_comment = range_comment
                        ))
                else:
                    if by_iso:
                        attr_man_line_ls.append(STRUCT_LINE.format(
                                d_type = d_type,
                                param_name = member,
                                range_comment = range_comment
                        ))
                        attr_auto_line_ls.append(STRUCT_LINE_1D_ISO.format(
                                d_type = d_type,
                                param_name = member,
                                range_comment = range_comment
                        ))
                    elif by_lv:
                        attr_man_line_ls.append(STRUCT_LINE.format(
                                d_type = d_type,
                                param_name = member,
                                range_comment = range_comment
                        ))
                        attr_auto_line_ls.append(STRUCT_LINE_1D_LV.format(
                                d_type = d_type,
                                param_name = member,
                                range_comment = range_comment
                        ))
                    else:
                        attr_line_ls.append(STRUCT_LINE.format(
                            d_type = d_type,
                            param_name = member,
                            range_comment = range_comment
                        ))
            # deal ls -> str
            attr_lines = ""
            attr_man_lines = ""
            attr_auto_lines = ""

            if len(attr_man_line_ls) > 0:
                assert(len(attr_man_line_ls) == len(attr_auto_line_ls))

                struct_man_name, struct_auto_name = get_man_auto_struct_name(struct_name)
                # update attr_line_ls
                attr_line_ls.append(STRUCT_LINE_MAN.format(struct_man_name = struct_man_name))
                attr_line_ls.append(STRUCT_LINE_AUTO.format(struct_auto_name = struct_auto_name))

                attr_man_lines = CVI_COMM_HEADER_MANUAL_STRUCT.format(
                        struct_man_name = struct_man_name,
                        struct_man_body = "".join(attr_man_line_ls).rstrip("\n")
                )

                attr_auto_lines = CVI_COMM_HEADER_AUTO_STRUCT.format(
                        struct_auto_name = struct_auto_name,
                        struct_auto_body = "".join(attr_auto_line_ls).rstrip("\n")
                )
                struct_lines_ls.append(attr_man_lines)
                struct_lines_ls.append(attr_auto_lines)

            if len(attr_line_ls) > 0:
                attr_lines = CVI_COMM_HEADER_STRUCT.format(
                        struct_name = struct_name,
                        struct_body = "".join(attr_line_ls).rstrip("\n")
                )
                struct_lines_ls.append(attr_lines)

        if define_lines:
            define_lines += "\n"

        ret_enum_lines = ""
        if enum_lines_ls:
            ret_enum_lines = "\n".join(enum_lines_ls) + "\n"

        ret_lines = define_lines + ret_enum_lines + "\n".join(struct_lines_ls)
        ret_lines = self.line_module_comment_begin + ret_lines + self.line_module_comment_end + "\n"

        # debug
        if self.debug:
            save_path = os.path.join(self.save_dir, f"cvi_comm_isp_{self._get_module_name()}.h")
            L_D.dump(ret_lines, save_path)

        return ret_lines


    def _generate_isp_struct(self):
        self.logger.debug("generate isp struct!")
        module_name = self._get_module_name()
        define_dict = self._get_defines()
        enum_dict = self._get_enum()
        struct_dict = self._get_struct()

        # enum
        ret_enum_lines = ""
        for enum_name, enum_val in enum_dict.items():
            if enum_name == "ISP_OP_TYPE_E":
                continue
            enum_func_lines = ""
            member_dict = enum_val[P_MEMBERS]
            enum_start = list(member_dict.keys())[0]
            enum_end = list(member_dict.keys())[-1]

            enum_func_lines = JSON_STRUCT_ENUM_FUNC.format(
                    enum_name = enum_name,
                    enum_first_ele = enum_start,
                    enum_last_ele = enum_end
            )

            ret_enum_lines += enum_func_lines

        # struct
        ret_struct_lines = ""
        for struct_name, struct_val in struct_dict.items():
            fun_man_lines = ""
            fun_auto_lines = ""
            fun_lines = ""
            attr_line_ls = []
            attr_man_line_ls = []
            attr_auto_line_ls = []

            members = self._get_attr_members(struct_name)

            for member in members.keys():
                d_type = self._get_attr_member_info(struct_name, member, P_TYPE)
                d_length = self._get_attr_member_info(struct_name, member, P_LENGTH)
                by_iso = self._get_attr_member_info(struct_name, member, P_BY_ISO)
                by_lv = self._get_attr_member_info(struct_name, member, P_BY_LV)

                lut_num, lut_define = d_length[0], d_length[1]
                if by_iso or by_lv:
                    if lut_num > 1:
                        if lut_define is not None:
                            lut_num = lut_define
                        lut_str_man = lut_num
                        if by_iso:
                            lut_str_auto = f"{lut_num} * {P_ISO_NUM}"
                        else:
                            lut_str_auto = f"{lut_num} * {P_LV_NUM}"

                        attr_man_line_ls.append(JSON_STRUCT_LINE_A.format(
                            d_type = d_type,
                            param_name = member,
                            array_num_exp = str(lut_str_man)
                        ))

                        attr_auto_line_ls.append(JSON_STRUCT_LINE_A.format(
                            d_type = d_type,
                            param_name = member,
                            array_num_exp = lut_str_auto
                        ))

                    else:
                        lut_str_auto = P_ISO_NUM if by_iso else P_LV_NUM
                        attr_man_line_ls.append(JSON_STRUCT_LINE_V.format(
                            d_type = d_type,
                            param_name = member,
                        ))

                        attr_auto_line_ls.append(JSON_STRUCT_LINE_A.format(
                            d_type = d_type,
                            param_name = member,
                            array_num_exp = lut_str_auto
                        ))
                else:
                    if lut_num > 1:
                        if lut_define is not None:
                            lut_num = lut_define
                        attr_line_ls.append(JSON_STRUCT_LINE_A.format(
                            d_type = d_type,
                            param_name = member,
                            array_num_exp = str(lut_num)
                        ))
                    else:
                        attr_line_ls.append(JSON_STRUCT_LINE_V.format(
                            d_type = d_type,
                            param_name = member,
                        ))

            if len(attr_man_line_ls) > 0:
                assert(len(attr_man_line_ls) == len(attr_auto_line_ls))

                struct_man_name, struct_auto_name = get_man_auto_struct_name(struct_name)
                # update attr_line_ls
                attr_line_ls.append(JSON_STRUCT_LINE_MAN.format(
                    struct_man_name = struct_man_name
                ))

                attr_line_ls.append(JSON_STRUCT_LINE_AUTO.format(
                    struct_auto_name = struct_auto_name
                ))

                fun_man_lines = JSON_STRUCT_MAN_STRUCT_FUNC.format(
                        struct_man_name = struct_man_name,
                        struct_man_body = "".join(attr_man_line_ls)
                )

                fun_auto_lines = JSON_STRUCT_AUTO_STRUCT_FUNC.format(
                        struct_auto_name = struct_auto_name,
                        struct_auto_body = "".join(attr_auto_line_ls)
                )


            if len(attr_line_ls) > 0:
                fun_lines = JSON_STRUCT_STRUCT_FUNC.format(
                        struct_name = struct_name,
                        struct_body = "".join(attr_line_ls)
                )

            ret_struct_lines += fun_man_lines + fun_auto_lines + fun_lines

        ret_lines = ret_enum_lines + ret_struct_lines
        ret_lines = self.line_module_comment_begin + ret_lines + self.line_module_comment_end + "\n"
        # debug
        if self.debug:
            save_path = os.path.join(self.save_dir, f"isp_json_struct_{self._get_module_name()}.c")
            L_D.dump(ret_lines, save_path)

        return ret_lines

    def _generate_isp_param_line(self, param_name, param_value,
                                 d_length, by_iso, by_lv):

        lut_num = d_length[0]
        param_value = get_param_value(d_length, lut_num, by_iso, by_lv, param_value)

        param_line_ls = []
        if lut_num == 1:
            if by_iso:
                param_line_ls.append(ISP_PARAM_LINE_1D_ISO.format(
                    param_name = param_name,
                    param_value = param_value
                ))
            elif by_lv:
                param_line_ls.append(ISP_PARAM_LINE_1D_LV.format(
                    param_name = param_name,
                    param_value = param_value
                ))
            else:
                param_line_ls.append(ISP_PARAM_LINE_V.format(
                    param_name = param_name,
                    param_value = param_value
                ))
        else:
            if (not by_iso) and (not by_lv):
                # cut
                new_param_value = cut_long_value(param_value)
                if new_param_value == param_value:
                    new_param_value = " " + new_param_value
                param_line_ls.append(ISP_PARAM_LINE_V_A.format(
                    param_name = param_name,
                    param_value = new_param_value
                ))

            else:
                if by_iso:
                    line_template = ISP_PARAM_LINE_2D_ISO
                else:
                    line_template = ISP_PARAM_LINE_2D_LV
                lut_num, lut_define = d_length[0], d_length[1]
                if lut_define is not None:
                    lut_num = lut_define
                flat_param_value = ",".join(param_value)
                new_param_value = cut_long_value(flat_param_value)
                if new_param_value == flat_param_value:
                    new_param_value = " " + new_param_value
                param_line_ls.append(line_template.format(
                    param_name = param_name,
                    lut_num = lut_num,
                    param_value = new_param_value
                ))

        ret_lines = "".join(param_line_ls)
        if len(param_line_ls) > 1:
            ret_lines = "\n" + ret_lines + "\n"

        return ret_lines

    def _generate_isp_param_default(self):
        self.logger.debug("generate isp param default")
        module_name = self._get_module_name()
        struct_dict = self._get_struct()


        struct_fun_dict = {}
        struct_fun_name_ls = []

        for struct_name, struct_val in struct_dict.items():
            # api is none, skip
            struct_api = self._get_struct_api(struct_name)

            if struct_api == "none":
                continue

            module_info_dict = construct_module_info(module_name, struct_name)

            members = self._get_attr_members(struct_name)

            struct_fun_lines = ""
            struct_fun_line_ls = []
            is_wdr_block = False
            for member in members.keys():
                member_line = ""
                d_range = self._get_attr_member_info(struct_name, member, P_RANGE)
                d_length = self._get_attr_member_info(struct_name, member, P_LENGTH)
                by_iso = self._get_attr_member_info(struct_name, member, P_BY_ISO)
                by_lv = self._get_attr_member_info(struct_name, member, P_BY_LV)
                m_val_ls = self._get_attr_member_info(struct_name, member, P_DEFAULT)
                d_type = self._get_attr_member_info(struct_name, member, P_TYPE)

                if d_type in struct_dict.keys():
                    # TODO: just deal the sdr value
                    init_block_ls = m_val_ls[0].split("\n")
                    new_init_block_ls = []
                    tab_num = 1
                    for i in range(len(init_block_ls)):
                        line = init_block_ls[i]
                        if "=" in line:
                            line_ls = line.split("=")
                            line = line_ls[0].strip() + " = " + line_ls[1].strip()

                        if "{" in line and "}" not in line:
                            line = "\t" * tab_num + line
                            tab_num += 1
                        elif "}" in line and "{" not in line:
                            tab_num -= 1
                            line = "\t" * tab_num + line
                        else:
                            line = "\t" * tab_num + line

                        new_line_val = cut_long_value(line)
                        if new_line_val != line:
                            new_line_ls = [("\t" * tab_num + line) for line in new_line_val.split()]
                            new_init_block_ls.extend(new_line_ls)
                        else:
                            new_init_block_ls.append(line)

                    lut_str = ""
                    lut_num, lut_define = d_length[0], d_length[1]
                    if lut_num > 1:
                        lut_str = f"[{lut_define}]"
                    member_line = ISP_PARAM_STRUCT_BLOCK.format(
                            struct_name = d_type,
                            lut_str = lut_str,
                            param_name = member,
                            init_block = "\n".join(new_init_block_ls),
                    )
                    # TODO: skip the ISP_MESH_SHADING_GAIN_LUT_S for large stack usage
                    # Pay attention to this if "LscGainLut" name changed
                    if member == "LscGainLut":
                        member_line = ""
                else:
                    member_line = ""
                    member_line_sdr = self._generate_isp_param_line(member, m_val_ls[0], d_length, by_iso, by_lv)
                    member_line_wdr = ""
                    if m_val_ls[1] is None:
                        member_line = member_line_sdr
                    else:
                        is_wdr_block = True
                        member_line_wdr = self._generate_isp_param_line(member, m_val_ls[1], d_length, by_iso, by_lv)
                        member_line = ISP_PARAM_SDR_WDR_BLOCK.format(
                                line_wdr = member_line_wdr,
                                line_sdr = member_line_sdr
                        )

                struct_fun_line_ls.append(member_line)

            if is_wdr_block:
                struct_fun_lines = ISP_PARAM_STRUCT_FUNC_WDR.format(
                        struct_name_title = module_info_dict[STRUCT_TITLE],
                        struct_name = struct_name,
                        union_struct_name = struct_name.strip("_S").lower(),
                        param_func_struct_body = "".join(struct_fun_line_ls),
                        isp_inner_set_func = module_info_dict[ISP_INNER_SET_FUNC]
                )

                struct_fun_name_ls.append(ISP_PARAM_LINE_CALL_FUNC_WDR.format(
                    isp_param_struct_func = f"set{module_info_dict[STRUCT_TITLE]}"
                ))
            else:
                struct_fun_lines = ISP_PARAM_STRUCT_FUNC.format(
                        struct_name_title = module_info_dict[STRUCT_TITLE],
                        struct_name = struct_name,
                        union_struct_name = struct_name.strip("_S").lower(),
                        param_func_struct_body = "".join(struct_fun_line_ls),
                        isp_inner_set_func = module_info_dict[ISP_INNER_SET_FUNC]
                )

                struct_fun_name_ls.append(ISP_PARAM_LINE_CALL_FUNC.format(
                    isp_param_struct_func = f"set{module_info_dict[STRUCT_TITLE]}"
                ))

            struct_fun_dict.update({struct_name: struct_fun_lines})

        # construct param func
        ret_lines = ""
        union_module_lines = ""

        for struct_name, struct_fun_lines in struct_fun_dict.items():
            ret_lines += struct_fun_lines + "\n"
            union_module_lines += "\t" + f"{struct_name} {struct_name.rstrip('_S').lower()};" + "\n"

        if is_wdr_block:
            ret_lines += ISP_PARAM_FUNC_WDR.format(
                    module_name_title = module_info_dict[MODULE_TITLE],
                    param_func_body = "".join(struct_fun_name_ls)
            )
        else:
            ret_lines += ISP_PARAM_FUNC.format(
                    module_name_title = module_info_dict[MODULE_TITLE],
                    param_func_body = "".join(struct_fun_name_ls)
            )

        ret_lines = self._new_line_strip(ret_lines, max_keep_new_line_num = 2)

        ret_lines = self.line_module_comment_begin + ret_lines + self.line_module_comment_end + "\n"

        if self.debug:
            save_path = os.path.join(self.save_dir, f"isp_param_default_{self._get_module_name()}.c")
            L_D.dump(ret_lines, save_path)

        return ret_lines, union_module_lines

    def _generate_isp_module_ctrl_param_line(self, struct_pointer, param_name, d_range, d_length, by_iso, by_lv):
        range_min = hex(d_range[0])
        range_max = hex(d_range[1])
        # range_min = str(d_range[0])
        # range_max = str(d_range[1])

        lut_num, lut_define = d_length[0], d_length[1]
        if lut_num == 1:
            if by_iso:
                member_line = ISP_MODULE_CTRL_VALID_LINE_1D_ISO.format(
                        struct_pointer = struct_pointer,
                        param_name = param_name,
                        range_min = range_min,
                        range_max = range_max
                )
            elif by_lv:
                member_line = ISP_MODULE_CTRL_VALID_LINE_1D_LV.format(
                        struct_pointer = struct_pointer,
                        param_name = param_name,
                        range_min = range_min,
                        range_max = range_max
                )
            else:
                member_line = ISP_MODULE_CTRL_VALID_LINE_CONST.format(
                        struct_pointer = struct_pointer,
                        param_name = param_name,
                        range_min = range_min,
                        range_max = range_max
                )
        else:
            if lut_define is not None:
                lut_num = lut_define
            if by_iso:
                member_line = ISP_MODULE_CTRL_VALID_LINE_2D_ISO.format(
                        struct_pointer = struct_pointer,
                        param_name = param_name,
                        lut = lut_num,
                        range_min = range_min,
                        range_max = range_max
                )
            elif by_lv:
                member_line = ISP_MODULE_CTRL_VALID_LINE_2D_LV.format(
                        struct_pointer = struct_pointer,
                        param_name = param_name,
                        lut = lut_num,
                        range_min = range_min,
                        range_max = range_max
                )
            else:
                member_line = ISP_MODULE_CTRL_VALID_LINE_1D_A.format(
                        struct_pointer = struct_pointer,
                        param_name = param_name,
                        lut = lut_num,
                        range_min = range_min,
                        range_max = range_max
                )

        return member_line

    def _generate_isp_module_ctrl_param(self):
        self.logger.debug("generate isp module ctrl param")
        module_name = self._get_module_name()
        module_name_lower = M_C_CFG_INS.get_module_name_alias(module_name)
        struct_dict = self._get_struct()

        struct_valid_ls = []
        struct_get_attr_ls = []
        struct_set_attr_ls = []

        for struct_name, struct_val in struct_dict.items():
            # api is none, skip
            struct_api = self._get_struct_api(struct_name)

            if struct_api == "none":
                continue

            module_info_dict = construct_module_info(module_name, struct_name)

            struct_pointer = f"p_{module_info_dict[STRUCT_BRIEF_LOWER]}_attr"
            struct_addr_pointer = f"p{struct_pointer}"

            struct_get_attr_ls.append(ISP_MODULE_CTRL_GET_ATTR.format(
                module_name = module_name_lower,
                struct_name = struct_name,
                struct_name_brief_lower = module_info_dict[STRUCT_BRIEF_LOWER],
                struct_addr_pointer = struct_addr_pointer,
                module_block_name = M_C_CFG_INS.get_module_block_id(module_name.upper()),
                module_shared_buffer_struct_instance = M_C_CFG_INS.get_struct_instance(struct_name)
            ))

            struct_set_attr_ls.append(ISP_MODULE_CTRL_SET_ATTR.format(
                module_name = module_name_lower,
                struct_name_brief_lower = module_info_dict[STRUCT_BRIEF_LOWER],
                struct_name = struct_name,
                module_block_name = M_C_CFG_INS.get_module_block_id(module_name.upper()),
                struct_pointer = struct_pointer,
                set_attr_post_hook = self._format_set_attr_post_hook(
                    M_C_CFG_INS.get_set_attr_post_hook(module_name.upper()))
            ))

            members = self._get_attr_members(struct_name)

            struct_valid_lines = ""
            struct_valid_line_ls = []
            for member in members.keys():
                d_range = self._get_attr_member_info(struct_name, member, P_RANGE)
                d_length = self._get_attr_member_info(struct_name, member, P_LENGTH)
                d_type = self._get_attr_member_info(struct_name, member, P_TYPE)
                by_iso = self._get_attr_member_info(struct_name, member, P_BY_ISO)
                by_lv = self._get_attr_member_info(struct_name, member, P_BY_LV)

                # get sub member name
                if d_type in struct_dict.keys():
                    member_sub_name_ls = self._get_member_struct_path(member, d_type)
                    # deal the lut
                    if d_length[0] > 1:
                        new_ls = []
                        for i in range(d_length[0]):
                            for ele in member_sub_name_ls:
                                ele_0 = ele[0]
                                ele_1 = ele[1]
                                ele_0 = ele_0.split(".", 1)[0] + f"[{i}]." + ele_0.split(".", 1)[-1]
                                new_ls.append([ele_0, ele_1])

                        member_sub_name_ls = new_ls

                    for member_sub_name, member_sub_type in member_sub_name_ls:
                        real_member = member_sub_name.split(".")[-1]
                        d_range = self._get_attr_member_info(member_sub_type, real_member, P_RANGE)
                        d_length = self._get_attr_member_info(member_sub_type, real_member, P_LENGTH)
                        d_type = self._get_attr_member_info(member_sub_type, real_member, P_TYPE)
                        by_iso = self._get_attr_member_info(member_sub_type, real_member, P_BY_ISO)
                        by_lv = self._get_attr_member_info(member_sub_type, real_member, P_BY_LV)

                        struct_valid_line_ls.append(self._generate_isp_module_ctrl_param_line(
                            struct_pointer, member_sub_name, d_range, d_length, by_iso, by_lv
                        ))
                else:
                    struct_valid_line_ls.append(self._generate_isp_module_ctrl_param_line(
                        struct_pointer, member, d_range, d_length, by_iso, by_lv
                    ))

            struct_valid_lines = ISP_MODULE_CTRL_VALID.format(
                    module_name = module_name_lower,
                    struct_name_brief_lower = module_info_dict[STRUCT_BRIEF_LOWER],
                    struct_name = struct_name,
                    struct_pointer = struct_pointer,
                    valid_body = "".join(struct_valid_line_ls),
            )

            struct_valid_ls.append(struct_valid_lines)

        # deal str
        ret_lines = ""
        # header
        ret_lines += ISP_MODULE_CTRL_INCLUDE
        # runtime
        ret_lines += ISP_MODULE_CTRL_GET_RUNTIME.format(
                module_name = module_name_lower,
                module_block_name = M_C_CFG_INS.get_module_block_id(module_name.upper())
        )
        # valid
        for struct_valid in struct_valid_ls:
            ret_lines += struct_valid
        # get attr
        for struct_get_attr in struct_get_attr_ls:
            ret_lines += struct_get_attr
        # set attr
        for struct_set_attr in struct_set_attr_ls:
            ret_lines += struct_set_attr

        if self.debug:
            save_path = os.path.join(self.save_dir, f"isp_{module_name_lower}_ctrl_param.c")
            L_D.dump(ret_lines, save_path)

        return ret_lines

    def run(self):
        layout_json = self._generate_layout()
        level_json = self._generate_level()
        isp_header_str = self._generate_isp_header()
        isp_param_str = self._generate_isp_param_default()
        isp_struct_str = self._generate_isp_struct()
        isp_module_ctrl_param_str = self._generate_isp_module_ctrl_param()

        ret_module_code_dict = {self._get_module_name(): {
                                    "layout_json": layout_json,
                                    "level_json": level_json,
                                    "isp_header": isp_header_str,
                                    "isp_param_default": isp_param_str,
                                    "isp_json_struct": isp_struct_str,
                                    "isp_module_ctrl_param": isp_module_ctrl_param_str
                                }}

        return ret_module_code_dict

if __name__ == "__main__":
    t_s = time.time()

    exclude_sheet = ['Note']

    excel_path = "module_param/isp_module_param_phobos3.xlsx"

    wb = load_workbook(excel_path, read_only=True, data_only=True)
    sheet_list = list(wb.sheetnames)
    wb.close()

    t_cost_parse = 0
    t_cost_gen_code = 0

    parser = ModuleParamParse(excel_path)

    for sheet in sheet_list:
        sheet = sheet.strip()
        if sheet in exclude_sheet or len(sheet) == 0:
            continue

        t_r = time.time()
        generator = CodeGenerator.code_gen_from_excel(parser, sheet, debug=1)
        t_cost_parse += (time.time() - t_r)
        t_r = time.time()
        generator.run()
        t_cost_gen_code += (time.time() - t_r)

    t_e = time.time()

    print(f"cost total time: {t_e - t_s:.3f} s")
    print(f"cost parse time: {t_cost_parse:.3f} s")
    print(f"cost gen code time: {t_cost_gen_code:.3f} s")

