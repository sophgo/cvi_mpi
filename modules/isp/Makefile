.PHONY: clean all prepare_header
.SILENT: clean all prepare_header

include isp.mk

all: prepare_header
	if [ "$(wildcard $(isp_chip_dir))" != "" ]; then cd $(isp_chip_dir) ; $(MAKE) all || exit 1; fi;
	if [ "$(OS_TYPE)" = "LINUX" ]; then cd $(ISP_PATH);mkdir -p build;cd build;cmake ../;make -j || exit 1; fi;

clean:
	if [ "$(wildcard $(isp_chip_dir))" != "" ]; then cd $(isp_chip_dir) ; $(MAKE) clean || exit 1; fi;
	if [ "$(OS_TYPE)" = "LINUX" ]; then cd "$(ISP_PATH)" && rm -rf build; fi;

prepare_header:
	@cp -f include/$(isp_chip_dir)/*.h $(MW_INC)/isp/
ifeq ($(OS_TYPE), DUAL_OS)
	@cp -r include/$(isp_chip_dir) $(ALIOS_MW_DIR)/include/isp/
endif
