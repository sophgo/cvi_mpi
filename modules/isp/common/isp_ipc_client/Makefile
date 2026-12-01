SHELL = /bin/bash
ifeq ($(PARAM_FILE), )
	PARAM_FILE:=../../../../Makefile.param
	include $(PARAM_FILE)
endif

include ../../isp.mk

# Only skip compilation when CONFIG_DUAL_OS is not 'y' (or undefined) AND ENABLE_ISP_IPC is 0
# In all other cases, perform compilation
ifneq ($(CONFIG_DUAL_OS), y)
ifeq ($(ENABLE_ISP_IPC), 0)
SKIP_COMPILATION := 1
endif
endif

ifneq ($(SKIP_COMPILATION), 1)

isp_chip_name := $(shell echo $(CHIP_ARCH) | tr A-Z a-z)
ISP_BASE_PATH = $(PWD)/../../$(isp_chip_name)

SRC_DIR = $(PWD)
CLOG_SRC_DIR = $(PWD)/../clog
ISP_IPC_SRC_DIR = $(ISP_BASE_PATH)/isp_dual_os/src
ISP_IPC_PLATFORM_SRC_DIR = $(ISP_BASE_PATH)/../platform/dual_os_linux/src
3A_IPC_SRC_DIR = $(ISP_BASE_PATH)/../algo_dual_os

SRCS = $(wildcard $(SRC_DIR)/*.c)
SRCS += $(wildcard $(CLOG_SRC_DIR)/*.c)
SRCS += $(wildcard $(ISP_IPC_SRC_DIR)/*.c)
SRCS += $(wildcard $(ISP_IPC_SRC_DIR)/module_ctrl/*_param.c)
SRCS += $(ISP_IPC_SRC_DIR)/module_ctrl/isp_module_ctrl_info.c
SRCS += $(wildcard $(ISP_IPC_PLATFORM_SRC_DIR)/*.c)
SRCS += $(wildcard $(3A_IPC_SRC_DIR)/ae/*.c)
SRCS += $(wildcard $(3A_IPC_SRC_DIR)/af/*.c)
SRCS += $(wildcard $(3A_IPC_SRC_DIR)/awb/*.c)

INCS += -I$(MW_INC) -I$(ISP_INC) -I$(KERNEL_INC) -I$(SYS_INC) -I./inc -I./src -I../../algo

TMP_DIR = tmp
OBJS = $(patsubst %.c,$(TMP_DIR)/%.o,$(notdir $(SRCS)))
DEPS = $(patsubst %.c,$(TMP_DIR)/%.d,$(notdir $(SRCS)))
TARGET_A = $(MW_LIB)/libisp_ipc_client.a
TARGET_SO = $(MW_LIB)/libisp_ipc_client.so

LOCAL_CFLAGS = $(INCS)
LOCAL_CFLAGS += -DISP_IPC_CLIENT

LOCAL_CFLAGS += -I$(ISP_BASE_PATH)/isp/inc

.PHONY: clean all cleanall
all: $(TMP_DIR) $(TARGET_A) $(TARGET_SO)

$(TMP_DIR):
	@mkdir -p $(TMP_DIR)

$(TMP_DIR)/%.o: $(SRC_DIR)/%.c
	@$(CC) $(CFLAGS) $(LOCAL_CFLAGS) -MMD -MP -c $< -o $@
	@echo [$(notdir $(CC))] $(notdir $@)

$(TMP_DIR)/%.o: $(CLOG_SRC_DIR)/%.c
	@$(CC) $(CFLAGS) $(LOCAL_CFLAGS) -MMD -MP -c $< -o $@
	@echo [$(notdir $(CC))] $(notdir $@)

$(TMP_DIR)/%.o: $(ISP_IPC_SRC_DIR)/%.c
	@$(CC) $(CFLAGS) $(LOCAL_CFLAGS) -MMD -MP -c $< -o $@
	@echo [$(notdir $(CC))] $(notdir $@)

$(TMP_DIR)/%.o: $(ISP_IPC_SRC_DIR)/module_ctrl/%.c
	@$(CC) $(CFLAGS) $(LOCAL_CFLAGS) -MMD -MP -c $< -o $@
	@echo [$(notdir $(CC))] $(notdir $@)

$(TMP_DIR)/%.o: $(ISP_IPC_PLATFORM_SRC_DIR)/%.c
	@$(CC) $(CFLAGS) $(LOCAL_CFLAGS) -MMD -MP -c $< -o $@
	@echo [$(notdir $(CC))] $(notdir $@)

$(TMP_DIR)/%.o: $(3A_IPC_SRC_DIR)/ae/%.c
	@$(CC) $(CFLAGS) $(LOCAL_CFLAGS) -MMD -MP -c $< -o $@
	@echo [$(notdir $(CC))] $(notdir $@)

$(TMP_DIR)/%.o: $(3A_IPC_SRC_DIR)/af/%.c
	@$(CC) $(CFLAGS) $(LOCAL_CFLAGS) -MMD -MP -c $< -o $@
	@echo [$(notdir $(CC))] $(notdir $@)

$(TMP_DIR)/%.o: $(3A_IPC_SRC_DIR)/awb/%.c
	@$(CC) $(CFLAGS) $(LOCAL_CFLAGS) -MMD -MP -c $< -o $@
	@echo [$(notdir $(CC))] $(notdir $@)

$(TARGET_A): $(OBJS)
	@$(AR) $(ARFLAGS) $@ $(OBJS)
	@echo -e $(YELLOW)[LINK]$(END)[$(notdir $(AR))] $(notdir $@)

$(TARGET_SO): $(OBJS)
	@$(LD) $(LDFLAGS) -o $@ $(OBJS)
	@echo -e $(GREEN)[LINK]$(END)[$(notdir $(LD))] $(notdir $@)

clean:
	@rm -f $(OBJS) $(DEPS) $(TARGET_A) $(TARGET_SO)
	@rm -rf $(TMP_DIR)

-include $(DEPS)

else

.PHONY: clean all cleanall
all:
	@echo "ISP IPC client compilation skipped (CONFIG_DUAL_OS != y AND ENABLE_ISP_IPC = 0)"

clean:
	@echo "ISP IPC client clean skipped (CONFIG_DUAL_OS != y AND ENABLE_ISP_IPC = 0)"

endif
