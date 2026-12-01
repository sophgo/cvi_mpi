
#include "isp_main_local.h"
#include "isp_debug.h"
#include "isp_ini_fill_ctrl.h"
#include "cvi_cmodel.h"
#include <glob.h>
#include <dirent.h>
#include <sys/stat.h>

#include "iniparser.h"

extern int g_dump_ini;

#define _INI_FILE_NAME "isp_mw_to_cmode.ini"
#define MAX_PATH_LEN 256
#define INI_SUFFIX "*.ini"

#define ISP_INI_FILL_VALUE(value_format)\
{\
	int ret;\
	char tmp[16];\
\
	if (ini == NULL) {\
		return -1;\
	} \
\
	memset(tmp, 0, sizeof(tmp));\
	snprintf(tmp, sizeof(tmp), value_format, value);\
\
	ret = iniparser_set(ini, entry, tmp);\
\
	if (ret != 0) {\
		ISP_LOG_ERR("fill fail, entry: %s, value: " value_format "\n", entry, value);\
	} \
\
	return ret;\
}

#define _STR_BUFFER (512 * 1024)

#define ISP_INI_FILL_LUT(value_format)\
{\
\
	int ret;\
	int p = 0;\
\
	if (ini == NULL) {\
		return -1;\
	} \
\
	char *str = malloc(_STR_BUFFER);\
\
	memset(str, 0, _STR_BUFFER);\
\
	for (int i = 0; i < len - 1; i++) {\
		p = strlen(str);\
		snprintf(str + p, _STR_BUFFER - p, value_format ", ", buffer[i]);\
	} \
	p = strlen(str);\
	snprintf(str + p, _STR_BUFFER - p, value_format, buffer[len - 1]);\
\
	ret = iniparser_set(ini, entry, str);\
\
	free(str);\
	str = NULL;\
\
	if (ret != 0) {\
		ISP_LOG_ERR("fill fail, entry: %s\n", entry);\
	} \
\
	return ret;\
}

static void dump_ini_cleanup_old(void)
{
	DIR *d = opendir("ini");

	if (!d)
		return;

	struct dirent *entry;

	while ((entry = readdir(d)) != NULL) {
		if (strstr(entry->d_name, ".ini")) {
			char path[512];

			snprintf(path, sizeof(path), "ini/%s", entry->d_name);
			unlink(path);
		}
	}
	closedir(d);
}

static FILE *ini_fd;
static dictionary *ini;
static char s_ini_path_saved[MAX_PATH_LEN];
static unsigned int s_last_frame_id = ~0U;
//static int dump_id;

int get_ini_path(char *p_ini_path)
{
	CMODEL_RUN_CTX_S *p_cmodel_run_ctx = NULL;
	size_t p_len = 0;
	char src_ini_path[MAX_PATH_LEN] = {0};
	char *p_ip = NULL;
	bool is_common_ip = true;

	isp_daemon2_get_cmodel_run_ctx(&p_cmodel_run_ctx);

	unsigned int frame_idx = p_cmodel_run_ctx->frame_id;

	snprintf(src_ini_path, MAX_PATH_LEN, "%s", p_cmodel_run_ctx->p_run_ini_path);
	p_ip = &(p_cmodel_run_ctx->ip[0]);

	if ((strlen(p_ip) > 0) && strcmp(p_ip, "common") != 0) {
		is_common_ip = false;
	}

	p_len = strlen(src_ini_path);

	while (p_len > 0) {
		if (src_ini_path[p_len] == '.') {
			src_ini_path[p_len] = '\0';
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-truncation"
			if (!is_common_ip) {
				snprintf(p_ini_path, MAX_PATH_LEN, "%s_%03d_%s.ini", src_ini_path, frame_idx, p_ip);
			} else {
				snprintf(p_ini_path, MAX_PATH_LEN, "%s_%03d.ini", src_ini_path, frame_idx);
			}
#pragma GCC diagnostic pop
			break;
		}
		p_len--;
	}

	return p_ini_path[0] == '\0' ? -1 : 0;
}

int isp_ini_fill_ctrl_init()
{
	char *p_ini_path = (char *)malloc(sizeof(char) * MAX_PATH_LEN);

	if (!p_ini_path) {
		ISP_LOG_ERR("allocate fail!\n");
		return -1;
	}

	if (access("RUN_ONCE", F_OK) == 0) {
		system("rm -f RUN_ONCE");
		system("rm -f "_INI_FILE_NAME);
		system("touch "_INI_FILE_NAME);
		snprintf(p_ini_path, MAX_PATH_LEN, _INI_FILE_NAME);
	} else if (get_ini_path(p_ini_path) != 0) {
		ISP_LOG_ERR("ini file not exists!\n");
		return -1;
	}

	//remove the original ini file
	if (access("USE_OLD_INI", F_OK) != 0) {
		char cmd[512];

		snprintf(cmd, sizeof(cmd), "rm -f %s", p_ini_path);
		system(cmd);
		snprintf(cmd, sizeof(cmd), "touch %s", p_ini_path);
		system(cmd);
	}

	ini = iniparser_load(p_ini_path);
	if (ini == NULL) {
		ISP_LOG_ERR("load ini fail, %s\n", p_ini_path);
		return -1;
	}

	snprintf(s_ini_path_saved, sizeof(s_ini_path_saved), "%s", p_ini_path);

	ini_fd = fopen(p_ini_path, "w+");

	if (ini_fd == NULL) {
		ISP_LOG_ERR("open ini fail, %s\n", p_ini_path);
		return -1;
	}

	free(p_ini_path);
	return 0;
}

