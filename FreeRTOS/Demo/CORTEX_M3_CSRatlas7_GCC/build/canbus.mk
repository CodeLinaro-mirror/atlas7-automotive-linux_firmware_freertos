#*****************************************************************************
# canbus.mk - Rules for building the canbus driver
#
# Copyright Cambridge Silicon Radio Limited 2015.
#
#*****************************************************************************
# Virtual Path for Compiler
VPATH += ${DIR_PROJECT}/system/canbus

# Objects for FreeRTOS
OBJS += ${OBJDIR}/CANmod3.o
OBJS += ${OBJDIR}/canbus.o
