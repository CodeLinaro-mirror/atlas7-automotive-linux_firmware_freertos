#*****************************************************************************
# system.mk - Rules for building the system code
#
# Copyright Cambridge Silicon Radio Limited 2015.
#
#*****************************************************************************

# Add MACROs to CFLAGS
CFLAGS+=-D CONFIG_SYSRTC_IO_BRIDGE -D CONFIG_PWRC_IO_BRIDGE
CFLAGS+=-DCONFIG_ARCH_ATLAS7

# Virtual Path for Compiler
VPATH += ${DIR_PROJECT}/system

# Objects for device drivers
OBJS += ${OBJDIR}/atlas7_port.o
OBJS += ${OBJDIR}/handler.o
OBJS += ${OBJDIR}/sysrtc.o
OBJS += ${OBJDIR}/pm.o
OBJS += ${OBJDIR}/timer.o
OBJS += ${OBJDIR}/uart.o
OBJS += ${OBJDIR}/gpio.o
OBJS += ${OBJDIR}/iobridge.o
OBJS += ${OBJDIR}/qspi.o
OBJS += ${OBJDIR}/kas_keyhole.o
OBJS += ${OBJDIR}/tsadc.o
OBJS += ${OBJDIR}/cache.o
OBJS += ${OBJDIR}/gpt.o
OBJS += ${OBJDIR}/pinctrl.o
OBJS += ${OBJDIR}/pulsec.o
OBJS += ${OBJDIR}/ddr.o
OBJS += ${OBJDIR}/loader.o

ifeq (${M3_MODE}, independent)
ifeq (${M3_LOADER_ENABLE}, yes)
	CFLAGS+=-D __M3_LOADER_ENABLE__ 
endif
endif

ifeq ($(TINY_LOADER_USED), yes)
	CFLAGS+=-D__M3_TINY_LOADER_USED__
	AFLAGS+=-D__M3_TINY_LOADER_USED__
endif
