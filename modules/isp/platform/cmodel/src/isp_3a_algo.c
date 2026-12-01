
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/stat.h>
#include <glob.h>

#include "isp_debug.h"
#include "isp_feature_ctrl.h"
#include "adaptive_utils.h"
#include "cvi_cmodel.h"

#include "isp_3a_algo.h"

#define MAX_PATH_LEN (256)
#define ISP_LINE_GET_INT(key) isp_line_get_int(line, key, '=', &value)
#define ISP_LINE_GET_FLOAT(key) isp_line_get_float(line, key, '=', &f_value)

static void parse_txt(const char *path, ISP_EXP_INFO_S *pst_exp_info, ISP_WB_INFO_S *pst_wb_info);

int isp_get_cmodel_3a_algo_info(ISP_EXP_INFO_S *pst_exp_info, ISP_WB_INFO_S *pst_wb_info)
{
	int ret = 0;

	CMODEL_CTRL_ATTR_S *cmodel_attr = NULL;

	isp_daemon2_get_cmodel_ctrl_attr(&cmodel_attr);

	struct stat st;

	if (stat(cmodel_attr->p_src_path, &st) == -1) {
		ISP_LOG_ERR("Error: raw path not setting!\n");
		return -1;
	}

	char *cmodel_raw_ini_dir = isp_dirname(cmodel_attr->p_ini_path);

	// get the txt file
	int f_d_cnt;
	char **f_d_ls = NULL;

	f_d_ls = isp_listdir(cmodel_raw_ini_dir, &f_d_cnt);

	if (f_d_ls == NULL) {
		ISP_LOG_ERR("Error: no dir and file in %s\n", cmodel_raw_ini_dir);
		return -1;
	}

	char txt_path[MAX_PATH_LEN];
	char *raw_file_name = NULL;
	char *raw_ext = NULL;

	for (int i = 0; i < f_d_cnt && f_d_ls[i]; ++i) {
		if (isp_endswith(f_d_ls[i], ".raw")) {
			isp_get_filename_and_extension(f_d_ls[i], &raw_file_name, &raw_ext);
			snprintf(txt_path, sizeof(txt_path), "%s/%s.txt", cmodel_raw_ini_dir, raw_file_name);
			ISP_RELEASE_MEMORY(raw_file_name);
			ISP_RELEASE_MEMORY(raw_ext);
			break;
		}
	}

	isp_free_str_ls(f_d_ls, f_d_cnt);

	parse_txt(txt_path, pst_exp_info, pst_wb_info);

	ISP_RELEASE_MEMORY(cmodel_raw_ini_dir);
	return ret;
}

static void parse_txt(const char *path, ISP_EXP_INFO_S *pst_exp_info, ISP_WB_INFO_S *pst_wb_info)
{
	if (!isp_is_file(path))
		return;

	char **lines = NULL;
	int num_lines;

	lines = isp_read_lines(path, &num_lines);

	if (lines == NULL)
		return;

	char *line = NULL;
	int value;
	float f_value;

	for (int i = 0; i < num_lines; ++i) {
		line = lines[i];

		if (line == NULL)
			continue;

		if (ISP_LINE_GET_INT("Color Temp") == 0) {
			pst_wb_info->u16ColorTemp = value;
		} else if (ISP_LINE_GET_INT("ISO") == 0) {
			pst_exp_info->u32ISO = value;
		} else if (ISP_LINE_GET_FLOAT("Light Value") == 0) {
			pst_exp_info->fLightValue = f_value;
		} else if (ISP_LINE_GET_INT("ISP DGain") == 0) {
			pst_exp_info->u32ISPDGain = value;
		} else if (ISP_LINE_GET_INT("Exposure ISPDGainSF") == 0) {
			pst_exp_info->u32ISPDGainSF = value;
		} else if (ISP_LINE_GET_INT("Exposure Ratio") == 0) {
			pst_exp_info->u32WDRExpRatio = value;
		} else if (ISP_LINE_GET_INT("reg_wbg_rgain") == 0) {
			pst_wb_info->u16Rgain = value;
		} else if (ISP_LINE_GET_INT("reg_wbg_grgain") == 0) {
			pst_wb_info->u16Grgain = value;
			pst_wb_info->u16Gbgain = value;
		} else if (ISP_LINE_GET_INT("reg_wbg_bgain") == 0) {
			pst_wb_info->u16Bgain = value;
		} else if (ISP_LINE_GET_INT("Exposure Time") == 0) {
			pst_exp_info->u32ExpTime = value;
			pst_exp_info->u32LongExpTime = value;
		} else if (ISP_LINE_GET_INT("Short Exposure") == 0) {
			pst_exp_info->u32ShortExpTime = value;
		} else if (ISP_LINE_GET_INT("Exposure AGainSF") == 0) {
			pst_exp_info->u32AGainSF = value;
		} else if (ISP_LINE_GET_INT("Exposure DGainSF") == 0) {
			pst_exp_info->u32DGainSF = value;
		} else if (ISP_LINE_GET_INT("Exposure ISOSF") == 0) {
			pst_exp_info->u32ISOSF = value;
		} else if (ISP_LINE_GET_INT("Exposure AGain") == 0) {
			pst_exp_info->u32AGain = value;
		} else if (ISP_LINE_GET_INT("Exposure DGain") == 0) {
			pst_exp_info->u32DGain = value;
		}
	}

	printf(
			"Color Temp: %u\n"
			"ISO: %u\n"
			"Light Value: %f\n"
			"ISP DGain: %u\n"
			"Exposure ISPDGainSF: %d\n"
			"Exposure Ratio: %d\n"
			"wbg rgain: %u\n"
			"wbg ggain: %u\n"
			"wbg bgain: %u\n",
			pst_wb_info->u16ColorTemp,
			pst_exp_info->u32ISO,
			pst_exp_info->fLightValue,
			pst_exp_info->u32ISPDGain,
			pst_exp_info->u32ISPDGainSF,
			pst_exp_info->u32WDRExpRatio,
			pst_wb_info->u16Rgain,
			pst_wb_info->u16Gbgain,
			pst_wb_info->u16Bgain);

	isp_free_lines(lines, num_lines);
}

