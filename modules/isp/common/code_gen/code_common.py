import os
import logging
import json
import yaml
import uuid
from typing import Optional

M_MODULE = "MODULE"
M_DEFINES = "DEFINES"
M_API = "API"
M_ATTR_S = "_ATTR_S"

P_ENUM = "enum"
P_MEMBER = "member"
P_MEMBERS = "members"
P_API = "api"
P_TITLE = "title"
P_TYPE = "type"
P_RANGE = "range"
P_LENGTH = "length"
P_LUT = "lut"
P_BY_ISO = "byISO"
P_BY_LV = "byLV"
P_VALUE = "value"
P_DEFAULT = "default"
P_VALUE_AUTO = "value_auto"
P_AUTO_ATTR = "auto_attr"
P_LEVEL = "ui_level"

P_ISO_NUM = "ISP_AUTO_ISO_STRENGTH_NUM"
P_LV_NUM = "ISP_AUTO_LV_NUM"
P_ISO_NUM_V = 16
P_LV_NUM_V = 21

MODULE_TITLE = "module_title"
STRUCT_TITLE = "struct_title"
ISP_INNER_GET_FUNC = "isp_inner_get_func"
ISP_INNER_SET_FUNC = "isp_inner_set_func"
STRUCT_BRIEF_LOWER = "struct_brief_lower"
MODULE_LOWER= "module_lower"

K_MODULE_ORDER = "module_order"
K_MODULE_CFG = "module_cfg"
K_BLOCK_ID = "shared_block_id"
K_STRUCT_INSTANCE_MAP = "struct_instance_map"
K_SET_ATTR_POST_HOOK = "set_attr_post_hook"

class ClassLogger:

    @staticmethod
    def get_logger(class_name, log_file, log_dir = "logs"):
        logger_dir = log_dir
        if not os.path.exists(logger_dir):
            os.makedirs(logger_dir)
        logger_file_path = os.path.join(logger_dir, f"{log_file}_{class_name}.log")
        os.makedirs(logger_dir, exist_ok=True)

        instance_id = str(uuid.uuid4())[:8]
        logger_name = f"{class_name}_{instance_id}"

        logger = logging.getLogger(logger_name)

        logger.setLevel(logging.DEBUG)

        if logger.handlers:
            return logger

        formatter = logging.Formatter(
            f'%(asctime)s - {class_name}_{log_file} - %(levelname)s - %(message)s',
            datefmt='%Y-%m-%d %H:%M:%S'
        )

        file_handler = logging.FileHandler(logger_file_path,
                                           mode="w",
                                           encoding='utf-8')
        file_handler.setLevel(logging.DEBUG)
        file_handler.setFormatter(formatter)

        console_handler = logging.StreamHandler()
        console_handler.setLevel(logging.INFO)
        console_handler.setFormatter(formatter)

        logger.addHandler(file_handler)
        logger.addHandler(console_handler)

        return logger

class L_D:
    def __inti(self):
        pass

    @classmethod
    def load(cls, path):
        if not os.path.exists(path):
            print(f"Error: {path} does not exist.")
            return None

        with open(path, 'r', encoding='utf-8') as f:
            if path.endswith(".yaml") or path.endswith(".yml"):
                data = yaml.safe_load(f)
            elif path.endswith(".json"):
                data = json.load(f)
            else:
                data = f.read()

        return data

    @classmethod
    def dump(cls, data, path):
        with open(path, 'w', encoding='utf-8') as f:
            if path.endswith(".json"):
                json.dump(data, f, indent='\t', ensure_ascii=False)
            elif path.endswith(".yaml"):
                yaml.safe_dump(data, f, allow_unicode=True, sort_keys=False)
            else:
                f.write(data)

class M_C_CFG:
    def __init__(self, module_cfg_path, code_cfg_path):
        module_cfg_data = L_D.load(module_cfg_path)
        if module_cfg_data is None:
            print(f"Warning: M_C_CFG's module_cfg_data is None!")

        code_cfg_data = L_D.load(code_cfg_path)
        if code_cfg_data is None:
            print(f"ERROR: M_C_CFG's code_cfg is None, exit!")
            exit(1)

        self.module_cfg_data = module_cfg_data
        self.code_cfg_data = code_cfg_data

    def get_module_order(self):
        if K_MODULE_ORDER in self.module_cfg_data.keys():
            return self.module_cfg_data[K_MODULE_ORDER]
        else:
            return []

    def get_module_block_id(self, module_name):
        try:
            return self.module_cfg_data[K_MODULE_CFG][module_name]["shared_block_id"]
        except:
            return f"ISP_IQ_BLOCK_{module_name.upper()}"

    def get_module_name_alias(self, module_name):
        try:
            return self.module_cfg_data[K_MODULE_CFG][module_name]["alias_module_name"]
        except:
            return f"{module_name.lower()}"

    def get_module_rt(self):
        try:
            return self.module_cfg_data[K_MODULE_CFG][module_name]["rt"]
        except:
            return f"{module_name.lower()}_rt"

    def get_set_attr_post_hook(self, module_name):
        try:
            return self.module_cfg_data[K_MODULE_CFG][module_name][K_SET_ATTR_POST_HOOK]
        except:
            return ""

    def get_inner_get_set_fun_map(self):
        return {}

    def get_code_cfg(self):
        if "code_cfg" in self.code_cfg_data:
            return self.code_cfg_data["code_cfg"]
        else:
            return {}

    def get_struct_instance(self, struct_name):
        s_i_map = self.module_cfg_data[K_STRUCT_INSTANCE_MAP]
        if struct_name in s_i_map:
            return s_i_map[struct_name]
        else:
            struct_name_brief = struct_name.lower().replace("isp_", "").replace("_attr_s", "")
            struct_name_ls = [i.title() for i in struct_name_brief.split("_")]
            struct_name_brief = "".join(struct_name_ls).upper()
            return "st" + struct_name_brief + "Attr"

M_C_CFG_INS = M_C_CFG("cfg/module_cfg.yaml", "cfg/code_cfg.yaml")

def get_param_value(d_length, lut_num, by_iso, by_lv, value):
    ret_param_value = None
    tmp_ls = []

    if (by_iso or by_lv) and lut_num > 1:
        tmp_ls = [i.strip() for i in value.split("\n")]
        ret_param_value = tmp_ls
    else:
        ret_param_value = value

    return ret_param_value

def get_man_auto_struct_name(struct_name):
    struct_name_pre = struct_name.replace("ATTR_S", "")
    struct_man_name = struct_name_pre + "MANUAL_ATTR_S"
    struct_auto_name = struct_name_pre + "AUTO_ATTR_S"

    return struct_man_name, struct_auto_name

def construct_module_info(module_name, struct_name):
    #module_name = module_name.lower()
    module_name = M_C_CFG_INS.get_module_name_alias(module_name)
    struct_name_brief = struct_name.lower().replace("isp_", "").replace("_attr_s", "")

    struct_name_ls = [i.title() for i in struct_name_brief.split("_")]
    struct_name_title = "".join(struct_name_ls)
    module_name_title = module_name.title()

    inner_get_set_fun_map = M_C_CFG_INS.get_inner_get_set_fun_map()

    if module_name in inner_get_set_fun_map:
        inner_get_func, inner_set_func = inner_get_set_map[module_name]
    else:
        template = "isp_{module_name}_ctrl_{op_type}_{struct_name_brief}_attr"

        inner_get_func = template.format(
                module_name = module_name.lower(),
                struct_name_brief = struct_name_brief,
                op_type = "get"
        )

        inner_set_func = template.format(
                module_name = module_name.lower(),
                struct_name_brief = struct_name_brief,
                op_type = "set"
        )

    ret_dict = {
            "module_title": module_name_title,
            "struct_title": struct_name_title,
            "isp_inner_get_func": inner_get_func,
            "isp_inner_set_func": inner_set_func,
            "module_lower": module_name.lower(),
            "struct_brief_lower": struct_name_brief.lower()
    }

    return ret_dict

def cut_long_value(param_value):
    line_max_ch_num = 120
    comma_cnt = param_value.count(",")
    total_ch_num = len(param_value)
    av_line_ch = int(total_ch_num // line_max_ch_num)
    av_line_comma_num = int(comma_cnt / (av_line_ch + 1))

    line_val_num = (av_line_comma_num >> 4 << 4)

    if line_val_num < 1:
        line_val_num = 1

    new_param_value = param_value
    if total_ch_num > line_max_ch_num and line_val_num > 1:
        cnt = 0
        new_param_value = "\n\t\t"
        for ch in param_value:
            new_param_value += ch
            if ch == ",":
                cnt += 1
                if cnt % line_val_num == 0:
                    new_param_value += "\n\t\t"

    return new_param_value

def get_define_value(define_dict, define_name):

    define_value = None

    while define_name in define_dict.keys():
            define_value = define_dict[define_name]
            if type(define_value) == int:
                break
            new_define_name = ""
            for ch in define_value:
                if ch not in [" ", "\t", "\n", "(", ")"]:
                    new_define_name += ch
            if new_define_name.isnumeric():
                define_value = int(new_define_name)
                break
            else:
                define_name = new_define_name

    return define_value

