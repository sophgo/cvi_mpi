#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import sys
import time
import os
import argparse
from jinja2 import Template
from openpyxl import load_workbook

from module_param_parse import ModuleParamParse

MODULE_API_TEST_HEAD_CODE = '''
// auto generate code, don't modify
// auto generate code, don't modify
// auto generate code, don't modify

#include <stdlib.h>
#include <unistd.h>
#include "api_test_main.h"

#define TEST_FAIL(fmt, arg...) printf("[ISP_TEST_FAIL] %s,%d: " fmt, __FUNCTION__, __LINE__, ##arg)

static long long rand_range(long long a, long long b)
{
	return rand() % (b - a + 1) + a;
}
'''

MODULE_API_TEST_NORMAL_MEMBER_TEMPLATE = '''
static int test_{{ module_name }}_{{ api.api }}_{{ member.member }}(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	{{ api.attribute }} attr;

	ret = CVI_ISP_Get{{ api.api }}(ViPipe, &attr);
	if (ret != CVI_SUCCESS) {
		TEST_FAIL("CVI_ISP_Get{{ api.api }} failed\\n");
		return ret;
	}
	{% set length_parts = member.length.split(',') -%}
	{% set array_size = length_parts[0] | int -%}
	{% set range_start_ch = member.range.strip()[0] -%}
	{% set check_is_enum_type = (not (range_start_ch.isdigit() or (range_start_ch == '-'))) -%}
	// check default value test
	{% if member.length != '1' -%}
	{{ member.type }} default_val[{{ array_size }}] = { {{ member.default }} };
	if (memcmp(default_val, attr.{{ member.member }}, sizeof({{ member.type }}) * {{ array_size }}) != 0) {
		TEST_FAIL("test default value failed\\n");
		return CVI_FAILURE;
	}
	{% else -%}
	if (attr.{{ member.member }} != {{ member.default }}) {
		TEST_FAIL("test default value: {{ member.default }} != %d\\n", (int)attr.{{ member.member }});
		return CVI_FAILURE;
	}
	{% endif -%}
	// set minimum value
	{% if not check_is_enum_type -%}
	{% if member.length != '1' -%}
	for (int i = 0; i < {{ array_size }}; ++i) {
		attr.{{ member.member }}[i] = {{ member.range.split(',')[0] }};
	}
	{% else -%}
	attr.{{ member.member }} = {{ member.range.split(',')[0] }};
	{% endif -%}
	{% else -%}
	attr.{{ member.member }} = {{ member.range.split('\\n')[0] }};
	{% endif -%}
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret != CVI_SUCCESS) {
		TEST_FAIL("test minimum value failed\\n");
		return ret;
	}
	vd_wait_with_retry_or_exit(ViPipe, "{{ module_name }}", "{{ member.member }}", "min");
	// set maximum value
	{% if not check_is_enum_type -%}
	{% if member.length != '1' -%}
	for (int i = 0; i < {{ array_size }}; ++i) {
		attr.{{ member.member }}[i] = {{ member.range.split(',')[1] }};
	}
	{% else -%}
	attr.{{ member.member }} = {{ member.range.split(',')[1] }};
	{% endif -%}
	{% else -%}
	attr.{{ member.member }} = {{ member.enum_max }};
	{% endif -%}
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret != CVI_SUCCESS) {
		TEST_FAIL("test maximum value failed\\n");
		return ret;
	}
	vd_wait_with_retry_or_exit(ViPipe, "{{ module_name }}", "{{ member.member }}", "max");
	{% if not check_is_enum_type -%}
	// set random value
	{% if member.length != '1' -%}
	for (int i = 0; i < {{ array_size }}; i++) {
		attr.{{ member.member }}[i] = rand_range({{ member.range.split(',')[0] }}, {{ member.range.split(',')[1] }});
	}
	{% else -%}
	attr.{{ member.member }} = rand_range({{ member.range.split(',')[0] }}, {{ member.range.split(',')[1] }});
	{% endif -%}
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret != CVI_SUCCESS) {
		TEST_FAIL("test random value failed\\n");
		return ret;
	}
	vd_wait_with_retry_or_exit(ViPipe, "{{ module_name }}", "{{ member.member }}", "random");
	{% endif -%}
	{% if abnormal_range -%}
	// set abnormal value test
	{% if member.length != '1' -%}
	for (int i = 0; i < {{ array_size }}; i++) {
		attr.{{ member.member }}[i] = rand_range({{ abnormal_range[0][0] }}, {{ abnormal_range[0][1] }});
	}
	{% else -%}
	attr.{{ member.member }} = rand_range({{ abnormal_range[0][0] }}, {{ abnormal_range[0][1] }});
	{% endif -%}
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret == CVI_SUCCESS) {
		TEST_FAIL("test abnormal value should fail\\n");
		return CVI_FAILURE;
	}
	{% endif -%}
	// restore default value
	{% if member.length != '1' -%}
	memcpy(attr.{{ member.member }}, default_val, sizeof({{ member.type }}) * {{ array_size }});
	{% else -%}
	attr.{{ member.member }} = {{ member.default }};
	{% endif -%}
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret != CVI_SUCCESS) {
		TEST_FAIL("restore default value failed\\n");
		return ret;
	}
	return CVI_SUCCESS;
}

static void __attribute__((constructor)) reg_test_{{ module_name }}_{{ api.api }}_{{ member.member }}(void)
{
	reg_api_test_fn(test_{{ module_name }}_{{ api.api }}_{{ member.member }});
}

'''
MODULE_API_TEST_MANUAL_MEMBER_TEMPLATE = '''
static int test_{{ module_name }}_{{ api.api }}_{{ member.member }}_manual(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	{{ api.attribute }} attr;

	ret = CVI_ISP_Get{{ api.api }}(ViPipe, &attr);
	if (ret != CVI_SUCCESS) {
		TEST_FAIL("CVI_ISP_Get{{ api.api }} failed\\n");
		return ret;
	}
	{% if member.length and member.length|string != '1' -%}
	{% set default_lines = member.default.split('\n') -%}
	{% set length_parts = member.length.split(',') -%}
	{% set array_size = length_parts[0] | int -%}
	{% set range_parts = member.range.split(',') -%}
	{% set min_val = range_parts[0] | int -%}
	{% set max_val = range_parts[1] | int -%}
	{% set range_start_ch = member.range.strip()[0] -%}
	{% set check_is_enum_type = (not (range_start_ch.isdigit() or (range_start_ch == '-'))) -%}
	// check default value test
	{% for i in range(array_size) -%}
	{% set default_val = default_lines[i].split(',')[0] | int -%}
	if (attr.stManual.{{ member.member }}[{{ i }}] != {{ default_val }}) {
		TEST_FAIL("test default value: {{ default_val }} != %d\\n", (int)attr.stManual.{{ member.member }}[{{ i }}]);
		return CVI_FAILURE;
	}
	{% endfor -%}
	// set minimum value
	{% for i in range(array_size) -%}
	attr.stManual.{{ member.member }}[{{ i }}] = {{ min_val }};
	{% endfor -%}
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret != CVI_SUCCESS) {
		TEST_FAIL("test minimum value failed\\n");
		return ret;
	}
	vd_wait_with_retry_or_exit(ViPipe, "{{ module_name }}", "{{ member.member }}", "min");
	// set maximum value
	{% for i in range(array_size) -%}
	attr.stManual.{{ member.member }}[{{ i }}] = {{ max_val }};
	{% endfor -%}
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret != CVI_SUCCESS) {
		TEST_FAIL("test maximum value failed\\n");
		return ret;
	}
	vd_wait_with_retry_or_exit(ViPipe, "{{ module_name }}", "{{ member.member }}", "max");
	// set random value
	{% for i in range(array_size) -%}
	attr.stManual.{{ member.member }}[{{ i }}] = rand_range({{ min_val }}, {{ max_val }});
	{% endfor -%}
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret != CVI_SUCCESS) {
		TEST_FAIL("test random value failed\\n");
		return ret;
	}
	vd_wait_with_retry_or_exit(ViPipe, "{{ module_name }}", "{{ member.member }}", "random");
	{% if abnormal_range -%}
	// set abnormal value test
	{% for i in range(array_size) -%}
	attr.stManual.{{ member.member }}[{{ i }}] = rand_range({{ abnormal_range[0][0] }}, {{ abnormal_range[0][1] }});
	{% endfor -%}
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret == CVI_SUCCESS) {
		TEST_FAIL("test abnormal value should fail\\n");
		return CVI_FAILURE;
	}
	{% endif -%}
	// restore default value
	{% for i in range(array_size) -%}
	{% set default_val = default_lines[i].split(',')[0] | int -%}
	attr.stManual.{{ member.member }}[{{ i }}] = {{ default_val }};
	{% endfor -%}
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret != CVI_SUCCESS) {
		TEST_FAIL("restore default value failed\\n");
		return ret;
	}
	{% else -%}
	// check default value test
	if (attr.stManual.{{ member.member }} != {{ member.default.split(',')[0] }}) {
		TEST_FAIL("test default value: {{ member.default.split(',')[0] }} != %d\\n", (int)attr.stManual.{{ member.member }});
		return CVI_FAILURE;
	}
	// set minimum value
	{% if not check_is_enum_type -%}
	attr.stManual.{{ member.member }} = {{ member.range.split(',')[0] }};
	{% else -%}
	attr.stManual.{{ member.member }} = {{ member.range.split('\\n')[0] }};
	{% endif -%}
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret != CVI_SUCCESS) {
		TEST_FAIL("test minimum value failed\\n");
		return ret;
	}
	vd_wait_with_retry_or_exit(ViPipe, "{{ module_name }}", "{{ member.member }}", "min");
	// set maximum value
	{% if not check_is_enum_type -%}
	attr.stManual.{{ member.member }} = {{ member.range.split(',')[1] }};
	{% else -%}
	attr.stManual.{{ member.member }} = {{ member.range.split('\\n')[-1] }};
	{% endif -%}
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret != CVI_SUCCESS) {
		TEST_FAIL("test maximum value failed\\n");
		return ret;
	}
	vd_wait_with_retry_or_exit(ViPipe, "{{ module_name }}", "{{ member.member }}", "max");
	{% if not check_is_enum_type -%}
	// set random value
	attr.stManual.{{ member.member }} = rand_range({{ member.range.split(',')[0] }}, {{ member.range.split(',')[1] }});
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret != CVI_SUCCESS) {
		TEST_FAIL("test random value failed\\n");
		return ret;
	}
	vd_wait_with_retry_or_exit(ViPipe, "{{ module_name }}", "{{ member.member }}", "random");
	{% endif -%}
	{% if abnormal_range -%}
	// set abnormal value test
	attr.stManual.{{ member.member }} = rand_range({{ abnormal_range[0][0] }}, {{ abnormal_range[0][1] }});
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret == CVI_SUCCESS) {
		TEST_FAIL("test abnormal value should fail\\n");
		return CVI_FAILURE;
	}
	{% endif -%}
	// restore default value
	attr.stManual.{{ member.member }} = {{ member.default.split(',')[0] }};
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret != CVI_SUCCESS) {
		TEST_FAIL("restore default value failed\\n");
		return ret;
	}
	{% endif -%}
	return CVI_SUCCESS;
}

static void __attribute__((constructor)) reg_test_{{ module_name }}_{{ api.api }}_{{ member.member }}_manual(void)
{
	reg_api_test_fn(test_{{ module_name }}_{{ api.api }}_{{ member.member }}_manual);
}

'''

