include $(BUILD_PATH)/.config

.PHONY: clean all code_gen rst_gen
.SILENT: clean all cppcheck code_gen rst_gen

ISP_BASE_PATH = $(PWD)/..
ISP_COMMON_DIR = $(ISP_BASE_PATH)/common
ISP_3A_DIR = $(ISP_BASE_PATH)/algo
ISP_3A_DUAL_OS_DIR = $(ISP_BASE_PATH)/algo_dual_os

# dual os BIG core build isp_ipc, algo_ipc
all:
ifeq ($(CONFIG_DUAL_OS), y)
	@cd isp_dual_os; $(MAKE) -j$(shell nproc) all;
	@cd isp_algo_dual_os; $(MAKE) -j$(shell nproc) all;
	@cd $(ISP_3A_DUAL_OS_DIR); $(MAKE) -j$(shell nproc) all;
else
	@cd isp; $(MAKE) -j$(shell nproc) all;
	@cd isp_algo; $(MAKE) -j$(shell nproc) all;
	@cd $(ISP_3A_DIR); $(MAKE) -j$(shell nproc) all;
endif
	@cd $(ISP_COMMON_DIR)/toolJsonGenerator; ./generate_toolJson.sh $(shell echo $(CHIP_ARCH) | tr A-Z a-z)
	@cd isp-daemon2; $(MAKE) -j$(shell nproc); $(MAKE) install;
	@cd $(ISP_COMMON_DIR)/raw_replay; $(MAKE) -j$(shell nproc) all;
	@cd $(ISP_COMMON_DIR)/raw_replay_offline; $(MAKE) -j$(shell nproc) all;
	@cd $(ISP_COMMON_DIR)/raw_dump; $(MAKE) -j$(shell nproc) all;
	@cd $(ISP_COMMON_DIR)/isp_ipc_client; $(MAKE) -j$(shell nproc) all;

code_gen:
	@cd $(ISP_COMMON_DIR)/code_gen && \
	python3 module_param_parse.py && \
	python3 code_operator.py && \
	python3 gen_module_api_test.py --out-dir $(TOP_DIR)/isp-tool-daemon/isp_test/api_test && \
	cd $(PWD)
	@cd $(TOP_DIR)/isp-tool-daemon && \
	if git status | grep "api_test" -q; then \
		echo -e "\033[1;91mNotice:\nisp-tool-daemon's isp_test has been modified. Remember to commit its code in $(TOP_DIR)/isp-tool-daemon!\n\033[0m"; \
	fi

rst_gen:
	@cd $(ISP_COMMON_DIR)/code_gen && \
	python3 gen_phobos3_module_rst.py

cppcheck:
	@cppcheck --enable=all --quiet --template='{file},{line},{severity},{id}:{message}' -I../include/cv190x -I./isp/inc -I./isp_algo/inc isp/src/ isp_algo/src/ 2>cppcheck_output.txt
	@python3 $(MW_PATH)/tool/cppcheckparser/cppcheckparser.py --input cppcheck_output.txt --output cppcheck_output.xlsx

clean:
ifeq ($(CONFIG_DUAL_OS), y)
	@cd isp_dual_os; $(MAKE) clean;
	@cd isp_algo_dual_os; $(MAKE) clean;
	@cd $(ISP_3A_DUAL_OS_DIR); $(MAKE) clean;
else
	@cd isp; $(MAKE) clean;
	@cd isp_algo; $(MAKE) clean;
	@cd $(ISP_3A_DIR); $(MAKE) clean;
endif
	@cd isp-daemon2; $(MAKE) clean;
	@cd $(ISP_COMMON_DIR)/raw_replay; $(MAKE) clean;
	@cd $(ISP_COMMON_DIR)/raw_replay_offline; $(MAKE) clean;
	@cd $(ISP_COMMON_DIR)/raw_dump; $(MAKE) clean;
	@cd $(ISP_COMMON_DIR)/isp_ipc_client; $(MAKE) clean;
