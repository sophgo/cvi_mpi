
#ifndef __ISP_COMPAT_LAYER_H__
#define __ISP_COMPAT_LAYER_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <time.h>

int isp_plat_get_tid(void);
struct tm *localtime_r(const time_t *timep, struct tm *result);

#ifdef __cplusplus
}
#endif // __cplusplus
#endif // __ISP_COMPAT_LAYER_H__
