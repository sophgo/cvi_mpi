
#include "isp_compat_layer.h"
#include <unistd.h>
#include <sys/syscall.h>

int isp_plat_get_tid(void)
{
	return (int)syscall(SYS_gettid);
}
