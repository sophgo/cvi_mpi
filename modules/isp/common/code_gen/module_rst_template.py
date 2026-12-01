#!/usr/bin/env python3
# -*- coding: utf-8 -*-

from jinja2 import Template
import module_param_parse

# RST模板常量 - 使用多行字符串提高可读性
MODULE_DESCRIBE_RST_TEMPLATE = """.. vim: syntax=rst

{{ module_name }}
{{ '=' * module_name|length }}

功能描述
----------------------

{{ module_describe.strip() }}

"""

MODULE_APIS_RST_TEMPLATE = """
API 参考
------------------------

{% for api in apis if api.api != "none" %}
- `CVI_ISP_Set{{ api.api }}`_ ： 设置{{ api.attribute_describe }}

- `CVI_ISP_Get{{ api.api }}`_ ： 获取{{ api.attribute_describe }}

{% endfor %}
"""

MODULE_API_RST_TEMPLATE = """
{% for api in apis if api.api != "none" -%}
CVI_ISP_Set{{ api.api }}
{{ '^' * ('CVI_ISP_Set' + api.api)|length }}

【描述】

   设置{{ api.attribute_describe }}

【语法】

.. code-block:: c

   CVI_S32 CVI_ISP_Set{{ api.api }}(VI_PIPE ViPipe, const {{ api.attribute }} *pst{{ api.api }});

【参数】

.. rst-class:: longtable

.. list-table::
   :widths: 1 2 1
   :header-rows: 1

   * - 参数名称
     - 描述
     - 输入/输出

   * - ViPipe
     - VI_PIPE 号
     - 输入

   * - pst{{ api.api }}
     - {{ api.attribute_describe }}
     - 输入

【返回值】

.. list-table::
   :widths: 1 2
   :header-rows: 1

   * - 返回值
     - 描述

   * - 0
     - 成功

   * - 非 0
     - 失败，其值为 :ref:`错误码 <错误码>`。

【需求】

- 头文件: cvi_isp.h, cvi_comm_isp.h

- 库文件: libisp.so

【注意】

{% if api.api_note -%}
{{ api.api_note }}
{% else %}
无
{% endif %}

【举例】

.. code-block:: c

  VI_PIPE ViPipe = 0;
  {{ api.attribute }} stAttr;
  CVI_ISP_Get{{ api.api }}(ViPipe, &stAttr);
  stAttr.enOpType = OP_TYPE_AUTO;
  CVI_ISP_Set{{ api.api }}(ViPipe, &stAttr);

【相关主题】

- `CVI_ISP_Get{{ api.api }}`_

CVI_ISP_Get{{ api.api }}
{{ '^' * ('CVI_ISP_Get' + api.api)|length }}

【描述】

获取{{ api.attribute_describe }}

【语法】

.. code-block:: c

   CVI_S32 CVI_ISP_Get{{ api.api }}(VI_PIPE ViPipe, {{ api.attribute }} *pst{{ api.api }});

【参数】

.. rst-class:: longtable

.. list-table::
   :widths: 1 2 1
   :header-rows: 1

   * - 参数名称
     - 描述
     - 输入/输出

   * - ViPipe
     - VI_PIPE 号
     - 输入

   * - pst{{ api.api }}
     - {{ api.attribute_describe }}
     - 输出

【返回值】

.. list-table::
   :widths: 1 2
   :header-rows: 1

   * - 返回值
     - 描述

   * - 0
     - 成功

   * - 非 0
     - 失败，其值为 :ref:`错误码 <错误码>`。

【需求】

- 头文件: cvi_isp.h, cvi_comm_isp.h

- 库文件: libisp.so

【注意】

{% if api.api_note -%}
{{ api.api_note }}
{% else %}
无
{% endif %}

【举例】

无

【相关主题】

- `CVI_ISP_Set{{ api.api }}`_

{% endfor %}
"""

