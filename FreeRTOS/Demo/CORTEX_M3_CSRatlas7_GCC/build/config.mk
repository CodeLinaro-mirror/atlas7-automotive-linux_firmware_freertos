#*****************************************************************************
# config.mk - Configs of Atlas7 Demo
#
# Copyright Cambridge Silicon Radio Limited 2015.
#
#*****************************************************************************

#
# default shell
#
export SHELL = /bin/bash

#
# project workspace directory
#
export DIR_PROJECT = $(shell pwd -P)

#
# default board name, can be:
#   atlas7ca: atlas7 step-a core board
#   atlas7b: atlas7 step-b core board
#
# to make images for atlas7b:
#   $ make (or make BOARD_VER=atlas7b)
#
export BOARD_VER ?= atlas7b

# is backup image of M3 applicaiton
# offset is 0x10000(1Mb)
# only for step b
export M3_BACKUP ?= no

# need the new EVB SEPCB0838 which support CAN1 and CAN0 wakeup at the same time
# and need the hardware team to re-work the board
export M3_CAN1_WAKUP ?= no

#
# Should we link to GCC libraries?
#
export LIBC_USED ?= NO

#
# only valid in independent mode
# if m3 mode is independent and loader enabled, M3 will load the
# u-boot from QSPI to DDRAM and then on A7 start from DDRAM
#
export M3_LOADER_ENABLE ?= no

# remove unused data and code
export STRIP_UNUSED ?= no

# CAN ERROR interrupt tx abort test
export CAN_ERROR_TX_ABORT_TEST ?= no

#
# initialize variables for compiler
#
INC_DIR=
VPATH=
OBJS=

export SCRIPTS_DIR=${DIR_PROJECT}/scripts
export PXP_ENABLE ?= no
export PIC_ENABLE ?= no
export BENCHMARK_ENABLE ?= no
export FREERTOS_KAS_FW_ENABLE ?= no
export STACK_SZ ?= 0x800
export VECTOR_TBL_SZ ?= 0x300
export GOT_TBL_SZ ?= 0x1000
export DATA_BSS_SZ ?= 0x7000

#
# makedefs - Definitions common to all makefiles.
#
ifeq (${PIC_ENABLE}, yes)
	export PIC_FLAGS=-fpie -pie \
		-mno-pic-data-is-text-relative \
		-mpic-register=r9 -msingle-pic-base -mlong-calls \
		-D __PIC_ENABLE__
endif

ifeq (${BOARD_VER}, atlas7b)
	export BOARD_FLAGS=-D __ATLAS7_STEP_B__
endif

ifeq (${PXP_ENABLE}, yes)
	export PXP_FLAGS=-D __PXP_ENABLE__
endif

#
# add compiler flags for benchmark.
#
ifeq (${BENCHMARK_ENABLE}, yes)
	export BENCHMARK_FLAGS=-fno-inline
endif

include build/makedefs

ifeq ($(M3_CAN1_WAKUP), yes)
CFLAGS += -D__ENABLE_M3_CAN1_WAKUP__
endif

#
# strip the un-used function and data
#
ifeq ($(STRIP_UNUSED),yes)
ifeq (${PIC_ENABLE}, yes)
# in this PIC mode, strip of data is not allowed.
else
AFLAGS += -fdata-sections
CFLAGS += -fdata-sections
endif
AFLAGS += -ffunction-sections
CFLAGS += -ffunction-sections
LDFLAGS+= --gc-sections
endif
