#******************************************************************************
# freertos-plus.mk - Rules for building the FreeRTOS Plus
#
# Copyright (c) 2014 Cambridge Silicon Radio Limited, a CSR plc group company
#
# Software License Agreement
#
# THIS SOFTWARE IS PROVIDED "AS IS".  NO WARRANTIES, WHETHER EXPRESS, IMPLIED
# OR STATUTORY, INCLUDING, BUT NOT LIMITED TO, IMPLIED WARRANTIES OF
# MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE APPLY TO THIS SOFTWARE.
# CSR SHALL NOT, IN ANY CIRCUMSTANCES, BE LIABLE FOR SPECIAL, INCIDENTAL, OR
# CONSEQUENTIAL DAMAGES, FOR ANY REASON WHATSOEVER.
#
#*****************************************************************************

#
# FreeRTOS-Plus Source Directories
#
DIR_RTOSPLUS = $(shell readlink -f ${DIR_PROJECT}/../../../FreeRTOS-Plus/Source)

# Include Directories
INC_DIR += -I ${DIR_RTOSPLUS}

# config file for FreeRTOS-Plus CLI
include build/freertos-plus-cli.mk

ifeq (${M3_TRACE_ENABLE}, yes)
# config file for FreeRTOS-Plus Trace
include build/freertos-plus-trace.mk
endif