MODULE_API_TEST_AUTO_MEMBER_TEMPLATE = '''
static int test_{{ module_name }}_{{ api.api }}_{{ member.member }}_auto(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	{{ api.attribute }} attr;

	ret = CVI_ISP_Get{{ api.api }}(ViPipe, &attr);
	if (ret != CVI_SUCCESS) {
		TEST_FAIL("CVI_ISP_Get{{ api.api }} failed\\n");
		return ret;
	}
	{% set auto_dim = 'ISP_AUTO_ISO_STRENGTH_NUM' if member.auto_attr == 'byISO' else ('ISP_AUTO_LV_NUM' if member.auto_attr == 'byLV' else 'ISP_AUTO_COLORTEMP_NUM') -%}
	{% set default_lines = member.default.split('\n') -%}
	{% set length_parts = member.length.split(',') -%}
	{% set array_size = length_parts[0] | int -%}
	{% set range_parts = member.range.split(',') -%}
	{% set min_val = range_parts[0] | int -%}
	{% set max_val = range_parts[1] | int -%}
	{% set is_2d_transposed = (member.length != '1' and (member.auto_attr == 'byISO' or member.auto_attr == 'byLV')) -%}
	// check default value test
	{% for i in range(array_size) -%}
	{% set default_val_str = default_lines[i][default_lines[i].find(',') + 1:] -%}
	{% if member.length != '1' -%}
	{{ member.type }} default_val_{{ i }}[{{ auto_dim }}] = { {{ default_val_str }} };
	{% if is_2d_transposed -%}
	for (int j = 0; j < {{ auto_dim }}; ++j) {
		if (attr.stAuto.{{ member.member }}[j][{{ i }}] != default_val_{{ i }}[j]) {
			TEST_FAIL("test default value failed\\n");
			return CVI_FAILURE;
		}
	}
	{% else -%}
	if (memcmp(default_val_{{ i }}, attr.stAuto.{{ member.member }}[{{ i }}], sizeof({{ member.type }}) * {{ auto_dim }}) != 0) {
		TEST_FAIL("test default value failed\\n");
		return CVI_FAILURE;
	}
	{% endif -%}
	{% else -%}
	{{ member.type }} default_val_{{ i }}[{{ auto_dim }}] = { {{ default_val_str }} };
	if (memcmp(default_val_{{ i }}, attr.stAuto.{{ member.member }}, sizeof({{ member.type }}) * {{ auto_dim }}) != 0) {
		TEST_FAIL("test default value failed\\n");
		return CVI_FAILURE;
	}
	{% endif -%}
	{% endfor -%}
	// set minimum value
	{% for i in range(array_size) -%}
	{% if member.length != '1' -%}
	{% if is_2d_transposed -%}
	for (int j = 0; j < {{ auto_dim }}; ++j) {
		attr.stAuto.{{ member.member }}[j][{{ i }}] = {{ min_val }};
	}
	{% else -%}
	for (int j = 0; j < {{ auto_dim }}; ++j) {
		attr.stAuto.{{ member.member }}[{{ i }}][j] = {{ min_val }};
	}
	{% endif -%}
	{% else -%}
	for (int j = 0; j < {{ auto_dim }}; ++j) {
		attr.stAuto.{{ member.member }}[j] = {{ min_val }};
	}
	{% endif -%}
	{% endfor -%}
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret != CVI_SUCCESS) {
		TEST_FAIL("test minimum value failed\\n");
		return ret;
	}
	vd_wait_with_retry_or_exit(ViPipe, "{{ module_name }}", "{{ member.member }}", "min");
	// set maximum value
	{% for i in range(array_size) -%}
	{% if member.length != '1' -%}
	{% if is_2d_transposed -%}
	for (int j = 0; j < {{ auto_dim }}; ++j) {
		attr.stAuto.{{ member.member }}[j][{{ i }}] = {{ max_val }};
	}
	{% else -%}
	for (int j = 0; j < {{ auto_dim }}; ++j) {
		attr.stAuto.{{ member.member }}[{{ i }}][j] = {{ max_val }};
	}
	{% endif -%}
	{% else -%}
	for (int j = 0; j < {{ auto_dim }}; ++j) {
		attr.stAuto.{{ member.member }}[j] = {{ max_val }};
	}
	{% endif -%}
	{% endfor -%}
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret != CVI_SUCCESS) {
		TEST_FAIL("test maximum value failed\\n");
		return ret;
	}
	vd_wait_with_retry_or_exit(ViPipe, "{{ module_name }}", "{{ member.member }}", "max");
	// set random value
	{% for i in range(array_size) -%}
	{% if member.length != '1' -%}
	{% if is_2d_transposed -%}
	for (int j = 0; j < {{ auto_dim }}; ++j) {
		attr.stAuto.{{ member.member }}[j][{{ i }}] = rand_range({{ min_val }}, {{ max_val }});
	}
	{% else -%}
	for (int j = 0; j < {{ auto_dim }}; ++j) {
		attr.stAuto.{{ member.member }}[{{ i }}][j] = rand_range({{ min_val }}, {{ max_val }});
	}
	{% endif -%}
	{% else -%}
	for (int j = 0; j < {{ auto_dim }}; ++j) {
		attr.stAuto.{{ member.member }}[j] = rand_range({{ min_val }}, {{ max_val }});
	}
	{% endif -%}
	{% endfor -%}
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret != CVI_SUCCESS) {
		TEST_FAIL("test random value failed\\n");
		return ret;
	}
	vd_wait_with_retry_or_exit(ViPipe, "{{ module_name }}", "{{ member.member }}", "random");
	{% if abnormal_range -%}
	// set abnormal value test
	{% for i in range(array_size) -%}
	{% if member.length != '1' -%}
	{% if is_2d_transposed -%}
	for (int j = 0; j < {{ auto_dim }}; ++j) {
		attr.stAuto.{{ member.member }}[j][{{ i }}] = rand_range({{ abnormal_range[0][0] }}, {{ abnormal_range[0][1] }});
	}
	{% else -%}
	for (int j = 0; j < {{ auto_dim }}; ++j) {
		attr.stAuto.{{ member.member }}[{{ i }}][j] = rand_range({{ abnormal_range[0][0] }}, {{ abnormal_range[0][1] }});
	}
	{% endif -%}
	{% else -%}
	for (int j = 0; j < {{ auto_dim }}; ++j) {
		attr.stAuto.{{ member.member }}[j] = rand_range({{ abnormal_range[0][0] }}, {{ abnormal_range[0][1] }});
	}
	{% endif -%}
	{% endfor -%}
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret == CVI_SUCCESS) {
		TEST_FAIL("test abnormal value should fail\\n");
		return CVI_FAILURE;
	}
	{% endif -%}
	// restore default value
	{% for i in range(array_size) -%}
	{% set default_val_str = default_lines[i][default_lines[i].find(',') + 1:] -%}
	{% if member.length != '1' -%}
	{{ member.type }} restore_val_{{ i }}[{{ auto_dim }}] = { {{ default_val_str }} };
	{% if is_2d_transposed -%}
	for (int j = 0; j < {{ auto_dim }}; ++j) {
		attr.stAuto.{{ member.member }}[j][{{ i }}] = restore_val_{{ i }}[j];
	}
	{% else -%}
	memcpy(attr.stAuto.{{ member.member }}[{{ i }}], restore_val_{{ i }}, sizeof({{ member.type }}) * {{ auto_dim }});
	{% endif -%}
	{% else -%}
	{{ member.type }} restore_val_{{ i }}[{{ auto_dim }}] = { {{ default_val_str }} };
	memcpy(attr.stAuto.{{ member.member }}, restore_val_{{ i }}, sizeof({{ member.type }}) * {{ auto_dim }});
	{% endif -%}
	{% endfor -%}
	ret = CVI_ISP_Set{{ api.api }}(ViPipe, &attr);
	if (ret != CVI_SUCCESS) {
		TEST_FAIL("restore default value failed\\n");
		return ret;
	}
	return CVI_SUCCESS;
}

static void __attribute__((constructor)) reg_test_{{ module_name }}_{{ api.api }}_{{ member.member }}_auto(void)
{
	reg_api_test_fn(test_{{ module_name }}_{{ api.api }}_{{ member.member }}_auto);
}

'''