MODULE_ATTRS_RST_TEMPLATE = """
数据类型
-------------------------

{% for api in apis -%}
{% set has_manual_auto = api.member | selectattr('auto_attr', 'in', ['byISO', 'byLV', 'byCT']) | list | length > 0 -%}
{% if has_manual_auto -%}
- `{{ api.attribute.replace('_ATTR_S', '') }}_MANUAL_ATTR_S`_ ： 定义手动{{ api.attribute_describe }}

- `{{ api.attribute.replace('_ATTR_S', '') }}_AUTO_ATTR_S`_ ： 定义自动{{ api.attribute_describe }}

{% endif -%}
- `{{ api.attribute }}`_ ： 定义{{ api.attribute_describe }}

{% endfor %}
"""

MODULE_ATTR_RST_TEMPLATE = """
{% for api in apis -%}
{% set manual_members = api.member | selectattr('auto_attr', 'in', ['byISO', 'byLV', 'byCT']) | list -%}
{% if manual_members|length > 0 -%}
{{ api.attribute.replace('_ATTR_S', '') }}_MANUAL_ATTR_S
{{ '^' * (api.attribute.replace('_ATTR_S', '') + '_MANUAL_ATTR_S')|length }}

【说明】

定义手动{{ api.attribute_describe }}

【定义】

.. code-block:: c

{{ tab }}typedef struct _{{ api.attribute.replace('_ATTR_S', '') }}_MANUAL_ATTR_S {
{% for member in manual_members -%}
{% if member.length == 1 or member.length == '1' -%}
{{ tab }}{{ tab }}{{ member.type }} {{ member.member }};{% if member.range and ',' in member.range %} /*Rw; Range:[{{ member.range|replace(',', ', ') }}]*/{% endif %}
{% else -%}
{% if member.length is string and ';' in member.length -%}
{{ tab }}{{ tab }}{{ member.type }} {{ member.member }}{% for dim in member.length.split(';') %}[{{ dim.split(',')[1] }}]{% endfor %};{% if member.range and ',' in member.range %} /*Rw; Range:[{{ member.range|replace(',', ', ') }}]*/{% endif %}
{% elif member.length is string and ',' in member.length -%}
{{ tab }}{{ tab }}{{ member.type }} {{ member.member }}[{{ member.length.split(',')[1] }}];{% if member.range and ',' in member.range %} /*Rw; Range:[{{ member.range|replace(',', ', ') }}]*/{% endif %}
{% else -%}
{{ tab }}{{ tab }}{{ member.type }} {{ member.member }}[{{ member.length }}];{% if member.range and ',' in member.range %} /*Rw; Range:[{{ member.range|replace(',', ', ') }}]*/{% endif %}
{% endif -%}
{% endif -%}
{% endfor -%}
{{ tab }}} {{ api.attribute.replace('_ATTR_S', '') }}_MANUAL_ATTR_S;

【成员】

.. rst-class:: longtable

.. list-table::
   :widths: 1 2
   :header-rows: 1

   * - 成员名称
     - 描述
{% for member in manual_members %}
   * - {{ member.member }}
     - {{ member.describe|replace('\n', '\n\n       ') }}
{% if member.range and ',' in member.range %}
       取值范围： [{{ member.range|replace(',', ', ') }}]
{% endif %}
       数据类型： {{ member.type }}
{% endfor %}

【注意事项】

无

【相关数据类型及接口】

{% if api.api != "none" %}
- `CVI_ISP_Set{{ api.api }}`_

- `CVI_ISP_Get{{ api.api }}`_
{% endif %}

{{ api.attribute.replace('_ATTR_S', '') }}_AUTO_ATTR_S
{{ '^' * (api.attribute.replace('_ATTR_S', '') + '_AUTO_ATTR_S')|length }}

【说明】

定义自动{{ api.attribute_describe }}

【定义】

.. code-block:: c

{{ tab }}typedef struct _{{ api.attribute.replace('_ATTR_S', '') }}_AUTO_ATTR_S {
{% for member in manual_members -%}
{% set auto_dim = 'ISP_AUTO_ISO_STRENGTH_NUM' if member.auto_attr == 'byISO' else ('ISP_AUTO_LV_NUM' if member.auto_attr == 'byLV' else 'ISP_AUTO_COLORTEMP_NUM') -%}
{% if member.length == 1 or member.length == '1' -%}
{{ tab }}{{ tab }}{{ member.type }} {{ member.member }}[{{ auto_dim }}];{% if member.range and ',' in member.range %} /*Rw; Range:[{{ member.range|replace(',', ', ') }}]*/{% endif %}
{% else -%}
{% if member.length is string and ';' in member.length -%}
{{ tab }}{{ tab }}{{ member.type }} {{ member.member }}{% for dim in member.length.split(';') %}[{{ dim.split(',')[1] }}]{% endfor %}[{{ auto_dim }}];{% if member.range and ',' in member.range %} /*Rw; Range:[{{ member.range|replace(',', ', ') }}]*/{% endif %}
{% elif member.length is string and ',' in member.length -%}
{{ tab }}{{ tab }}{{ member.type }} {{ member.member }}[{{ member.length.split(',')[1] }}][{{ auto_dim }}];{% if member.range and ',' in member.range %} /*Rw; Range:[{{ member.range|replace(',', ', ') }}]*/{% endif %}
{% else -%}
{{ tab }}{{ tab }}{{ member.type }} {{ member.member }}[{{ member.length }}][{{ auto_dim }}];{% if member.range and ',' in member.range %} /*Rw; Range:[{{ member.range|replace(',', ', ') }}]*/{% endif %}
{% endif -%}
{% endif -%}
{% endfor -%}
{{ tab }}} {{ api.attribute.replace('_ATTR_S', '') }}_AUTO_ATTR_S;

【成员】

.. rst-class:: longtable

.. list-table::
   :widths: 1 2
   :header-rows: 1

   * - 成员名称
     - 描述
{% for member in manual_members %}
   * - {{ member.member }}
     - {{ member.describe|replace('\n', '\n\n       ') }}
{% if member.range and ',' in member.range %}
       取值范围： [{{ member.range|replace(',', ', ') }}]
{% endif %}
       数据类型： {{ member.type }}
{% endfor %}

【注意事项】

无

【相关数据类型及接口】

{% if api.api != "none" %}
- `CVI_ISP_Set{{ api.api }}`_

- `CVI_ISP_Get{{ api.api }}`_
{% endif %}

{% endif -%}
{{ api.attribute }}
{{ '^' * api.attribute|length }}

【说明】

定义{{ api.attribute_describe }}

【定义】

.. code-block:: c

{{ tab }}typedef struct _{{ api.attribute }} {
{% for member in api.member -%}
{% if member.auto_attr == 'none' -%}
{% if member.length == 1 or member.length == '1' -%}
{{ tab }}{{ tab }}{{ member.type }} {{ member.member }};{% if member.range and ',' in member.range %} /*Rw; Range:[{{ member.range|replace(',', ', ') }}]*/{% endif %}
{% else -%}
{% if member.length is string and ';' in member.length -%}
{{ tab }}{{ tab }}{{ member.type }} {{ member.member }}{% for dim in member.length.split(';') %}[{{ dim.split(',')[1] }}]{% endfor %};{% if member.range and ',' in member.range %} /*Rw; Range:[{{ member.range|replace(',', ', ') }}]*/{% endif %}
{% elif member.length is string and ',' in member.length -%}
{{ tab }}{{ tab }}{{ member.type }} {{ member.member }}[{{ member.length.split(',')[1] }}];{% if member.range and ',' in member.range %} /*Rw; Range:[{{ member.range|replace(',', ', ') }}]*/{% endif %}
{% else -%}
{{ tab }}{{ tab }}{{ member.type }} {{ member.member }}[{{ member.length }}];{% if member.range and ',' in member.range %} /*Rw; Range:[{{ member.range|replace(',', ', ') }}]*/{% endif %}
{% endif -%}
{% endif -%}
{% endif -%}
{% endfor -%}
{% set manual_members = api.member | selectattr('auto_attr', 'in', ['byISO', 'byLV', 'byCT']) | list -%}
{% if manual_members|length > 0 -%}
{{ tab }}{{ tab }}{{ api.attribute.replace('_ATTR_S', '') }}_MANUAL_ATTR_S stManual;
{{ tab }}{{ tab }}{{ api.attribute.replace('_ATTR_S', '') }}_AUTO_ATTR_S stAuto;
{% endif -%}
{{ tab }}} {{ api.attribute }};

【成员】

.. rst-class:: longtable

.. list-table::
   :widths: 1 2
   :header-rows: 1

   * - 成员名称
     - 描述
{% for member in api.member -%}
{% if member.auto_attr == 'none' %}
   * - {{ member.member }}
     - {{ member.describe|replace('\n', '\n\n       ') }}
{% if member.range and ',' in member.range %}
       取值范围： [{{ member.range|replace(',', ', ') }}]
{% endif %}
       数据类型： {{ member.type }}
{% endif -%}
{% endfor -%}
{% if manual_members|length > 0 %}
   * - stManual
     - 手动参数

   * - stAuto
     - 自动参数
{% endif %}

【注意事项】

{% if api.attribute_note -%}
{{ api.attribute_note }}
{% else %}
无
{% endif %}

【相关数据类型及接口】

{% if api.api != "none" %}
- `CVI_ISP_Set{{ api.api }}`_

- `CVI_ISP_Get{{ api.api }}`_
{% endif %}

{% endfor -%}
"""