/* Parse one AE_AvgRGB hex file (30 lines x 34 hex values) into out[AWB_ZONE_NUM]. */
static int _parse_ae_avgrgb_hex(const char *path, CVI_U16 *out)
{
	FILE *fp = fopen(path, "r");

	if (!fp)
		return -1;

	int idx = 0;
	char line[4096];

	while (idx < AWB_ZONE_NUM && fgets(line, sizeof(line), fp)) {
		char *p = line;

		while (*p && idx < AWB_ZONE_NUM) {
			unsigned int val;
			int n;

			if (sscanf(p, "%x%n", &val, &n) == 1) {
				out[idx++] = (CVI_U16)val;
				p += n;
			} else {
				p++;
			}
		}
	}
	fclose(fp);
	return (idx == AWB_ZONE_NUM) ? 0 : -1;
}

/*
 * Try to fill awb_sts from simulation trace files under {dst_path}/<folder>/trace/ae0/ (LE)
 * and, if WDR, also trace/ae1/ (SE).
 */
static int _try_inject_from_sim(const char *dst_path, ISP_WB_STATISTICS_S *awb_sts)
{
	char pattern[MAX_PATH_LEN * 4];
	glob_t gr;

	snprintf(pattern, sizeof(pattern), "%s/*/trace/ae0/AE_AvgRGB_R.txt", dst_path);
	if (glob(pattern, 0, NULL, &gr) != 0 || gr.gl_pathc == 0) {
		globfree(&gr);
		return -1;
	}

	char r_path[MAX_PATH_LEN * 4];
	char g_path[MAX_PATH_LEN * 4];
	char b_path[MAX_PATH_LEN * 4];

	snprintf(r_path, sizeof(r_path), "%s", gr.gl_pathv[0]);
	globfree(&gr);

	char *r_suffix = strstr(r_path, "_R.txt");

	if (!r_suffix)
		return -1;

	snprintf(g_path, sizeof(g_path), "%.*s_G.txt", (int)(r_suffix - r_path), r_path);
	snprintf(b_path, sizeof(b_path), "%.*s_B.txt", (int)(r_suffix - r_path), r_path);

	if (_parse_ae_avgrgb_hex(r_path, awb_sts->au16ZoneAvgR[ISP_CHANNEL_LE]) != 0)
		return -1;
	if (_parse_ae_avgrgb_hex(g_path, awb_sts->au16ZoneAvgG[ISP_CHANNEL_LE]) != 0)
		return -1;
	if (_parse_ae_avgrgb_hex(b_path, awb_sts->au16ZoneAvgB[ISP_CHANNEL_LE]) != 0)
		return -1;

	*r_suffix = '\0';
	printf("[cmodel_awb] AWB LE stats loaded from sim trace: %s\n", r_path);

	/* WDR: also load short-frame (SE) stats from trace/ae1 */
	snprintf(pattern, sizeof(pattern), "%s/*/trace/ae1/AE_AvgRGB_R.txt", dst_path);
	if (glob(pattern, 0, NULL, &gr) == 0 && gr.gl_pathc > 0) {
		snprintf(r_path, sizeof(r_path), "%s", gr.gl_pathv[0]);
		globfree(&gr);

		r_suffix = strstr(r_path, "_R.txt");
		if (r_suffix) {
			snprintf(g_path, sizeof(g_path), "%.*s_G.txt", (int)(r_suffix - r_path), r_path);
			snprintf(b_path, sizeof(b_path), "%.*s_B.txt", (int)(r_suffix - r_path), r_path);

			if (_parse_ae_avgrgb_hex(r_path, awb_sts->au16ZoneAvgR[ISP_CHANNEL_SE]) != 0 ||
			    _parse_ae_avgrgb_hex(g_path, awb_sts->au16ZoneAvgG[ISP_CHANNEL_SE]) != 0 ||
			    _parse_ae_avgrgb_hex(b_path, awb_sts->au16ZoneAvgB[ISP_CHANNEL_SE]) != 0) {
				ISP_LOG_WARNING("[cmodel_awb] Failed to load SE stats from trace/ae1\n");
			} else {
				*r_suffix = '\0';
				printf("[cmodel_awb] AWB SE stats loaded from sim trace: %s\n", r_path);
			}
		}
	} else {
		globfree(&gr);
	}

	return 0;
}

