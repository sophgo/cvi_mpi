ifeq ($(PARAM_FILE), )
	PARAM_FILE:=../../Makefile.param
	include $(PARAM_FILE)
endif

isp_chip_dir := $(shell echo $(CHIP_ARCH) | tr A-Z a-z)

ENABLE_ISP_IPC = 1
ISP_RECEIVE_IPC_CMD = 1

ifeq ($(OS_TYPE), DUAL_OS)
	ENABLE_ISP_IPC = 0
	ISP_RECEIVE_IPC_CMD = 0
	ALIOS_MW_DIR = $(TOP_DIR)/cvi_alios/components/cvi_mmf_sdk/cvi_middleware
	SYS_INC = $(ALIOS_MW_DIR)/cvi_mw_sys/include
	VI_INC = $(ALIOS_MW_DIR)/cvi_mw_vi/include
	UAPI_INC = $(ALIOS_MW_DIR)/uapi/
else
	UAPI_INC = $(MW_PATH)/modules/uapi
	SYS_INC = $(MW_PATH)/modules/sys/platform/linux
	VI_INC = $(MW_PATH)/modules/vi/platform/linux
endif

ISP_PATH = $(MW_PATH)/modules/isp

INCS += -I$(UAPI_INC) -I$(SYS_INC) -I$(VI_INC) -I$(OSAL_INC)
INCS += -I$(MW_INC) -I$(ISP_INC)
INCS += -I$(ISP_PATH)/algo
INCS += -I$(ISP_PATH)/common/clog
INCS += -I$(ISP_PATH)/common/isp_ipc_server
INCS += -I$(ISP_PATH)/platform/linux/inc
INCS += -I$(ISP_PATH)/$(isp_chip_dir)/include
INCS += -I$(ISP_PATH)/$(isp_chip_dir)/isp/inc
INCS += -I$(ISP_PATH)/$(isp_chip_dir)/isp/src

INCS += -I$(ISP_PATH)/$(isp_chip_dir)/isp/src/module_ctrl
INCS += -I$(ISP_PATH)/$(isp_chip_dir)/isp/src/isp_ctrl
INCS += -I$(ISP_PATH)/$(isp_chip_dir)/isp_algo/inc

ifeq ($(OS_TYPE), DUAL_OS)
INCS += -I$(MW_PATH)/modules/msg
INCS += -I$(MW_PATH)/modules/sys/platform/dual_os
endif

CFLAGS += -DCHIP_ARCH_CV190X -D__CV190X__

ifeq ($(ENABLE_ISP_IPC),1)
	CFLAGS += -DENABLE_ISP_IPC
endif

ifeq ($(ISP_RECEIVE_IPC_CMD),1)
	CFLAGS += -DISP_RECEIVE_IPC_CMD
endif
