SHELL = /bin/bash

include ../module.param
INCS += -I$(UAPI_INC) -I$(KERNEL_INC)
# Fallback: kernel source uapi path for cvi_tpu_ioctl.h when headers not yet installed
INCS += -I$(TOP_DIR)/linux_5.10/drivers/soc/cvitek/include/common/uapi

# Add CFLAGS variable with -O3 optimization
CFLAGS += -O3

TARGET_A = $(MW_LIB)/libsys.a
TARGET_SO = $(MW_LIB)/libsys.so

include ../module.mk