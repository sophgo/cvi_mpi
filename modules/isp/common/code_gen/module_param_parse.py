#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import json
import os
import openpyxl
import yaml

type_range = {
    'CVI_BOOL':  (0, 1),
    'CVI_U8':  (0, 255),
    'CVI_S8':  (-128, 127),
    'CVI_U16': (0, 65535),
    'CVI_S16': (-32768, 32767),
    'CVI_U32': (0, 4294967295),
    'CVI_S32': (-2147483648, 2147483647),
}

AUTO_LV_NUM = 21
AUTO_ISO_NUM = 16

class ModuleParamParse:
    """Excel模块参数解析器"""

    COLUMN_MODULE_NAME = 'module_name'
    COLUMN_MODULE_DESCRIBE = 'module_describe'
    COLUMN_MODULE_APIS = 'apis'
    COLUMN_MODULE_API = 'api'
    COLUMN_MODULE_API_NOTE = 'api_note'
    COLUMN_MODULE_API_ATTR = 'attribute'
    COLUMN_MODULE_API_ATTR_DESCRIBE = 'attribute_describe'
    COLUMN_MODULE_API_ATTR_NOTE = 'attribute_note'
    COLUMN_MODULE_API_ATTR_MEMBER = 'member'
    COLUMN_MODULE_API_ATTR_MEMBER_TYPE = 'type'
    COLUMN_MODULE_API_ATTR_MEMBER_RANGE = 'range'
    COLUMN_MODULE_API_ATTR_MEMBER_LENGTH = 'length'
    COLUMN_MODULE_API_ATTR_MEMBER_AUTO_ATTR = 'auto_attr'
    COLUMN_MODULE_API_ATTR_MEMBER_DEFAULT = 'default'
    COLUMN_MODULE_API_ATTR_MEMBER_UI_LEVEL = 'ui_level'
    COLUMN_MODULE_API_ATTR_MEMBER_IS_KEY_PARAM = 'is_key_param'
    COLUMN_MODULE_API_ATTR_MEMBER_REG_NAME = 'reg_name'
    COLUMN_MODULE_API_ATTR_MEMBER_DESCRIBE = 'describe'

    # 有效的auto_attr值
    VALID_AUTO_ATTRS = ['none', 'byISO', 'byLV', 'byCT']

    def __init__(self, file_path):
        self.file_path = file_path
        self.workbook = openpyxl.load_workbook(file_path)

    @staticmethod
    def _escape_newlines(obj):
        """递归将字符串中的真实换行替换为字面量 \\n。

        说明：Excel 单元格中可能包含多行文本，转成 YAML 时保持为单行以避免缩进/块标量歧义。
        """
        if isinstance(obj, str):
            return obj.replace('\n', '\\n')
        if isinstance(obj, list):
            return [ModuleParamParse._escape_newlines(i) for i in obj]
        if isinstance(obj, dict):
            # 同时处理字符串类型的键
            return {
                (ModuleParamParse._escape_newlines(k) if isinstance(k, str) else k):
                ModuleParamParse._escape_newlines(v)
                for k, v in obj.items()
            }
        return obj

    @staticmethod
    def _ensure_dir(path: str) -> None:
        if not path:
            return
        os.makedirs(path, exist_ok=True)

    def get_merged_cell_value(self, ws, cell):
        # 若单元格在合并区域，返回合并区域左上角的值
        for merged_range in ws.merged_cells.ranges:
            if cell.coordinate in merged_range:
                value = ws.cell(merged_range.min_row, merged_range.min_col).value
                # 确保返回字符串类型，空值返回字符串"None"
                return str(value) if value is not None else 'None'
        # 确保返回字符串类型，空值返回字符串"None"
        value = cell.value
        return str(value) if value is not None else 'None'

    def _validate_type_range(self, attribute, sheet_name, headers, row_num):
        pass

    def _validate_module_name(self, module, sheet_name, headers, row_num):
        if (module == "") or (module.lower() == "none") or (" " in module):
            attr_col_index = headers.index(self.COLUMN_MODULE_NAME) + 1  # Excel 列从1开始
            attr_col_letter = openpyxl.utils.get_column_letter(attr_col_index)

            error_msg = (
                f"错误: moudule_name 名称必须以 '不能为空并且字符之间不能有空格' 结尾\n"
                f"文件: {self.file_path}\n"
                f"工作表: {sheet_name}\n"
                f"位置: {attr_col_letter}{row_num}\n"
                f"当前值: '{attribute}'\n"
                f"建议修改为: 形如'BNR' 或类似格式"
            )
            raise ValueError(error_msg)

    def _validate_attribute_name(self, attribute, sheet_name, headers, row_num):
        """
        验证 attribute 名称是否以 '_ATTR_S' 结尾

        Args:
            attribute: 待验证的属性名称
            sheet_name: 工作表名称
            headers: 表头列表
            row_num: 当前行号

        Raises:
            ValueError: 当属性名称不符合规范时抛出异常
        """
        # 由于现在都是字符串，需要检查非空和非"None"字符串
        if attribute and attribute != "None" and not attribute.endswith("_ATTR_S"):
            # 找到 attribute 列的列号
            attr_col_index = headers.index(self.COLUMN_MODULE_API_ATTR) + 1  # Excel 列从1开始
            attr_col_letter = openpyxl.utils.get_column_letter(attr_col_index)

            error_msg = (
                f"错误: attribute 名称必须以 '_ATTR_S' 结尾\n"
                f"文件: {self.file_path}\n"
                f"工作表: {sheet_name}\n"
                f"位置: {attr_col_letter}{row_num}\n"
                f"当前值: '{attribute}'\n"
                f"期望格式: 以 '_ATTR_S' 结尾的字符串\n"
                f"建议修改为: '{attribute}_ATTR_S' 或类似格式"
            )
            raise ValueError(error_msg)

    def _validate_auto_attr(self, auto_attr, sheet_name, headers, row_num):
        """
        验证 auto_attr 的值是否为有效值

        Args:
            auto_attr: 待验证的auto_attr值
            sheet_name: 工作表名称
            headers: 表头列表
            row_num: 当前行号

        Raises:
            ValueError: 当auto_attr值不符合规范时抛出异常
        """
        # 由于现在都是字符串，需要检查非"None"字符串
        if auto_attr and auto_attr != "None" and auto_attr not in self.VALID_AUTO_ATTRS:
            # 找到 auto_attr 列的列号
            auto_attr_col_index = headers.index(self.COLUMN_MODULE_API_ATTR_MEMBER_AUTO_ATTR) + 1  # Excel 列从1开始
            auto_attr_col_letter = openpyxl.utils.get_column_letter(auto_attr_col_index)

            error_msg = (
                f"错误: auto_attr 值必须是有效的选项之一\n"
                f"文件: {self.file_path}\n"
                f"工作表: {sheet_name}\n"
                f"位置: {auto_attr_col_letter}{row_num}\n"
                f"当前值: '{auto_attr}'\n"
                f"有效选项: {', '.join(self.VALID_AUTO_ATTRS)}\n"
                f"建议: 请将值修改为 {' 或 '.join(self.VALID_AUTO_ATTRS)} 中的一个"
            )
            raise ValueError(error_msg)

    def _validate_range(self, d_range, d_type, sheet_name, headers, row_num):
        error_msg = ""
        is_ret_error = False

        if d_range == "None" or d_range == "":
            error_msg = "错误: range 值不能为空\n"
            is_ret_erro = True

        if d_type in type_range:
            r_min, r_max = type_range[d_type]

            d_range_ls = [i.strip() for i in d_range.split(",")]
            if len(d_range_ls) != 2:
                error_msg = f"错误：range 值：必须为包含最小最大值，使用逗号分隔开来！"
                is_ret_error = True
            else:
                d_range_min, d_range_max = d_range_ls[0], d_range_ls[1]
                if not d_range_min.strip("- ").isnumeric() or not d_range_max.isnumeric():
                    error_msg = f"错误：range 值：必须为数值！"
                    is_ret_error = True
                else:
                    if int(d_range_min) < r_min or int(d_range_max) > r_max:
                        error_msg = f"错误：range 值：必须在[{r_min},{r_max}]范围！"
                        is_ret_error = True

        if is_ret_error:
            col_index = headers.index(self.COLUMN_MODULE_API_ATTR_MEMBER_DEFAULT) + 1  # Excel 列从1开始
            col_letter = openpyxl.utils.get_column_letter(col_index)
            error_msg = (
                f"{error_msg}\n"
                f"文件: {self.file_path}\n"
                f"工作表: {sheet_name}\n"
                f"位置: {col_letter}{row_num}\n"
                f"当前值: {d_range!r}\n"
                f"建议: 请填写该成员的默认值，且与其类型匹配"
            )
            raise ValueError(error_msg)


    def _validate_length(self, d_length, sheet_name, headers, row_num):
        error_msg = ""
        is_ret_error = False

        if d_length == "None" or d_length == "":
            error_msg = "错误: length 值不能为空\n"
            is_ret_erro = True

        length_ls = d_length.split(",")

        if not length_ls[0].isnumeric():
            error_msg = f"错误：lenght 值：{length_ls[0]}应该为数值!"
            is_ret_error = True

        if len(length_ls) > 1 and not length_ls[1].isupper():
            error_msg = f"错误：lenght值逗号后面的为define的长度，应该用大写!"
            is_ret_error = True

        if int(length_ls[0]) < 1:
            error_msg = f"错误：lenght 值：{length_ls[0]}应该大于0!"
            is_ret_error = True

        if is_ret_error:
            col_index = headers.index(self.COLUMN_MODULE_API_ATTR_MEMBER_DEFAULT) + 1  # Excel 列从1开始
            col_letter = openpyxl.utils.get_column_letter(col_index)
            error_msg = (
                f"{error_msg}\n"
                f"文件: {self.file_path}\n"
                f"工作表: {sheet_name}\n"
                f"位置: {col_letter}{row_num}\n"
                f"当前值: {d_length!r}\n"
                f"建议: 请填写该成员的默认值，且与其类型匹配"
            )
            raise ValueError(error_msg)


    def _validate_default(self, default_value, d_type, d_range, d_length, d_auto_attr,
                          sheet_name, headers, row_num):
        if default_value == "none":
            return
        # case struct member
        if d_range == "none":
            return

        error_msg = ""
        is_ret_error = False

        if default_value == "None" or default_value == "":
            error_msg = "错误: default 值不能为空\n"
            is_ret_erro = True

        default_value_line_ls = default_value.split("\n")
        if "," in d_length:
            d_length = d_length.split(",")[0]

        if d_auto_attr == "byISO" or d_auto_attr == "byLV":
            default_value_row = int(d_length)
            default_value_col = (AUTO_ISO_NUM if d_auto_attr == "byISO" else AUTO_LV_NUM) + 1
        else:
            default_value_row = 1
            default_value_col = int(d_length)

        if len(default_value_line_ls) != default_value_row:
            error_msg = f"错误：default 值的行数({len(default_value_line_ls)})和需要的行数({default_value_row})不匹配!"\
                        f"注意删除多余的空行和补上缺少的行！"
            is_ret_error = True
        else:
            for idx, default_value_line in enumerate(default_value_line_ls):
                default_value_line = default_value_line.strip(" ,")
                col_val_cnt = default_value_line.count(",") + 1
                if col_val_cnt != default_value_col:
                    error_msg = f"错误：default 值第{idx+1}行的元素个数不对，实际为{col_val_cnt}个，需要{default_value_col}个，并且需要使用逗号分隔开来!"
                    is_ret_error = True
                    break
        # check value
        if d_type in type_range:
            d_range_min, d_range_max = [int(i) for i in d_range.split(",")]
            new_default_value = default_value.replace(",", " ")
            new_default_value = new_default_value.replace("\n", " ")
            new_default_value_ls = [int(i) for i in new_default_value.split()]

            error_value = ""
            for value in new_default_value_ls:
                if value < d_range_min or value > d_range_max:
                    error_value += f"{value}, "

            if error_value != "":
                error_value = error_value.strip(", ")
                error_msg = f"错误：default 值: {error_value}不在[{d_range_min},{d_range_max}]范围内!"
                is_ret_error = True

        if is_ret_error:
            col_index = headers.index(self.COLUMN_MODULE_API_ATTR_MEMBER_DEFAULT) + 1  # Excel 列从1开始
            col_letter = openpyxl.utils.get_column_letter(col_index)
            error_msg = (
                f"{error_msg}\n"
                f"文件: {self.file_path}\n"
                f"工作表: {sheet_name}\n"
                f"位置: {col_letter}{row_num}\n"
                f"当前值: {default_value!r}\n"
                f"建议: 请填写该成员的默认值，且与其类型匹配"
            )
            raise ValueError(error_msg)

    def _validate_ui_level(self, d_ui_level, sheet_name, headers, row_num):
        error_msg = ""
        is_ret_error = False

        if d_ui_level == "None" or d_ui_level == "":
            error_msg = "错误: ui level 值不能为空\n"
            is_ret_erro = True

        if not d_ui_level.isnumeric():
            error_msg = "错误: ui level 的取值需要限制在0,1,2\n"
            is_ret_erro = True
        else:
            int_ui_level = int(d_ui_level)
            if int_ui_level > 2 or int_ui_level < 0:
                error_msg = "错误: ui level 的取值需要限制在0,1,2\n"
                is_ret_erro = True

        if is_ret_error:
            col_index = headers.index(self.COLUMN_MODULE_API_ATTR_MEMBER_DEFAULT) + 1  # Excel 列从1开始
            col_letter = openpyxl.utils.get_column_letter(col_index)
            error_msg = (
                f"{error_msg}\n"
                f"文件: {self.file_path}\n"
                f"工作表: {sheet_name}\n"
                f"位置: {col_letter}{row_num}\n"
                f"当前值: {d_ui_level!r}\n"
                f"建议: 请填写该成员的默认值，且与其类型匹配"
            )
            raise ValueError(error_msg)


    def parse(self, sheet_name): # module name
        if sheet_name not in self.workbook.sheetnames:
            raise ValueError(f"Sheet '{sheet_name}' does not exist in the workbook.")

        ws = self.workbook[sheet_name]
        result = []

        # 读取表头
        headers = [str(cell.value) if cell.value is not None else 'None' for cell in next(ws.iter_rows(min_row=1, max_row=1))]
        last_module = None
        last_attribute = None
        module_dict = None
        api_dict = None

        row_num = 1  # 用于跟踪行号
        for row in ws.iter_rows(min_row=2):
            row_num += 1
            row_data = {headers[i]: self.get_merged_cell_value(ws, row[i]) for i in range(len(headers))}

            module = row_data[self.COLUMN_MODULE_NAME].strip()
            describe = row_data[self.COLUMN_MODULE_DESCRIBE].strip()
            api = row_data[self.COLUMN_MODULE_API].strip()
            api_note = row_data[self.COLUMN_MODULE_API_NOTE].strip()
            attribute = row_data[self.COLUMN_MODULE_API_ATTR].strip()
            attribute_describe = row_data[self.COLUMN_MODULE_API_ATTR_DESCRIBE].strip()
            attribute_note = row_data[self.COLUMN_MODULE_API_ATTR_NOTE].strip()

            if module == "None":
                break

            # 新模块
            if module and module != "None" and (module != last_module):
                self._validate_module_name(module, sheet_name, headers, row_num)
                module_dict = {
                    'module_name': module,
                    'module_describe': describe,
                    'apis': []
                }
                result.append(module_dict)
                last_module = module
                last_attribute = None

            # 新api, use attribute to differentiate
            if attribute and attribute != "None" and (attribute != last_attribute):
                # just validate when api not none
                if api != "none":
                    self._validate_attribute_name(attribute, sheet_name, headers, row_num)
                api_dict = {
                    'api': api,
                    'api_note': api_note,
                    'attribute': attribute,
                    'attribute_describe': attribute_describe,
                    'attribute_note': attribute_note,
                    'member': []
                }
                module_dict['apis'].append(api_dict)
                last_attribute = attribute

            auto_attr_value = row_data[self.COLUMN_MODULE_API_ATTR_MEMBER_AUTO_ATTR]
            self._validate_auto_attr(auto_attr_value, sheet_name, headers, row_num)
            # 每一行是一个member
            default_value = row_data[self.COLUMN_MODULE_API_ATTR_MEMBER_DEFAULT]

            if "*" in default_value:
                new_default_line = []
                for default_line in default_value.split("\n"):
                    d_v_ls = default_line.split(",")
                    for i, d_v in enumerate(d_v_ls):
                        if "*" not in d_v:
                            continue
                        v_v, v_n = d_v.strip().split("*")
                        v_v = v_v.strip()
                        v_n = v_n.strip()
                        new_d_v = ",".join([v_v] * int(v_n))
                        d_v_ls[i] = new_d_v
                    new_line = ",".join(d_v_ls)
                    new_default_line.append(new_line)
                default_value = "\n".join(new_default_line)

            # wdr case for default value: [sdr_value, wdr_value]
            default_value_ls = [i.strip() for i in default_value.split("wdr:")]
            if len(default_value_ls) > 1:
                default_value_ls = default_value_ls[:2]
            else:
                default_value_ls.append(None)

            d_length = row_data[self.COLUMN_MODULE_API_ATTR_MEMBER_LENGTH]
            d_range = row_data[self.COLUMN_MODULE_API_ATTR_MEMBER_RANGE]
            d_type = row_data[self.COLUMN_MODULE_API_ATTR_MEMBER_TYPE]
            d_ui_level = row_data[self.COLUMN_MODULE_API_ATTR_MEMBER_UI_LEVEL]

            self._validate_range(d_range, d_type, sheet_name, headers, row_num)
            self._validate_length(d_length, sheet_name, headers, row_num)
            self._validate_ui_level(d_ui_level, sheet_name, headers, row_num)

            if api != "none":
                # api is none, all default value is none
                for dft_val in default_value_ls:
                    if dft_val is None:
                        continue
                    self._validate_default(dft_val, d_type, d_range, d_length, auto_attr_value,
                                           sheet_name, headers, row_num)

            member = {
                'member': row_data[self.COLUMN_MODULE_API_ATTR_MEMBER],
                'type': d_type,
                'range': d_range,
                'length': d_length,
                'auto_attr': auto_attr_value,
                'default': default_value_ls, # PAY ATTENTION: [sdr_value, wdr_value]
                'ui_level': d_ui_level,
                'is_key_param': row_data[self.COLUMN_MODULE_API_ATTR_MEMBER_IS_KEY_PARAM],
                'reg_name': row_data[self.COLUMN_MODULE_API_ATTR_MEMBER_REG_NAME],
                'describe': row_data[self.COLUMN_MODULE_API_ATTR_MEMBER_DESCRIBE]
            }
            if api_dict:
                api_dict['member'].append(member)

        return result

    def dump_yaml(self, out_dir: str) -> None:
        """将当前工作簿的所有表格分别导出为 YAML 文件。

        参数:
            out_dir: YAML 文件保存目录。函数会在该目录下生成 <sheet_name>.yaml。
        """
        DUMP_YAML_EXCLUDED_MODULES = ['Note']
        self._ensure_dir(out_dir)
        for sheet in self.workbook.sheetnames:
            if sheet in DUMP_YAML_EXCLUDED_MODULES or not str(sheet).strip():
                continue
            try:
                data = self.parse(sheet)
            except Exception as e:
                # 保持健壮性，单张失败不影响其他表
                print(f"[WARN] 解析表 {sheet} 失败: {e}")
                continue

            processed = self._escape_newlines(data)
            out_path = os.path.join(out_dir, f"{sheet}.yaml")
            self._ensure_dir(os.path.dirname(out_path))
            with open(out_path, 'w', encoding='utf-8') as f:
                yaml.safe_dump(processed, f, allow_unicode=True, sort_keys=False)
                print(f"[OK] dump yaml: {out_path}")

if __name__ == "__main__":
    xlsx_path = "module_param/isp_module_param_phobos3.xlsx"
    yaml_dir = os.path.dirname(xlsx_path)

    parser = ModuleParamParse(xlsx_path)
    parser.dump_yaml(yaml_dir)
