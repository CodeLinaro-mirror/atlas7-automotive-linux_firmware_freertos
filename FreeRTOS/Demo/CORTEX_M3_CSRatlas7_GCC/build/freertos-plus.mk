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

# Virtual Path for Compiler
VPATH += ${DIR_RTOSPLUS}/FreeRTOS-Plus-CLI

# Objects for FreeRTOS-Plus
OBJS += ${COMPILER}/FreeRTOS_CLI.o
