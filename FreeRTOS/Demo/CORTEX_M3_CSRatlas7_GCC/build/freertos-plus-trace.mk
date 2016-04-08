#******************************************************************************
# freertos-plus-trace.mk - Rules for building the FreeRTOS Plus Trace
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
VPATH += ${DIR_RTOSPLUS}/FreeRTOS-Plus-Trace

# Trace Include Directories
INC_DIR += -I ${DIR_RTOSPLUS}/FreeRTOS-Plus-Trace/Include

# Additional CFLAGS
CFLAGS+=-D configENABLE_FREERTOS_PLUS_TRACE

# Objects for FreeRTOS-Plus-Trace
OBJS += ${OBJDIR}/trcBase.o
OBJS += ${OBJDIR}/trcHardwarePort.o
OBJS += ${OBJDIR}/trcKernel.o
OBJS += ${OBJDIR}/trcKernelPort.o
OBJS += ${OBJDIR}/trcUser.o
