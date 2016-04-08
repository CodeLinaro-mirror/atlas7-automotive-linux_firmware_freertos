#*****************************************************************************
# Makefile - Rules for building the driver library and examples
#
# Copyright Cambridge Silicon Radio Limited 2015.
#
#*****************************************************************************

# Demo Project Target
TARGET?=RTOSDemo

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

CFLAGS+=${INC_DIR}

SCATTER_${TARGET}=${OBJDIR}/CM3_CSRatlas7.lds

#
# The default rule, which causes init to be built.
#

all:	${COMPILER}			\
		${OBJDIR}			\
		${SCATTER_${TARGET}}			\
		${COMPILER}/${TARGET}.axf
#
# The rule build bootloader recover and wakeup firmware
#
brw:
	@(cd bootloader;make all)
	@(cd recover;make all)
	@(cd recover/tool-util;make all)
	@(cd wakeup;make all)


#
# The rule to clean out all the build products
#

clean:
	@rm -rf ${COMPILER} ${wildcard *.bin} ${TARGET}.axf ${wildcard *.lds}
	
cleanall:clean
	@(cd bootloader;make clean)
	@(cd recover;make clean)
	@(cd recover/tool-util;make clean)
	@(cd wakeup;make clean)

#
# The rule to create the target directory
#
${SCATTER_${TARGET}}:
	@bash ${SCRIPTS_DIR}/lds.gen $@
	
${OBJDIR}:
	@mkdir -p $@

${COMPILER}:	
	@mkdir -p $@

${COMPILER}/${TARGET}.axf: ${INIT_OBJS} ${OBJS} ${LIBS}

ENTRY_${TARGET}=Reset_Handler

#
#
# Include the automatically generated dependency files.
#
-include ${wildcard ${OBJDIR}/*.d} __dummy__





