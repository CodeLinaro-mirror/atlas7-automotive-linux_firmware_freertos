#*****************************************************************************
# system.mk - Rules for building the system code
#
# Copyright Cambridge Silicon Radio Limited 2015.
#
#*****************************************************************************

# Add MACROs to CFLAGS
CFLAGS+=-D CONFIG_SYSRTC_IO_BRIDGE -D CONFIG_PWRC_IO_BRIDGE

# Virtual Path for Compiler
VPATH += ${DIR_PROJECT}/system

# Objects for device drivers
OBJS += ${COMPILER}/atlas7_port.o
OBJS += ${COMPILER}/handler.o
OBJS += ${COMPILER}/sysrtc.o
OBJS += ${COMPILER}/pm.o
OBJS += ${COMPILER}/timer.o
OBJS += ${COMPILER}/uart.o
OBJS += ${COMPILER}/gpio.o
OBJS += ${COMPILER}/iobridge.o
OBJS += ${COMPILER}/qspi.o
OBJS += ${COMPILER}/kas_keyhole.o
OBJS += ${COMPILER}/tsadc.o
OBJS += ${COMPILER}/cache.o
OBJS += ${COMPILER}/gpt.o
OBJS += ${COMPILER}/pinctrl.o
OBJS += ${COMPILER}/ddr.o
OBJS += ${COMPILER}/loader.o
OBJS += ${COMPILER}/pulsec.o
	
ifeq (${M3_MODE}, independent)
ifeq (${M3_LOADER_ENABLE}, yes)
	CFLAGS+=-D__M3_LOADER_ENABLE__ 
endif
endif