/* Fill awb_sts from an open awblog.txt file (cursor just past the header line). */
static int _parse_awblog_file(FILE *fp, ISP_WB_STATISTICS_S *awb_sts, int max_chn)
{
	uint32_t value;
	int block_cnt;

	for (int i = 0; i < max_chn; i++) {
		block_cnt = 0;
		while (fscanf(fp, "%u", &value) == 1) {
			awb_sts->au16ZoneAvgR[i][block_cnt++] = (CVI_U16)value;
			if (block_cnt >= AWB_ZONE_NUM)
				break;
		}
		block_cnt = 0;
		while (fscanf(fp, "%u", &value) == 1) {
			awb_sts->au16ZoneAvgG[i][block_cnt++] = (CVI_U16)value;
			if (block_cnt >= AWB_ZONE_NUM)
				break;
		}
		block_cnt = 0;
		while (fscanf(fp, "%u", &value) == 1) {
			awb_sts->au16ZoneAvgB[i][block_cnt++] = (CVI_U16)value;
			if (block_cnt >= AWB_ZONE_NUM)
				break;
		}
	}
	return 0;
}

/* Try to fill awb_sts from an awblog.txt matched by glob pattern. */
static int _try_inject_from_awblog(const char *pattern, ISP_WB_STATISTICS_S *awb_sts)
{
	glob_t gr;

	if (glob(pattern, 0, NULL, &gr) != 0 || gr.gl_pathc == 0) {
		globfree(&gr);
		return -1;
	}

	const char *log_path = gr.gl_pathv[0];
	FILE *fp = fopen(log_path, "r");

	if (!fp) {
		globfree(&gr);
		return -1;
	}

	char hdr[256];
	uint32_t fid;
	int max_chn = 0;

	if (fscanf(fp, "fid:%u fnum:%d", &fid, &max_chn) != 2 ||
	    (max_chn != 1 && max_chn != 2)) {
		ISP_LOG_ERR("[cmodel_awb] Bad awblog header in %s\n", log_path);
		fclose(fp);
		globfree(&gr);
		return -1;
	}

	/* skip rest of header line */
	if (fgets(hdr, sizeof(hdr), fp) == NULL) {
		fclose(fp);
		globfree(&gr);
		return -1;
	}

	printf("[cmodel_awb] AWB stats loaded from awblog: %s (fnum=%d)\n", log_path, max_chn);
	_parse_awblog_file(fp, awb_sts, max_chn);
	fclose(fp);
	globfree(&gr);
	return 0;
}

int isp_get_cmodel_awb_sts_info(ISP_WB_STATISTICS_S *awb_sts)
{
	CMODEL_CTRL_ATTR_S *cmodel_attr = NULL;

	isp_daemon2_get_cmodel_ctrl_attr(&cmodel_attr);

	if (!cmodel_attr)
		return -1;

	/* Primary: simulation AE_AvgRGB trace files */
	if (cmodel_attr->p_dst_path && cmodel_attr->p_dst_path[0] != '\0') {
		if (_try_inject_from_sim(cmodel_attr->p_dst_path, awb_sts) == 0)
			return 0;
	}

	/* Fallback: awblog.txt — try {src_path}/{ini_dir}/ then {src_path}/ */
	if (cmodel_attr->p_src_path && cmodel_attr->p_src_path[0] != '\0') {
		char pattern[MAX_PATH_LEN * 2];

		if (cmodel_attr->p_ini_dir && cmodel_attr->p_ini_dir[0] != '\0') {
			snprintf(pattern, sizeof(pattern), "%s/%s/*awblog.txt",
				 cmodel_attr->p_src_path, cmodel_attr->p_ini_dir);
			if (_try_inject_from_awblog(pattern, awb_sts) == 0)
				return 0;
		}

		snprintf(pattern, sizeof(pattern), "%s/*awblog.txt", cmodel_attr->p_src_path);
		if (_try_inject_from_awblog(pattern, awb_sts) == 0)
			return 0;
	}

	ISP_LOG_WARNING("[cmodel_awb] No AWB statistics source found, AWB runs with zeroed stats\n");
	return 0;
}
