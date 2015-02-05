#*****************************************************************************
# utils.mk - Rules for building the utils
#
# Copyright Cambridge Silicon Radio Limited 2015.
#
#*****************************************************************************

# Objects for utils misc libary
VPATH += ${DIR_PROJECT}/utils
OBJS += ${COMPILER}/misclib.o

# config file for cli
include build/utils-cli.mk

# config file for test utils
include build/utils-test.mk
