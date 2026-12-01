
#include "isp_compat_layer.h"
#include <aos/kernel.h>
#include <k_api.h>

int isp_plat_get_tid(void)
{
	ktask_t *cur_task = krhino_cur_task_get();

	return cur_task->task_id;
}

//struct tm *localtime_r(const time_t *timep, struct tm *result)
//{
//	struct tm *tm = localtime(timep);
//
//	if (tm) {
//		memcpy(result, tm, sizeof(struct tm));
//	}
//	return result;
//}