class ModuleApiTestGenerator:
    def __init__(self, module_param):
        if not module_param or len(module_param) == 0:
            raise ValueError("模块参数数据为空")
        self.module_param = module_param
        self.member_extend_info = {}

    def __get_abnormal_range(self, member):
        rng = member.get('range', '')
        t = str(member.get('type', '')).strip()

        parts = rng.split(',')
        if len(parts) != 2:
            return []
        try:
            min_val = int(parts[0])
            max_val = int(parts[1])
        except ValueError:
            return []

        # 支持的类型边界
        type_bounds = {
            'CVI_U8':  (0, 255),
            'CVI_S8':  (-128, 127),
            'CVI_U16': (0, 65535),
            'CVI_S16': (-32768, 32767),
            'CVI_U32': (0, 4294967295),
            'CVI_S32': (-2147483648, 2147483647),
        }

        # 若类型不在支持列表，返回空
        if t not in type_bounds:
            return []

        type_min, type_max = type_bounds[t]

        # 规范化：若参数给的区间越界或顺序反了，做一次夹紧与排序
        if min_val > max_val:
            min_val, max_val = max_val, min_val
        min_val = max(min_val, type_min)
        max_val = min(max_val, type_max)

        abnormal_range = []

        if min_val > type_min:
            # 左侧异常区间：类型下界 到 (min_val - 1)
            abnormal_range.append((type_min, min_val - 1))
        elif max_val < type_max:
            # 右侧异常区间：(max_val + 1) 到 类型上界
            abnormal_range.append((max_val + 1, type_max))

        return abnormal_range

    def __generate_normal_member_test_code(self, module_name, api, member):
        template = Template(MODULE_API_TEST_NORMAL_MEMBER_TEMPLATE)
        abnormal_range = self.__get_abnormal_range(member)
        # The last enum entry may be a count sentinel (*_MAX / *_NUM), which is
        # not a selectable value; use the last real member as the max test.
        enum_members = [m.strip() for m in member.get("range", "").split("\n")]
        valid_enum_members = [m for m in enum_members
                              if not m.endswith(("_MAX", "_NUM"))]
        member = dict(member, enum_max=(valid_enum_members or enum_members)[-1])
        return template.render(
            module_name=module_name,
            api=api,
            member=member,
            abnormal_range=abnormal_range
        )

    def __generate_manual_member_test_code(self, module_name, api, member):
        template = Template(MODULE_API_TEST_MANUAL_MEMBER_TEMPLATE)
        abnormal_range = self.__get_abnormal_range(member)
        return template.render(
            module_name=module_name,
            api=api,
            member=member,
            abnormal_range=abnormal_range
        )
    def __generate_auto_member_test_code(self, module_name, api, member):
        try:
            template = Template(MODULE_API_TEST_AUTO_MEMBER_TEMPLATE)
            abnormal_range = self.__get_abnormal_range(member)
            return template.render(
                module_name=module_name,
                api=api,
                member=member,
                abnormal_range=abnormal_range
            )
        except Exception as e:
            print(f"Error generating auto member test code for {member.get('member', 'unknown')}: {e}")
            print(f"Member data: {member}")
            raise

    def generate_test_code(self):
        test_code = MODULE_API_TEST_HEAD_CODE
        module_info = self.module_param[0]
        for api in module_info['apis']:
            if api["api"] == "none":
                continue
            for member in api['member']:
                # skip the wdr member
                if member["default"][1] is not None:
                    continue
                else:
                    member["default"] = member["default"][0]

                if member["range"] == "none":
                    continue
                if str(member['auto_attr']).strip() == 'none':
                    test_code += self.__generate_normal_member_test_code(
                        module_info['module_name'],
                        api,
                        member
                    )
                else:
                    test_code += self.__generate_manual_member_test_code(
                        module_info['module_name'],
                        api,
                        member
                    )
                    test_code += self.__generate_auto_member_test_code(
                        module_info['module_name'],
                        api,
                        member
                    )
        return test_code

