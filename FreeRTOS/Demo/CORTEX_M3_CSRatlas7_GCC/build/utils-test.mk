#*****************************************************************************
# utils-test.mk - Rules for building the test utils
#
# Copyright Cambridge Silicon Radio Limited 2015.
#
#*****************************************************************************

# Add MACROs to CFLAGS
CFLAGS+=-D CONFIG_ENABLE_TEST

# Virtual Path for Compiler
VPATH += ${DIR_PROJECT}/utils/test

# Objects for sysrtc test
CFLAGS+=-D CONFIG_ENABLE_SYSRTC_TEST
OBJS += ${COMPILER}/rtc_test.o

