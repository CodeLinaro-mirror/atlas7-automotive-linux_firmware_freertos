#*****************************************************************************
# utils-test.mk - Rules for building the test utils
#
# Copyright Cambridge Silicon Radio Limited 2015.
#
#*****************************************************************************

# Add MACROs to CFLAGS
CFLAGS+=-D CONFIG_ENABLE_TEST

# Virtual Path for Compiler
VPATH += ${DIR_PROJECT}/utils/test

# Objects for register access test
CFLAGS+=-D CONFIG_ENABLE_REGOPS_TEST
OBJS += ${COMPILER}/regops_test.o

# Objects for sysrtc test
CFLAGS+=-D CONFIG_ENABLE_SYSRTC_TEST
OBJS += ${COMPILER}/rtc_test.o

# Objects for ipc test
CFLAGS+=-D CONFIG_ENABLE_IPC_TEST
OBJS += ${COMPILER}/ipc_test.o

# Objects for virtio CAN test
CFLAGS+=-D CONFIG_ENABLE_VCAN_TEST
OBJS += ${COMPILER}/virtio_can_test.o

# Objects for pwrc test
CFLAGS+=-D CONFIG_ENABLE_PWRC_TEST
OBJS += ${COMPILER}/pwrc_test.o

# Objects for watchdog test
CFLAGS+=-D CONFIG_ENABLE_WATCHDOG_TEST
OBJS += ${COMPILER}/watchdog_test.o

# Objects for canbus test
CFLAGS+=-D CONFIG_ENABLE_CANBUS_TEST
OBJS += ${COMPILER}/canbus_test_lib.o

# Objects for canbus HF test
CFLAGS+=-D CONFIG_ENABLE_CANBUS_DEMO
OBJS += ${COMPILER}/canbus_demo_lib.o
OBJS += ${COMPILER}/canbus_demo.o

# Objects for canbus HF test
CFLAGS+=-D CONFIG_ENABLE_CANBUS_HF_TEST
OBJS += ${COMPILER}/canbus_hf_test_lib.o
OBJS += ${COMPILER}/canbus_hf_test.o

# Objects for canbus SW test
CFLAGS+=-D CONFIG_ENABLE_CANBUS_SW_TEST
OBJS += ${COMPILER}/canbus_sw_test_lib.o
OBJS += ${COMPILER}/canbus_sw_test_basic.o
OBJS += ${COMPILER}/canbus_sw_test_link.o
OBJS += ${COMPILER}/canbus_sw_test_sst.o
OBJS += ${COMPILER}/canbus_sw_test_error_detect.o
OBJS += ${COMPILER}/canbus_sw_test_debug_mode.o
OBJS += ${COMPILER}/canbus_sw_test.o

# Objects for QSPI test
CFLAGS+=-D CONFIG_ENABLE_QSPI_TEST
OBJS += ${COMPILER}/qspi_test_xip.o
OBJS += ${COMPILER}/qspi_test.o

# Objects for clock test
CFLAGS+=-D CONFIG_ENABLE_CLOCK_TEST
OBJS += ${COMPILER}/m3_clock_test.o