class ModuleRstTemplate:
    """RST模板渲染器

    用于将解析的模块参数数据渲染为RST格式的文档
    """

    def __init__(self, module_param):
        """初始化模板渲染器

        Args:
            module_param: 解析后的模块参数数据

        Raises:
            ValueError: 当模块参数为空或无效时
        """
        if not module_param or len(module_param) == 0:
            raise ValueError("模块参数数据为空")

        self.module_param = module_param
        self._init_templates()

    def _init_templates(self):
        """初始化所有Jinja2模板"""
        try:
            self.module_describe_template = Template(MODULE_DESCRIBE_RST_TEMPLATE)
            self.module_apis_template = Template(MODULE_APIS_RST_TEMPLATE)
            self.module_api_template = Template(MODULE_API_RST_TEMPLATE)
            self.module_attrs_template = Template(MODULE_ATTRS_RST_TEMPLATE)
            self.module_attr_template = Template(MODULE_ATTR_RST_TEMPLATE)
        except Exception as e:
            raise ValueError(f"模板初始化失败: {str(e)}")

    def render_module_describe(self, module_data):
        """渲染模块描述部分"""
        return self.module_describe_template.render(
            module_name=module_data['module_name'],
            module_describe=module_data['module_describe']
        )

    def render_module_apis(self, module_data):
        """渲染API参考部分"""
        return self.module_apis_template.render(
            apis=module_data['apis']
        )

    def render_module_api(self, module_data):
        """渲染API详细说明部分"""
        return self.module_api_template.render(
            apis=module_data['apis']
        )

    def render_module_attrs(self, module_data):
        """渲染数据类型参考部分"""
        return self.module_attrs_template.render(
            apis=module_data['apis']
        )

    def render_module_attr(self, module_data):
        """渲染数据类型详细说明部分"""
        return self.module_attr_template.render(
            apis=module_data['apis'],
            tab='\t'
        )

    def render(self):
        """渲染完整的RST文档

        Returns:
            str: 完整的RST格式文档内容

        Raises:
            ValueError: 当模块参数为空时
        """
        if not self.module_param or len(self.module_param) == 0:
            raise ValueError("模块参数数据为空")

        module = self.module_param[0]

        try:
            return (
                self.render_module_describe(module) +
                self.render_module_apis(module) +
                self.render_module_api(module) +
                self.render_module_attrs(module) +
                self.render_module_attr(module)
            )
        except Exception as e:
            raise ValueError(f"RST文档渲染失败: {str(e)}")

TEST_MODULE_NAME = "BlackLevel"
TEST_OUTPUT_FILE = "7_BlackLevel.rst"
#TEST_MODULE_NAME = "TNR"
#TEST_OUTPUT_FILE = "14_TNR.rst"

if __name__ == "__main__":
    import json
    parser = module_param_parse.ModuleParamParse("module_param/isp_module_param_phobos3.xlsx")
    result = parser.parse(TEST_MODULE_NAME)
    print(json.dumps(result, indent=2, ensure_ascii=False))

    template = ModuleRstTemplate(result)
    rst_content = template.render()
    print(rst_content)
    with open(TEST_OUTPUT_FILE, "w", encoding="utf-8") as f:
        f.write(rst_content)
