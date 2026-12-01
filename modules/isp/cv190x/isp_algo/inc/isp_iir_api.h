/*
 * Copyright (C) Cvitek Co., Ltd. 2019-2022. All rights reserved.
 *
 * File Name: isp_iir_api.h
 * Description:
 *
 */

#ifndef _ISP_IIR_API_H_
#define _ISP_IIR_API_H_

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

typedef struct {
	uint8_t *pu8LutIn;
	uint8_t *pu8LutOut;
	uint8_t u8IIRWeight;
	uint16_t u16LutSize;
} TIIR_U8_CTRL_S;

typedef struct {
	uint16_t *pu16LutIn;
	uint16_t *pu16LutOut;
	uint8_t u8IIRWeight;
	uint16_t u16LutSize;
} TIIR_U16_CTRL_S;

typedef struct {
	uint32_t *pu32LutIn;
	uint32_t *pu32LutOut;
	uint8_t u8IIRWeight;
	uint16_t u16LutSize;
} TIIR_U32_CTRL_S;

int IIR_U8_Once(TIIR_U8_CTRL_S *ptIIRCoef);
int IIR_U16_Once(TIIR_U16_CTRL_S *ptIIRCoef);
int IIR_U32_Once(TIIR_U32_CTRL_S *ptIIRCoef);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif // _ISP_IIR_API_H_