int isp_ini_fill_ctrl_uninit()
{
	if (ini_fd != NULL && ini != NULL) {
		iniparser_dump_ini(ini, ini_fd);

		/* Flush and close before copy — otherwise buffered data
		 * hasn't reached disk and the copy sees a partial file. */
		fclose(ini_fd);
		ini_fd = NULL;

		if (g_dump_ini) {
			CMODEL_RUN_CTX_S *p_ctx = NULL;

			isp_daemon2_get_cmodel_run_ctx(&p_ctx);
			unsigned int frame_id = p_ctx ? p_ctx->frame_id : 0;

			/* Detect new round: frame_id reset or went backwards */
			if (frame_id <= s_last_frame_id)
				dump_ini_cleanup_old();
			s_last_frame_id = frame_id;

			/* Copy the just-written ini file to ./ini/ */
			char *base = strrchr(s_ini_path_saved, '/');

			if (base)
				base++;
			else
				base = s_ini_path_saved;

			char dst[512];

			snprintf(dst, sizeof(dst), "ini/%s", base);

			FILE *src = fopen(s_ini_path_saved, "r");

			if (src) {
				FILE *dstf = fopen(dst, "w");

				if (dstf) {
					char buf[4096];
					size_t n;

					while ((n = fread(buf, 1, sizeof(buf), src)) > 0)
						fwrite(buf, 1, n, dstf);
					fclose(dstf);
				}
				fclose(src);
			}
		}
	}

	if (ini != NULL) {
		iniparser_freedict(ini);
		ini = NULL;
	}

	if (ini_fd != NULL) {
		fclose(ini_fd);
		ini_fd = NULL;
	}

	return 0;
}

int isp_ini_fill_section(const char *section)
{
	int ret;

	if (ini == NULL) {
		return -1;
	}

	ret = iniparser_set(ini, section, NULL);

	if (ret != 0) {
		ISP_LOG_ERR("fill fail, section: %s\n", section);
	}

	return ret;
}

int isp_ini_fill_value_s8(const char *entry, const CVI_S8 value)
{
	ISP_INI_FILL_VALUE("%d");
}

int isp_ini_fill_value_s16(const char *entry, const CVI_S16 value)
{
	ISP_INI_FILL_VALUE("%hd");
}

int isp_ini_fill_value_s32(const char *entry, const CVI_S32 value)
{
	ISP_INI_FILL_VALUE("%d");
}

int isp_ini_fill_value_u8(const char *entry, const CVI_U8 value)
{
	ISP_INI_FILL_VALUE("%hhu");
}

int isp_ini_fill_value_u16(const char *entry, const CVI_U16 value)
{
	ISP_INI_FILL_VALUE("%hu");
}

int isp_ini_fill_value_u32(const char *entry, const CVI_U32 value)
{
	ISP_INI_FILL_VALUE("%u");
}

int isp_ini_fill_lut_s8(const char *entry, const CVI_S8 *buffer, int len)
{
	ISP_INI_FILL_LUT("%d");
}

int isp_ini_fill_lut_s16(const char *entry, const CVI_S16 *buffer, int len)
{
	ISP_INI_FILL_LUT("%hd");
}

int isp_ini_fill_lut_s32(const char *entry, const CVI_S32 *buffer, int len)
{
	ISP_INI_FILL_LUT("%d");
}

int isp_ini_fill_lut_u8(const char *entry, const CVI_U8 *buffer, int len)
{
	ISP_INI_FILL_LUT("%hhu");
}

int isp_ini_fill_lut_u16(const char *entry, const CVI_U16 *buffer, int len)
{
	ISP_INI_FILL_LUT("%hu");
}

int isp_ini_fill_lut_u32(const char *entry, const CVI_U32 *buffer, int len)
{
	ISP_INI_FILL_LUT("%u");
}

int isp_ini_fill_string(const char *entry, const char *str)
{
	int ret;

	if (ini == NULL) {
		return -1;
	}

	ret = iniparser_set(ini, entry, str);

	if (ret != 0) {
		ISP_LOG_ERR("fill fail, entry: %s\n", entry);
	}

	return ret;
}