def _ensure_dir(path: str) -> None:
    os.makedirs(path, exist_ok=True)

def _get_sheet_names(xlsx_path: str):
    wb = load_workbook(xlsx_path, read_only=True, data_only=True)
    try:
        return list(wb.sheetnames)
    finally:
        wb.close()

EXCLUDED_MODULES = ['Note', 'BLC']

if __name__ == "__main__":
    t_s = time.time()
    # 参数解析
    ap = argparse.ArgumentParser(description='生成 ISP 模块 API 测试代码与 YAML 参数快照')
    ap.add_argument('--xlsx', default='module_param/isp_module_param_phobos3.xlsx',
                    help='模块参数 Excel 文件路径，默认 module_param/isp_module_param_phobos3.xlsx')
    ap.add_argument('--out-dir', default='../../../../../isp-tool-daemon/isp_test/api_test',
                    help='C 测试代码输出目录，默认 ../../../../../isp-tool-daemon/isp_test/api_test')
    ap.add_argument('--exclude', default='',
                    help='额外排除的表名，逗号分隔，例如: Note,Debug')
    args = ap.parse_args()

    # 统一基于脚本目录解析相对路径，增强可移植性
    script_dir = os.path.dirname(os.path.abspath(__file__))
    xlsx_path = args.xlsx if os.path.isabs(args.xlsx) else os.path.join(script_dir, args.xlsx)
    out_dir = args.out_dir if os.path.isabs(args.out_dir) else os.path.join(script_dir, args.out_dir)
    extra_excludes = [s.strip() for s in args.exclude.split(',') if s.strip()]
    excluded = set(EXCLUDED_MODULES) | set(extra_excludes)

    if not os.path.isfile(xlsx_path):
        print(f"[ERROR] xlsx 文件不存在: {xlsx_path}")
        sys.exit(1)

    try:
        # 将 YAML 输出目录设为 Excel 同目录
        parser = ModuleParamParse(xlsx_path)
    except Exception as e:
        print(f"[ERROR] YAML 全量导出失败: {e}")
        sys.exit(1)

    # 确保输出目录存在
    _ensure_dir(out_dir)

    # 遍历所有表并处理测试代码
    try:
        sheet_names = _get_sheet_names(xlsx_path)
    except Exception as e:
        print(f"[ERROR] 读取表名失败: {e}")
        sys.exit(1)

    for sheet in sheet_names:
        if sheet in excluded or not sheet.strip():
            continue

        try:
            result = parser.parse(sheet)
        except Exception as e:
            print(f"[WARN] 解析表 {sheet} 失败: {e}")
            continue

        # 生成 C 测试代码到目标目录
        try:
            generator = ModuleApiTestGenerator(result)
            test_code = generator.generate_test_code()
            c_out = os.path.join(out_dir, f"{sheet}_api_test.c")
            _ensure_dir(os.path.dirname(c_out))
            with open(c_out, 'w', encoding='utf-8') as f:
                f.write(test_code)
            print(f"[OK] 生成测试代码: {c_out}")
        except Exception as e:
            print(f"[WARN] 生成测试代码失败（{sheet}）: {e}")

    print("全部处理完成。")
    print(f"cost total time: {time.time() - t_s:.3f} s")
