SHELL = /bin/bash
ifeq ($(PARAM_FILE), )
	PARAM_FILE:=../../Makefile.param
	include $(PARAM_FILE)
endif
include $(BUILD_PATH)/.config

SDIR = $(CURDIR)
SRCS = $(wildcard $(SDIR)/*.c)
SRCS += $(wildcard $(SDIR)/../common/*.c)
# VI_UT_MINIMAL=1 (default): pure CVI_VI + SYS/VB, no ISP. patgen runs VI-only.
# VI_UT_MINIMAL=0: patgen+ISP / sensor+ISP / rawreplay+ISP — links ISP_LIBS,
#   compiles vi_ut_isp_helper.c (SAMPLE_ISP_Init). patgen+ISP needs this.
VI_UT_MINIMAL ?= 0
ifeq ($(VI_UT_MINIMAL), 1)
# Minimal build: pure CVI_VI + SYS/VB only. Excludes all ISP-coupled sources
# and overrides rawreplay (rawreplay needs ISP; minimal+rawreplay is invalid).
	CFLAGS += -DVI_UT_MINIMAL=1
	SRCS := $(filter-out $(SDIR)/vi_ut_isp_helper.c, $(SRCS))
	SRCS := $(filter-out $(SDIR)/vi_ut_isp_utils.c, $(SRCS))
	SRCS := $(filter-out $(SDIR)/vi_ut_isp_rawreplayoffline.c, $(SRCS))
else ifeq ($(CV190X_FPGA_RAW_REPLAY), 1)
	CFLAGS += -DCV190X_FPGA_RAW_REPLAY
endif

ISP_LIBS = -lae -lawb -laf -lcvi_ispd2 -lisp -ldl
ifeq ($(OS_TYPE), LINUX)
	ISP_LIBS += -lisp_algo
endif

OBJS = $(SRCS:.c=.o)
DEPS = $(SRCS:.c=.d)

INCS = -I$(MW_INC) -I$(MW_INC)/sensor -I$(MW_PATH)/modules/vi/include/
INCS += -I$(ISP_INC)
INCS += -I$(MW_PATH)/modules/isp/cv190x/isp-daemon2/inc
INCS += -I$(MW_PATH)/modules/isp/cv190x/isp-daemon2/prebuilt/include/cvi_json-c
INCS += -I$(MW_PATH)/modules/isp/algo
INCS += -I$(MW_PATH)/modules/isp/cv190x/isp/src/isp_ctrl
INCS += -I$(MW_PATH)/modules/isp/cv190x/isp/inc
INCS += -I$(SDIR)/../common/
INCS += -I$(SDIR)
TARGET = vi_ut

ifeq ($(OS_TYPE), DUAL_OS)
LIBS += -lvi -lvpss -lsys -lini -lsensor -lgdc -lcvi_bin
else
LIBS = -lvi -lvpss -lcvi_bin -lini -lsns_full -lsensor -lgdc -lsys $(ISP_LIB)
endif

LIBS += $(ISP_LIBS)

ifeq ($(VI_UT_MINIMAL), 1)
# Minimal build: link only libvi + libsys (provides CVI_VB_*/CVI_SYS_*).
LIBS := -lvi -lsys -lsensor -lini
MINIMAL_LINK_DEPS :=
else
MINIMAL_LINK_DEPS := $(MW_LIB)/libsensor.a
endif

EXTRA_CFLAGS += $(INCS)
EXTRA_CFLAGS += -ffunction-sections -fdata-sections

EXTRA_LDFLAGS += -lpthread -lm -latomic -lmipi

ifneq ($(CONFIG_ENABLE_SDK_ASAN), y)
ELFFLAGS += -static
endif

.PHONY : clean all

all : $(TARGET)

$(SDIR)/%.o: $(SDIR)/%.c
	@$(CC) $(DEPFLAGS) $(CFLAGS) $(EXTRA_CFLAGS) -o $@ -c $<
	@echo [$(notdir $(CC))] $(notdir $@)

$(TARGET) : $(OBJS) $(MW_LIB)/libsys.a $(MINIMAL_LINK_DEPS)
	@$(CXX) -o $@ -Wl,--start-group $(OBJS) $(MW_LIB)/libsys.a $(MINIMAL_LINK_DEPS) $(LIBS) -Wl,--end-group $(ELFFLAGS) $(EXTRA_LDFLAGS)
	@echo -e $(BLUE)[LINK]$(END)[$(notdir $(CC))] $(notdir $@)
	@cp $(TARGET) ../auto_test/

clean:
	@rm -f $(OBJS) $(TARGET) $(DEPS)

