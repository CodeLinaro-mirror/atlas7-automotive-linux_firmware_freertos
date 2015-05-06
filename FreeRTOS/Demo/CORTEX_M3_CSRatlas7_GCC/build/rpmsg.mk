#*****************************************************************************
# rpmsg.mk - Rules for building the rpmsg
#
# Copyright Cambridge Silicon Radio Limited 2015.
#
#*****************************************************************************

# Virtual Path for Compiler
VPATH += ${DIR_PROJECT}/system/rpmsg

# Objects for rpmsg
OBJS += ${COMPILER}/vring.o
OBJS += ${COMPILER}/rproc.o
OBJS += ${COMPILER}/rpmsg.o
OBJS += ${COMPILER}/virtio_can.o