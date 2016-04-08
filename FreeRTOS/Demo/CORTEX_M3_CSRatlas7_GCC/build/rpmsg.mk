#*****************************************************************************
# rpmsg.mk - Rules for building the rpmsg
#
# Copyright Cambridge Silicon Radio Limited 2015.
#
#*****************************************************************************

# Virtual Path for Compiler
VPATH += ${DIR_PROJECT}/system/rpmsg

# Objects for rpmsg
OBJS += ${OBJDIR}/vring.o
OBJS += ${OBJDIR}/rproc.o
OBJS += ${OBJDIR}/rpmsg.o
OBJS += ${OBJDIR}/virtio_can.o