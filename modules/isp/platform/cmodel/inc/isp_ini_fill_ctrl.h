
#ifndef _ISP_INI_FILL_CTRL_H_
#define _ISP_INI_FILL_CTRL_H_

#include "cvi_type.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define isp_ini_fill_value(entry, value) _Generic((value), \
		const CVI_S8 : isp_ini_fill_value_s8, \
		CVI_S8 : isp_ini_fill_value_s8, \
		const CVI_S16 : isp_ini_fill_value_s16, \
		CVI_S16 : isp_ini_fill_value_s16, \
		const CVI_S32 : isp_ini_fill_value_s32, \
		CVI_S32 : isp_ini_fill_value_s32, \
		const CVI_U8 : isp_ini_fill_value_u8, \
		CVI_U8 : isp_ini_fill_value_u8, \
		const CVI_U16 : isp_ini_fill_value_u16, \
		CVI_U16 : isp_ini_fill_value_u16, \
		const CVI_U32 : isp_ini_fill_value_u32, \
		CVI_U32 : isp_ini_fill_value_u32 \
)(entry, value)

#define isp_ini_fill_lut(entry, lut, len) _Generic((lut), \
		const CVI_S8 * : isp_ini_fill_lut_s8, \
		CVI_S8 * : isp_ini_fill_lut_s8, \
		const CVI_S16 * : isp_ini_fill_lut_s16, \
		CVI_S16 * : isp_ini_fill_lut_s16, \
		const CVI_S32 * : isp_ini_fill_lut_s32, \
		CVI_S32 * : isp_ini_fill_lut_s32, \
		const CVI_U8 * : isp_ini_fill_lut_u8, \
		CVI_U8 * : isp_ini_fill_lut_u8, \
		const CVI_U16 * : isp_ini_fill_lut_u16, \
		CVI_U16 * : isp_ini_fill_lut_u16, \
		const CVI_U32 * : isp_ini_fill_lut_u32, \
		CVI_U32 * : isp_ini_fill_lut_u32 \
)(entry, lut, len)

int isp_ini_fill_ctrl_init();
int isp_ini_fill_ctrl_uninit();

int isp_ini_fill_section(const char *section);
int isp_ini_fill_string(const char *entry, const char *str);

int isp_ini_fill_value_s8(const char *entry, const CVI_S8 value);
int isp_ini_fill_value_s16(const char *entry, const CVI_S16 value);
int isp_ini_fill_value_s32(const char *entry, const CVI_S32 value);
int isp_ini_fill_value_u8(const char *entry, const CVI_U8 value);
int isp_ini_fill_value_u16(const char *entry, const CVI_U16 value);
int isp_ini_fill_value_u32(const char *entry, const CVI_U32 value);

int isp_ini_fill_lut_s8(const char *entry, const CVI_S8 *lut, int len);
int isp_ini_fill_lut_s16(const char *entry, const CVI_S16 *lut, int len);
int isp_ini_fill_lut_s32(const char *entry, const CVI_S32 *lut, int len);
int isp_ini_fill_lut_u8(const char *entry,  const  CVI_U8 *lut, int len);
int isp_ini_fill_lut_u16(const char *entry, const CVI_U16 *lut, int len);
int isp_ini_fill_lut_u32(const char *entry, const CVI_U32 *lut, int len);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif

