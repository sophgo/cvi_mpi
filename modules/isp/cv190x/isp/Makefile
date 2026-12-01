SHELL = /bin/bash
ifeq ($(PARAM_FILE), )
	PARAM_FILE := $(MW_PATH)/Makefile.param
	include $(PARAM_FILE)
endif
include ../../isp.mk

TMP_FOLDER = $(PWD)/tmp

ISP_SDIR = $(PWD)/src
MODULE_CTRL_SDIR = $(ISP_SDIR)/module_ctrl
CLOG_SDIR = $(PWD)/../../common/clog
IPC_SDIR = $(PWD)/../../common/isp_ipc_server
PLAT_SDIR = $(PWD)/../../platform/linux/src

ISP_SRCS = $(wildcard $(ISP_SDIR)/*.c)
MODULE_CTRL_SRCS = $(wildcard $(MODULE_CTRL_SDIR)/*.c)
CLOG_SRCS = $(wildcard $(CLOG_SDIR)/*.c)
ifeq ($(ENABLE_ISP_IPC), 1)
IPC_SRCS = $(wildcard $(IPC_SDIR)/*.c)
else
IPC_SRCS =
endif
PLAT_SRCS = $(wildcard $(PLAT_SDIR)/*.c)

ISP_OBJS = $(patsubst $(ISP_SDIR)/%.c, $(TMP_FOLDER)/%.o, $(ISP_SRCS))
MODULE_CTRL_OBJS = $(patsubst $(MODULE_CTRL_SDIR)/%.c, $(TMP_FOLDER)/%.o, $(MODULE_CTRL_SRCS))
CLOG_OBJS = $(patsubst $(CLOG_SDIR)/%.c, $(TMP_FOLDER)/%.o, $(CLOG_SRCS))
ifeq ($(ENABLE_ISP_IPC), 1)
IPC_OBJS = $(patsubst $(IPC_SDIR)/%.c, $(TMP_FOLDER)/%.o, $(IPC_SRCS))
else
IPC_OBJS =
endif
PLAT_OBJS = $(patsubst $(PLAT_SDIR)/%.c, $(TMP_FOLDER)/%.o, $(PLAT_SRCS))

ISP_DEPS = $(patsubst $(ISP_SDIR)/%.c, $(TMP_FOLDER)/%.d, $(ISP_SRCS))
MODULE_DEPS = $(patsubst $(MODULE_CTRL_SDIR)/%.c, $(TMP_FOLDER)/%.d, $(MODULE_CTRL_SRCS))
CLOG_DEPS = $(patsubst $(CLOG_SDIR)/%.c, $(TMP_FOLDER)/%.d, $(CLOG_SRCS))
ifeq ($(ENABLE_ISP_IPC), 1)
IPC_DEPS = $(patsubst $(IPC_SDIR)/%.c, $(TMP_FOLDER)/%.d, $(IPC_SRCS))
else
IPC_DEPS =
endif
PLAT_DEPS = $(patsubst $(PLAT_SDIR)/%.c, $(TMP_FOLDER)/%.d, $(PLAT_SRCS))

SRCS = $(ISP_SRCS) $(MODULE_CTRL_SRCS) $(CLOG_SRCS) $(IPC_SRCS) $(PLAT_SRCS)
OBJS = $(ISP_OBJS) $(MODULE_CTRL_OBJS) $(CLOG_OBJS) $(IPC_OBJS) $(PLAT_OBJS)
DEPS = $(ISP_DEPS) $(MODULE_CTRL_DEPS) $(CLOG_DEPS) $(IPC_DEPS) $(PLAT_DEPS)

TARGET_A = $(MW_LIB)/libisp.a
TARGET_SO = $(MW_LIB)/libisp.so

LOCAL_CFLAGS = $(INCS) -std=gnu11
LOCAL_LDFLAGS =

LOCAL_CFLAGS += -DISP_COMMIT=\"$(shell git rev-parse --short HEAD)\"
LOCAL_CFLAGS += -DISP_GERRIT=\"$(shell git log -n1 | grep Reviewed-on | tail -n1 | sed "s/.*\///g")\"

.PHONY: clean all cleanall sdk_release
.SILENT: check_kernel_dependence update_isp_version cppcheck

ifeq ($(ISP_SRC_RELEASE),1)
all: update_isp_version $(TARGET_A) $(TARGET_SO) sdk_release
else
all: update_isp_version $(TARGET_A) $(TARGET_SO)
endif

$(TMP_FOLDER)/%.o: $(ISP_SDIR)/%.c | $(TMP_FOLDER)
	@$(CC) $(CFLAGS) $(LOCAL_CFLAGS) -c $< -o $@
	@echo [$(notdir $(CC))] $(notdir $@)

$(TMP_FOLDER)/%.o: $(MODULE_CTRL_SDIR)/%.c | $(TMP_FOLDER)
	@$(CC) $(CFLAGS) $(LOCAL_CFLAGS) -c $< -o $@
	@echo [$(notdir $(CC))] $(notdir $@)

$(TMP_FOLDER)/%.o: $(CLOG_SDIR)/%.c | $(TMP_FOLDER)
	@$(CC) $(CFLAGS) $(LOCAL_CFLAGS) -c $< -o $@
	@echo [$(notdir $(CC))] $(notdir $@)

ifeq ($(ENABLE_ISP_IPC), 1)
$(TMP_FOLDER)/%.o: $(IPC_SDIR)/%.c | $(TMP_FOLDER)
	@$(CC) $(CFLAGS) $(LOCAL_CFLAGS) -c $< -o $@
	@echo [$(notdir $(CC))] $(notdir $@)
endif

$(TMP_FOLDER)/%.o: $(PLAT_SDIR)/%.c | $(TMP_FOLDER)
	@$(CC) $(CFLAGS) $(LOCAL_CFLAGS) -c $< -o $@
	@echo [$(notdir $(CC))] $(notdir $@)

$(TARGET_A): $(OBJS)
	@$(AR) $(ARFLAGS) $@ $(OBJS)
	@echo -e $(YELLOW)[LINK]$(END)[$(notdir $(AR))] $(notdir $(TARGET_A))

$(TARGET_SO): $(OBJS)
	@$(LD) $(LDFLAGS) $(LOCAL_LDFLAGS) -o $@ --start-group $(OBJS) --end-group
	@echo -e $(GREEN)[LINK]$(END)[$(notdir $(LD))] $(notdir $(TARGET_SO))

$(TMP_FOLDER):
	@echo "Create $(TMP_FOLDER) for object file"
	-@mkdir -p $(TMP_FOLDER)
clean:
	@rm -f $(OBJS) $(DEPS) $(TARGET_A) $(TARGET_SO)

cleanall: clean
	@rm -rf $(TMP_FOLDER)

check_kernel_dependence:
	# get kernel commit id in last 6 month
	git -C ../../../linux-linaro-stable log --since=6.month | grep -E '^commit .{40}' | sed -e 's/^commit //g' | sed -e 's/\s*//g' >kernel-commit-id.list
	# get dependent kernel id in middleware in last 1 month
	git log --since=1.month | grep -E "kernel-commit-id:" | sed -e 's/^\s*kernel-commit-id:\s*//g' | sed -e 's/\s*//g' >dependent-commit-id.list
	#cat t | grep -E "kernel-commit-id:" | sed -e 's/^\s*kernel-commit-id:\s*//g' | sed -e 's/\s*//g' >dependent-commit-id.list
	# check all dependent kernel id
	cat dependent-commit-id.list | while read -r line; do \
		if grep -Fxq $$line kernel-commit-id.list; \
			then echo "kernel commit id $$line exist"; \
			else echo "can't find kernel commit id $$line" && exit 1 ; \
		fi; \
	done
	rm kernel-commit-id.list
	rm dependent-commit-id.list

update_isp_version:
	@mkdir -p $(PWD)/inc
	$(eval date := $(shell git log -n1 --date=format:'%Y-%m-%d' --pretty=format:'%cd'))
	$(eval chid := $(shell git log -n1 -- $(PWD) | grep Change-Id: | sed 's/^.*Change-Id: //g' | cut -c1-7))
	$(eval cmid := $(shell git log -n1 --pretty=format:'%h' -- $(PWD)))
	echo "#define ISP_VERSION \"T(${date}), V(${chid}, ${cmid})\"" > $(PWD)/inc/isp_version.h

sdk_release: update_isp_version
	-@rm -rf $(TMP_FOLDER)
	-@mv Makefile.sdk_release Makefile

cppcheck:
	@cppcheck --enable=all --quiet --template='{file},{line},{severity},{id}:{message}' -I ../../include/$(shell echo $(MW_VER)) -I ./inc -I ./src algo/ src/ 2>cppcheck_output.txt
	@python3 $(MW_PATH)/tool/cppcheckparser/cppcheckparser.py --input cppcheck_output.txt --output cppcheck_output.xlsx

-include $(DEPS)
