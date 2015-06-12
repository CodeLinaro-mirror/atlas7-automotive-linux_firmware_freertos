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

#
# makedefs - Definitions common to all makefiles.
#
include build/makedefs


