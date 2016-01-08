#*****************************************************************************
# freertos.mk - Rules for building the FreeRTOS kernel
#
# Copyright Cambridge Silicon Radio Limited 2015.
#
#*****************************************************************************

#
# FreeRTOS Source Directories
#
DIR_RTOS = $(shell readlink -f ${DIR_PROJECT}/../../Source)
DIR_RTOS_COMMON = $(shell readlink -f ${DIR_PROJECT}/../Common)
DIR_RTOS_PORTABLE = ${DIR_RTOS}/portable

# Include Directories
INC_DIR += -I ${DIR_RTOS}/include
INC_DIR += -I ${DIR_RTOS_PORTABLE}/GCC/ARM_CM3

# Virtual Path for Compiler
VPATH += ${DIR_RTOS}
VPATH += ${DIR_RTOS_PORTABLE}/GCC/ARM_CM3
VPATH += ${DIR_RTOS_PORTABLE}/MemMang

# Objects for FreeRTOS
OBJS += ${COMPILER}/list.o
OBJS += ${COMPILER}/queue.o
OBJS += ${COMPILER}/tasks.o
OBJS += ${COMPILER}/croutine.o
OBJS += ${COMPILER}/heap_4.o
OBJS += ${COMPILER}/event_groups.o
OBJS += ${COMPILER}/timers.o
