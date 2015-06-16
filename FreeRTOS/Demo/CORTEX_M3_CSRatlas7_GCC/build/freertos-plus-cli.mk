#******************************************************************************
# freertos-plus-cli.mk - Rules for building the FreeRTOS Plus CLI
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

# Virtual Path for Compiler
VPATH += ${DIR_RTOSPLUS}/FreeRTOS-Plus-CLI

# CLI Include Directories
INC_DIR += -I ${DIR_RTOSPLUS}/FreeRTOS-Plus-CLI

# Objects for FreeRTOS-Plus-CLI
OBJS += ${COMPILER}/FreeRTOS_CLI.o
