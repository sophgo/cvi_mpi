#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import os
import time
import sys
import argparse
import json
from pathlib import Path

from module_param_parse import ModuleParamParse
from module_rst_template import ModuleRstTemplate

# 模块名称到输出文件名的映射
MODULE_OUTPUT_MAPPING = {
    'BLC': '7_BlackLevel.rst',
    'DPC': '8_DPC.rst',
    'LSC': '9_LSC.rst',
    'RLSC': '10_RLSC.rst',
    'CCM': '11_CCM.rst',
    'BNR': '12_BNR.rst',
    'CNR': '13_CNR.rst',
    'TNR': '14_TNR.rst',
    'CROSSTALK': '15_Crosstalk.rst',
    'DEMOSAIC': '16_Demosaic.rst',
    'SHARPEN': '17_Sharpen.rst',
    'PRESHARPEN': '18_PreSharpen.rst',
    'RGBGAMMA': '19_RGB_Gamma.rst',
    'DCI': '20_DCI.rst',
    'LDCI': '21_LDCI.rst',
    'DRC': '24_DRC.rst',
    'MONO': '25_Mono.rst',
    'YCONTRAST': '26_YCONTRAST.rst',
    'CA': '27_CA.rst',
    'CA2': '28_CA2.rst',
    'CSC': '29_CSC.rst',
    'VC': '30_VC.rst',
    'CCTRL': '31_CCTRL.rst',
    'CADJ': '32_CADJ.rst',
}

EXCLUDED_MODULES = ['Note']

def generate_rst_for_module(excel_file, module_name, output_dir):
    """为指定模块生成RST文件"""
    try:
        # 检查模块是否在排除列表中
        if module_name in EXCLUDED_MODULES:
            print(f"跳过模块: {module_name} (在排除列表中)")
            return True

        print(f"正在处理模块: {module_name}")

        # 解析Excel文件
        parser = ModuleParamParse(excel_file)
        result = parser.parse(module_name)

        if not result:
            print(f"警告: 模块 '{module_name}' 没有找到数据")
            return False

        # 生成RST内容
        template = ModuleRstTemplate(result)
        rst_content = template.render()

        # 确定输出文件名
        if module_name in MODULE_OUTPUT_MAPPING:
            output_filename = MODULE_OUTPUT_MAPPING[module_name]
        else:
            output_filename = f"{module_name}.rst"

        # 生成完整的输出路径
        output_path = os.path.join(output_dir, output_filename)

        # 写入文件
        with open(output_path, "w", encoding="utf-8") as f:
            f.write(rst_content)

        print(f"成功生成文件: {output_path}")
        return True

    except Exception as e:
        print(f"错误: 处理模块 '{module_name}' 时出现异常: {str(e)}")
        return False


def get_module_sort_key(module_name):
    """获取模块的排序键，按输出文件名的数字前缀排序"""
    if module_name in MODULE_OUTPUT_MAPPING:
        output_filename = MODULE_OUTPUT_MAPPING[module_name]
        # 提取文件名开头的数字前缀作为排序键
        prefix = output_filename.split('_')[0]
        return int(prefix)
    # 未在映射中的模块排在最后
    return 9999


def get_available_modules(excel_file):
    """获取Excel文件中所有可用的工作表（模块），按输出文件数字前缀排序"""
    try:
        parser = ModuleParamParse(excel_file)
        all_sheets = parser.workbook.sheetnames
        # 过滤掉排除的模块
        filtered_sheets = [sheet for sheet in all_sheets if sheet not in EXCLUDED_MODULES]
        # 按输出文件名的数字前缀排序
        filtered_sheets.sort(key=get_module_sort_key)
        return filtered_sheets
    except Exception as e:
        print(f"错误: 无法读取Excel文件 '{excel_file}': {str(e)}")
        return []


def gen_module_rst_main():
    parser = argparse.ArgumentParser(
        description='从Excel文件生成ISP模块的RST文档',
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
示例用法:
  %(prog)s                                    # 生成所有模块的RST文件（使用默认Excel文件）
  %(prog)s -m BlackLevel                      # 只生成BlackLevel模块的RST文件
  %(prog)s -i custom.xlsx                     # 使用指定的Excel文件生成所有模块
  %(prog)s -i custom.xlsx -m TNR -o ./output  # 使用指定Excel文件生成TNR模块到指定目录
        """
    )

    parser.add_argument(
        '-i', '--input',
        default='module_param/isp_module_param_phobos3.xlsx',
        help='输入的Excel文件路径 (默认: isp_module_param_phobos3.xlsx)'
    )

    parser.add_argument(
        '-m', '--module',
        help='指定要生成的模块名称，如果不指定则生成所有模块'
    )

    parser.add_argument(
        '-o', '--output',
        default='./rst_tmp',
        help='输出目录路径 (默认: 当前目录)'
    )

    parser.add_argument(
        '-l', '--list',
        action='store_true',
        help='列出Excel文件中所有可用的模块'
    )

    parser.add_argument(
        '-v', '--verbose',
        action='store_true',
        help='显示详细信息'
    )

    args = parser.parse_args()

    # 检查输入文件是否存在
    if not os.path.isfile(args.input):
        print(f"错误: 输入文件 '{args.input}' 不存在")
        return 1

    # 创建输出目录
    output_dir = os.path.abspath(args.output)
    os.makedirs(output_dir, exist_ok=True)

    # 如果只是列出模块，则显示后退出
    if args.list:
        modules = get_available_modules(args.input)
        if modules:
            print(f"Excel文件 '{args.input}' 中的可用模块:")
            for i, mod in enumerate(modules, 1):
                output_file = MODULE_OUTPUT_MAPPING.get(mod, f"{mod}.rst")
                print(f"  {i:2d}. {mod} -> {output_file}")
        return 0

    if args.verbose:
        print(f"输入文件: {args.input}")
        print(f"输出目录: {output_dir}")

    success_count = 0
    total_count = 0

    if args.module:
        # 生成指定模块
        if args.module in EXCLUDED_MODULES:
            print(f"错误: 模块 '{args.module}' 在排除列表中，无法生成")
            return 1

        total_count = 1
        if generate_rst_for_module(args.input, args.module, output_dir):
            success_count = 1
    else:
        # 生成所有模块
        available_modules = get_available_modules(args.input)
        if not available_modules:
            print("错误: 无法获取可用模块列表")
            return 1

        print(f"找到 {len(available_modules)} 个模块，开始生成...")

        for module_name in available_modules:
            total_count += 1
            if generate_rst_for_module(args.input, module_name, output_dir):
                success_count += 1

    print(f"\n生成完成: {success_count}/{total_count} 个模块成功处理")

    if success_count == total_count:
        return 0
    else:
        return 1


if __name__ == "__main__":
    t_s = time.time()
    gen_module_rst_main()
    print(f"cost total time: {time.time() - t_s:.3f} s")
