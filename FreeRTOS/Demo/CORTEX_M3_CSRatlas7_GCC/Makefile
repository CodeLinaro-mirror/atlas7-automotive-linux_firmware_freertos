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

SCATTER_${TARGET}=CM3_CSRatlas7-${TARGET}.lds


image: ${COMPILER}           		\
	   ${SCATTER_${TARGET}}			\
       ${COMPILER}/${TARGET}.axf


#
# The default rule, which causes init to be built.
#
all:
	@rm -f ${COMPILER}/*.d ${COMPILER}/*.o; 								\
		make image TARGET=freertos-dep

	@rm -f ${COMPILER}/*.d ${COMPILER}/*.o; 								\
		make image M3_MODE=independent TARGET=freertos-ind

ifeq (${BOARD_VER}, atlas7b)
	@rm -f ${COMPILER}/*.d ${COMPILER}/*.o; 								\
		make image M3_MODE=independent TARGET=freertos-ind-bak M3_BACKUP=yes 

	@rm -f ${COMPILER}/*.d ${COMPILER}/*.o; 								\
		make image M3_MODE=independent M3_LOADER_ENABLE=yes TARGET=freertos-ind-a7boot
endif
	@echo
	@echo "  >> list of image"
	@ls -l ${COMPILER}/*.bin


#
# The rule to clean out all the build products
#

clean:
	@rm -rf ${COMPILER} ${wildcard *.bin} ${TARGET}.axf ${wildcard *.lds}

#
# The rule to create the target directory
#
${SCATTER_${TARGET}}:
	@bash ${SCRIPTS_DIR}/lds.gen $@
	
${COMPILER}:
	@mkdir ${COMPILER}
	

${COMPILER}/${TARGET}.axf: ${INIT_OBJS} ${OBJS} ${LIBS}

ENTRY_${TARGET}=Reset_Handler

#
#
# Include the automatically generated dependency files.
#
-include ${wildcard ${COMPILER}/*.d} __dummy__





