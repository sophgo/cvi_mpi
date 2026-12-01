#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "adaptive_utils.h"
#include "utils.h"
#include "math.h"

#include "cvi_comm_isp.h"
#include "isp_debug.h"

#define FILE_ARRAY_NUM 12

//#define UTILS_SAVE_ARRAY_TO_FILE

#ifdef UTILS_SAVE_ARRAY_TO_FILE
#define BUF_SIZE (1024 * 10) // 10K
#define MAX_FILE_NAME_LEN (256)
#define DATA_DIR "data"
static char save_buf[BUF_SIZE];
static bool is_init_data_dir;
static int fmt_cnt;
#endif

int read_file_to_array(const char *file_path, unsigned int *p_array, int num)
{
	FILE *file;
	unsigned int *p_numbers;
	int count = 0;
	int capacity = FILE_ARRAY_NUM;

	file = fopen(file_path, "r");
	if (file == NULL) {
		// TODO: uncomment this later
		//ISP_LOG_ERR("Error opening file: %s\n", file_path);
		return -1;
	}

	p_numbers = (unsigned int *)malloc(FILE_ARRAY_NUM * sizeof(unsigned int));
	if (p_numbers == NULL) {
		ISP_LOG_ERR("Error allocating memory while reading file: %s\n", file_path);
		fclose(file);
		return -1;
	}

	while (fscanf(file, "%x", &p_numbers[count]) == 1) {
		++count;
		if (count >= capacity) {
			capacity *= 2;
			unsigned int *temp = (unsigned int *)realloc(p_numbers, capacity * sizeof(unsigned int));
			if (temp == NULL) {
				ISP_LOG_ERR("Error reallocating mmeory while reading file: %s\n", file_path);
				free(p_numbers);
				fclose(file);
				return -1;
			}
			p_numbers = temp;
		}
	}

	fclose(file);

#ifdef UTILS_SAVE_ARRAY_TO_FILE
	if (!is_init_data_dir) {
		system("rm -rf " DATA_DIR "; mkdir " DATA_DIR);
		is_init_data_dir = true;
	}

	size_t log_len = 0;
	size_t fmt_result;

	for (int i = 0; i < num; ++i) {
		if (i == num - 1) {
			fmt_result = snprintf(save_buf + log_len, BUF_SIZE - log_len, "%x", p_numbers[i]);
		} else {
			if ((i + 1) % 16 == 0) {
				fmt_result = snprintf(save_buf + log_len, BUF_SIZE - log_len, "%x\n", p_numbers[i]);
			} else {
				fmt_result = snprintf(save_buf + log_len, BUF_SIZE - log_len, "%x, ", p_numbers[i]);
			}
		}

		log_len += fmt_result;

		if (log_len >= BUF_SIZE) {
			break;
		}
	}

	char *base_name = NULL;
	char *dir_name =  NULL;
	char *p_base_name = NULL;
	char save_file_name[MAX_FILE_NAME_LEN] = {0};

	base_name = isp_basename(file_path);
	dir_name = isp_dirname(file_path);
	p_base_name = isp_basename(dir_name);

	char *p_b = base_name + strlen(base_name);

	while (p_b >= base_name && *p_b != '.') {
		p_b--;
	}

	if (p_b >= base_name) {
		*p_b = '\0';
	}

	snprintf(save_file_name, MAX_FILE_NAME_LEN, "%s/%s-%s_%d.txt", DATA_DIR, p_base_name, base_name, fmt_cnt);

	if (isp_is_file(save_file_name)) {
		snprintf(save_file_name, MAX_FILE_NAME_LEN, "%s/%s-%s_%d.txt", DATA_DIR, p_base_name, base_name, fmt_cnt);
		fmt_cnt++;
	}

	FILE *save_fd = fopen(save_file_name, "w");

	if (save_fd == NULL) {
		ISP_LOG_ERR("Error opening file: %s\n", save_file_name);
		free(base_name);
		free(p_base_name);
		free(dir_name);
		goto READ_FILE_TO_ARRAY_END;
	}
	fwrite(save_buf, sizeof(char), log_len, save_fd);

	free(base_name);
	free(p_base_name);
	free(dir_name);
	fclose(save_fd);

READ_FILE_TO_ARRAY_END:
#endif
	memcpy(p_array, p_numbers, num * sizeof(unsigned int));

	free(p_numbers);

	return 0;
}

