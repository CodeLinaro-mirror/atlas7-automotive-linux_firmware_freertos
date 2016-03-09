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
CFLAGS+=-D CONFIG_ENABLE_VIRTIO_CAN_TIME_TEST
CFLAGS+=-D CONFIG_VIRTIO_CAN_TIME_TEST_ID=0x100
OBJS += ${COMPILER}/canbus_test_lib.o

# Objects for canbus basic cli interface
CFLAGS+=-D CONFIG_ENABLE_CANBUS_BASIC_TEST
OBJS += ${COMPILER}/canbus_basic_cli.o

# Objects for canbus demo
CFLAGS+=-D CONFIG_ENABLE_CANBUS_DEMO
OBJS += ${COMPILER}/canbus_demo_lib.o
OBJS += ${COMPILER}/canbus_demo.o

# Objects for canbus interface test
CFLAGS+=-D CONFIG_ENABLE_CANBUS_INTERFACE_TEST
OBJS += ${COMPILER}/canbus_interface_test_lib.o
OBJS += ${COMPILER}/canbus_interface_test.o

# Objects for canbus SW test
CFLAGS+=-D CONFIG_ENABLE_CANBUS_CORE_TEST
OBJS += ${COMPILER}/canbus_core_test_lib.o
OBJS += ${COMPILER}/canbus_core_test_basic.o
OBJS += ${COMPILER}/canbus_core_test_link.o
OBJS += ${COMPILER}/canbus_core_test_sst.o
OBJS += ${COMPILER}/canbus_core_test_error_detect.o
OBJS += ${COMPILER}/canbus_core_test_debug_mode.o
OBJS += ${COMPILER}/canbus_core_test.o

# Objects for canbus KPI test
CFLAGS+=-D CONFIG_ENABLE_CANBUS_KPI_TEST
OBJS += ${COMPILER}/canbus_load_test.o

# Objects for QSPI test
CFLAGS+=-D CONFIG_ENABLE_QSPI_TEST
OBJS += ${COMPILER}/qspi_test_xip.o
OBJS += ${COMPILER}/qspi_test.o

CFLAGS+=-D CONFIG_ENABLE_TSADC_TEST
OBJS += ${COMPILER}/tsadc_test.o

# Objects for clock test
CFLAGS+=-D CONFIG_ENABLE_CLOCK_TEST
OBJS += ${COMPILER}/m3_clock_test.o

# Objects for clock test
CFLAGS+=-D CONFIG_ENABLE_GPIO_TEST
OBJS += ${COMPILER}/gpio_test.o

# Objects for GPT access test
CFLAGS+=-D CONFIG_ENABLE_GPT_TEST
OBJS += ${COMPILER}/gpt_test.o

# Objects for CACHE test
CFLAGS+=-D CONFIG_ENABLE_CACHE_TEST
OBJS += ${COMPILER}/cache_test.o

ifeq (${BENCHMARK_ENABLE}, yes)
# Objects for dhrystone benchmark test
CFLAGS+=-D CONFIG_BENCHMARK_TEST
OBJS += ${COMPILER}/dhry_1.o
OBJS += ${COMPILER}/dhry_2.o
endif

# Objects for AES test
CFLAGS+=-D CONFIG_ENABLE_AES_TEST
OBJS += ${COMPILER}/aes_io.o

# Objects for NTFW test
CFLAGS+=-D CONFIG_ENABLE_NOC_NTFW_TEST
OBJS += ${COMPILER}/noc_ntfw_test.o

# Objects for uboot loader test
CFLAGS+=-D CONFIG_ENABLE_LOADER_TEST
OBJS += ${COMPILER}/loader_test.o

# Objects for pulse counter test
CFLAGS+=-D CONFIG_ENABLE_PULSEC_TEST
OBJS += ${COMPILER}/pulsec_test.o

# CAN ERROR TX ABORT TEST ENABLE
ifeq (${CAN_ERROR_TX_ABORT_TEST},yes)
CFLAGS+=-D ENABLE_CAN_ERROR_TX_ABORT_TEST
endif

