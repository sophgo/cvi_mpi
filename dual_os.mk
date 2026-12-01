SHELL = /bin/bash

UAPI_LINK = modules/uapi
MSG_LINK = modules/msg

.PHONY: all prepare unprepare

all: prepare 3rdparty module sample_app

prepare:
	@if [ ! -e "$(UAPI_LINK)" ]; then \
		echo "[ERROR] uapi headers not found: '$(UAPI_LINK)' does not exist or is a broken symlink."; \
		exit 1; \
	fi
	@if [ ! -e "$(MSG_LINK)" ]; then \
		echo "[ERROR] msg headers not found: '$(MSG_LINK)' does not exist or is a broken symlink."; \
		exit 1; \
	fi
	@cp -f $(MW_SNS_INC)/sensor_cfg/*.h include
	@cp -f modules/cipher/include/*.h include
	@cp -f modules/efuse/include/*.h include
	@mkdir -p include/isp/
	@cp -rf modules/isp/include/$(chip_arch)/*.h include/isp/
	@cp -rf modules/isp/$(chip_arch)/isp-daemon2/inc/cvi_ispd2.h include/isp

unprepare:
	@rm -rf include/isp
	@rm -rf lib/3rd/libcvi_json-c.a
	@rm -rf lib/tiny
