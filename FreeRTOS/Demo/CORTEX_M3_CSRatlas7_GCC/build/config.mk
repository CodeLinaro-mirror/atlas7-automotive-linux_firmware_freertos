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
#   atlas7cb: atlas7 core board
#
# to make images for atlas7cb:
#   $ make (or make BOARD=atlas7cb)
#
export BOARD ?= atlas7cb

#
# Should we link to GCC libraries?
#
export LIBC_USED ?= NO

#
# initialize variables for compiler
#
INC_DIR=
VPATH=
OBJS=

export SCRIPTS_DIR=${DIR_PROJECT}/scripts
export PIC_ENABLE ?= no
export BENCHMARK_ENABLE ?= no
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

ifeq (${BOARD}, atlas7b)
	export BOARD_FLAGS=-D __ATLAS7_STEP_B__
endif

#
# add compiler flags for benchmark.
#
ifeq (${BENCHMARK_ENABLE}, yes)
	export BENCHMARK_FLAGS=-fno-inline
endif

include build/makedefs


