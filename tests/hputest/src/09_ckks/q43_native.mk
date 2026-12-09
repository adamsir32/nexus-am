# Build from tests/hputest, with Q43_DATA pointing at the Linux delivery's build/q43.
ROOT := $(CURDIR)
NAME := 09_04_q43_bootstrap
export LINKNAN_HPU_IT := 1
DST_DIR := $(Q43_OUT)/obj
BINARY := $(Q43_OUT)/$(NAME)
SRCS := $(ROOT)/src/09_ckks/09_04_q43_bootstrap.c $(ROOT)/runtime/native/wait.c \
        $(ROOT)/runtime/native/image.c $(ROOT)/src/common/hpu_irq.c
INC_DIR += $(ROOT)/include $(Q43_OUT)/include $(Q43_DATA)
CFLAGS += -Wall -Wextra -Werror -ffunction-sections -fdata-sections -DHPU_NATIVE_IRQ=1 \
          -DHPU_LOG_LEVEL=1 -DWAIT_CYCLES=2500000000ULL -DLINKNAN_HPU_IT=1 -include hpu/log.h
include $(AM_HOME)/Makefile.app
