#*****************************************************************************
# Makefile - Rules for building the driver library and examples
#
# Copyright Cambridge Silicon Radio Limited 2015.
#
#*****************************************************************************

# Demo Project Target
TARGET=RTOSDemo

#
#include the project config file
#
include build/config.mk

# config file for boot
include build/boot.mk

# config file for FreeRTOS
include build/freertos.mk

# config file for FreeRTOS-Plus
include build/freertos-plus.mk

# config file for system resource
include build/system.mk

# config file for canbus
include build/canbus.mk

# config file for rpmsg
include build/rpmsg.mk

# config file for utils
include build/utils.mk

# config file for main
include build/main.mk

ifeq (${M3_TEST_ENABLE}, "yes")
	CFLAGS+=-D __M3_TEST_ENABLE__
	LD_POSTFIX=_test
endif

ifeq (${M3_MODE}, "independent")
	CFLAGS+=-D __M3_INDEPENDENT__
	SCATTER_RTOSDemo=m3_independent${LD_POSTFIX}.ld
else
	SCATTER_RTOSDemo=m3_dependent${LD_POSTFIX}.ld
endif

CFLAGS+=${INC_DIR}

#
# The default rule, which causes init to be built.
#
all: ${COMPILER}           \
     ${COMPILER}/${TARGET}.axf \

#
# The rule to clean out all the build products
#

clean:
	@rm -rf ${COMPILER} ${wildcard *.bin} ${TARGET}.axf

#
# The rule to create the target directory
#
${COMPILER}:
	@mkdir ${COMPILER}

${COMPILER}/${TARGET}.axf: ${INIT_OBJS} ${OBJS} ${LIBS}

ENTRY_${TARGET}=Reset_Handler

#
#
# Include the automatically generated dependency files.
#
-include ${wildcard ${COMPILER}/*.d} __dummy__