int read_ppm_to_array(const char *file_path, unsigned int *p_array, int num)
{
	int ret = 0;

	FILE *file;

	file = fopen(file_path, "r");
	if (file == NULL) {
		ISP_LOG_ERR("Error opening file: %s\n", file_path);
		return -1;
	}

	char buff[16];
	char c;

	// read ppm format
	if (!fgets(buff, sizeof(buff), file)) {
		ISP_LOG_ERR("can not get the string from the file: %s\n", file_path);
		ret = -1;
		goto READ_PPM_TO_ARRAY_END;
	}

	if (buff[0] != 'P' || buff[1] != '5') {
		ISP_LOG_ERR("Invalid ppm format (must be the P5) while loading %s\n", file_path);
		ret = -1;
		goto READ_PPM_TO_ARRAY_END;
	}

	c = getc(file);
	if (c == '#') {
		while (getc(file) != '\n') {
			;
		}
	}

	// read data's size informatioin
	int width = 0;
	int height = 0;
	unsigned int max_value = 0;

	if (fscanf(file, "%d %d", &width, &height) != 2) {
		ISP_LOG_ERR("Invalid image size, while loading: %s\n", file_path);
		ret = -1;
		goto READ_PPM_TO_ARRAY_END;
	}

	if (width * height != num) {
		ISP_LOG_ERR("array number not match, img size(%d) != array size(%d)\n", width * height, num);
		ret = -1;
		goto READ_PPM_TO_ARRAY_END;
	}

	if (fscanf(file, "%u", &max_value) != 1) {
		ISP_LOG_ERR("Invalid image size, while loading: %s\n", file_path);
		ret = -1;
		goto READ_PPM_TO_ARRAY_END;
	}

	// check max_value depth
	int depth = (int)ceil(log2((double)max_value));

	while (fgetc(file) != '\n');

	int byte0, byte1, byte2, byte3;

	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			for (int c = 0; c < 1; c++) {
				byte0 = byte1 = byte2 = byte3 = 0;
				if (depth > 24) {
					byte3 = fgetc(file);
				}
				if (depth > 16) {
					byte2 = fgetc(file);
				}
				if (depth > 8) {
					byte1 = fgetc(file);
				}
				if (depth > 0) {
					byte0 = fgetc(file);
				}

				*p_array++ = (int)((byte3 << 24) + (byte2 << 16) + (byte1 << 8) + (byte0));


				if (feof(file)) {
					break;
				}
			}
		}
	}
#ifdef UTILS_SAVE_ARRAY_TO_FILE
	if (!is_init_data_dir) {
		system("rm -rf " DATA_DIR "; mkdir " DATA_DIR);
		is_init_data_dir = true;
	}

	size_t log_len = 0;
	size_t fmt_result;

	for (int i = 0; i < num; ++i) {
		if (i == num - 1) {
			fmt_result = snprintf(save_buf + log_len, BUF_SIZE - log_len, "%x", p_array[i]);
		} else {
			if ((i + 1) % 16 == 0) {
				fmt_result = snprintf(save_buf + log_len, BUF_SIZE - log_len, "%x\n", p_array[i]);
			} else {
				fmt_result = snprintf(save_buf + log_len, BUF_SIZE - log_len, "%x, ", p_array[i]);
			}
		}

		log_len += fmt_result;

		if (log_len >= BUF_SIZE) {
			break;
		}
	}

	char *base_name = NULL;
	char *dir_name =  NULL;
	char *p_base_name = NULL;
	char save_file_name[MAX_FILE_NAME_LEN] = {0};

	base_name = isp_basename(file_path);
	dir_name = isp_dirname(file_path);
	p_base_name = isp_basename(dir_name);

	char *p_b = base_name + strlen(base_name);

	while (p_b >= base_name && *p_b != '.') {
		p_b--;
	}

	if (p_b >= base_name) {
		*p_b = '\0';
	}

	snprintf(save_file_name, MAX_FILE_NAME_LEN, "%s/%s-%s_%d.txt", DATA_DIR, p_base_name, base_name, fmt_cnt);

	if (isp_is_file(save_file_name)) {
		snprintf(save_file_name, MAX_FILE_NAME_LEN, "%s/%s-%s_%d", DATA_DIR, p_base_name, base_name, fmt_cnt);
		fmt_cnt++;
	}

	FILE *save_fd = fopen(save_file_name, "w");

	if (save_fd == NULL) {
		ISP_LOG_ERR("Error opening file: %s\n", save_file_name);
		free(base_name);
		free(p_base_name);
		free(dir_name);
		goto READ_PPM_TO_ARRAY_END;
	}
	fwrite(save_buf, sizeof(char), log_len, save_fd);

	free(base_name);
	free(p_base_name);
	free(dir_name);
	fclose(save_fd);

#endif

READ_PPM_TO_ARRAY_END:
	fclose(file);
	return ret;
}

#if 0
int main(int argc, char **argv)
{
	int ret = -1;

	if (argc < 2) {
		printf("Must specify the file path!\n");
		return -1;
	}

	const char *file_path = argv[1];
	unsigned int arr[FILE_ARRAY_NUM];

	//ret = read_file_to_array(file_path, arr, FILE_ARRAY_NUM);
	ret = read_ppm5_to_array(file_path, arr, FILE_ARRAY_NUM);


	for (int i = 0; i < FILE_ARRAY_NUM; ++i) {
		printf("%x,", arr[i]);
	}
	printf("\n");

	return ret;
}
#endif
