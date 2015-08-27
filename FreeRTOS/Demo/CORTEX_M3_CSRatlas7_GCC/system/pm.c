/*
 * pm.c - power management for Atlas7
 *
 * Copyright (c) 2015-2016, The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *    * Redistributions of source code must retain the above copyright
 *      notice, this list of conditions and the following disclaimer.
 *
 *    * Redistributions in binary form must reproduce the above
 *      copyright notice, this list of conditions and the following
 *      disclaimer in the documentation and/or other materials provided
 *      with the distribution.
 *
 *    * Neither the name of The Linux Foundation nor the names of its
 *      contributors may be used to endorse or promote products derived
 *      from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 * IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "croutine.h"

/* Library include files. */
#include "soc_irq.h"
#include "core_cm3.h"

/* platform include files */
#include "ctypes.h"
#include "io.h"
#include "utils.h"
#include "debug.h"

#include "soc_ipc.h"
#include "soc_uart.h"
#include "soc_pwrc.h"
#include "soc_pwrc_retain.h"
#include "soc_clkc.h"
#include "soc_memc.h"
#include "soc_timer.h"
#include "soc_sysrtc.h"
#include "soc_iobridge.h"
#include "soc_ioc.h"
#include "soc_uart.h"
#include "pm.h"
#include "soc_gpio.h"
#include "qspi.h"
#include "canbus.h"

#define configSYSTICK_CLOCK_HZ			configCPU_CLOCK_HZ
#define portNVIC_SYSTICK_CTRL_REG		( * ( ( volatile uint32_t * ) 0xe000e010 ) )
#define portNVIC_SYSTICK_LOAD_REG		( * ( ( volatile uint32_t * ) 0xe000e014 ) )
#define portNVIC_SYSTICK_CURRENT_VALUE_REG	( * ( ( volatile uint32_t * ) 0xe000e018 ) )
#define portNVIC_SYSTICK_ENABLE_BIT		( 1UL << 0UL )
#define portNVIC_SYSTICK_COUNT_FLAG_BIT		( 1UL << 16UL )
#define portNVIC_SYSTICK_CLK_BIT		( 1UL << 2UL )

void __on_retain vNoOsDelayTicks(u32 uxTicks)
{
	u32 uxIdx;

	for ( uxIdx = 0; uxIdx < uxTicks; uxIdx++ )
	{
		portNVIC_SYSTICK_LOAD_REG = ( configSYSTICK_CLOCK_HZ / configTICK_RATE_HZ ) - 1UL;
		portNVIC_SYSTICK_CTRL_REG = ( portNVIC_SYSTICK_CLK_BIT | portNVIC_SYSTICK_ENABLE_BIT );
		while ( !( portNVIC_SYSTICK_CTRL_REG & portNVIC_SYSTICK_COUNT_FLAG_BIT ) ) {} ;
		portNVIC_SYSTICK_CTRL_REG = 0;
	}
}

#define RESET_LATCH_FLAG	0x3C1A
#define RESET_LATCH_STANDALONE	0x00BA
int __on_retain pm_check_boot_mode(void)
{
	volatile uint32_t val;
	val = SOC_REG(PWRC_RESET_LATCH_REG);
	/* The Reset Latch is invalid, treat as dependent mode */
	if (val & BIT4)
		return PM_BOOT_INDEPENDENT;
	return PM_BOOT_DEPENDENT;
}

int __on_retain pm_check_wakeup_source(void)
{
	volatile uint32_t val;

	val = iobridge_register_read(A7DA_PWRC_PON_STATUS);

	if (val & PWRC_PON_CAN_BOOT)
		return PM_WAKE_CAN;

	if (val & PWRC_PON_A7_WARM_RST_BOOT) {
		if (val & (PWRC_PON_A7_WARM_RST_BOOT |
			PWRC_PON_M3_WDOG_BOOT |
			PWRC_PON_A7_WDOG_HW_BOOT |
			PWRC_PON_A7_WDOG_SW_BOOT))
			return PM_WAKE_WDOG;

		return PM_WAKE_WARM_BOOT;
	}

	return PM_WAKE_COLD_BOOT;
}

void __on_retain pm_reset_module(u32 val)
{
	iobridge_register_write(A7DA_PWRC_RTC_SW_RSTC_CLR, val);
	iobridge_register_write(A7DA_PWRC_RTC_SW_RSTC_SET, val);
}

void __on_retain pm_clear_wakeup_source(u32 val)
{
	u32 reg = iobridge_register_read(A7DA_PWRC_PON_STATUS);
	reg &= ~val;
	iobridge_register_write(A7DA_PWRC_PON_STATUS, reg);
}

void __on_retain noc_clk_reconnect(void)
{
	iobridge_register_write(A7DA_PWRC_RTC_NOC_PWRCTL_CLR,
					PWRC_NOC_REGI_IDLE_REQ);

	while ((iobridge_register_read(A7DA_PWRC_RTC_NOC_PWRCTL_CLR) &
					PWRC_NOC_REGI_IDLE) != 0);

	iobridge_register_write(A7DA_PWRC_RTC_NOC_PWRCTL_CLR,
					PWRC_NOC_REGT_IDLE_REQ);

	while ((iobridge_register_read(A7DA_PWRC_RTC_NOC_PWRCTL_CLR) &
					PWRC_NOC_REGT_IDLE) != 0);

	iobridge_register_write(A7DA_PWRC_RTC_NOC_PWRCTL_CLR,
					PWRC_NOC_DRAMT_IDLE_REQ);

	while ((iobridge_register_read(A7DA_PWRC_RTC_NOC_PWRCTL_CLR) &
					PWRC_NOC_DRAMT_IDLE) != 0);
}

/* reconnect RTCM's NOC, don't wait for the idle signals to clear. */
static void __on_retain noc_clk_reconnect_and_no_wait(void)
{
	iobridge_register_write(A7DA_PWRC_RTC_NOC_PWRCTL_CLR,
					PWRC_NOC_REGI_IDLE_REQ);

	iobridge_register_write(A7DA_PWRC_RTC_NOC_PWRCTL_CLR,
					PWRC_NOC_REGT_IDLE_REQ);

	iobridge_register_write(A7DA_PWRC_RTC_NOC_PWRCTL_CLR,
					PWRC_NOC_DRAMT_IDLE_REQ);
}

/* disconnect RTCM's NOC */
static void __on_retain noc_clk_disconnect(void)
{
	iobridge_register_write(A7DA_PWRC_RTC_NOC_PWRCTL_SET,
					PWRC_NOC_REGI_IDLE_REQ);

	while (!((iobridge_register_read(A7DA_PWRC_RTC_NOC_PWRCTL_SET)) &
					PWRC_NOC_REGI_IDLE));

	iobridge_register_write(A7DA_PWRC_RTC_NOC_PWRCTL_SET,
					PWRC_NOC_REGT_IDLE_REQ);

	while (!(iobridge_register_read(A7DA_PWRC_RTC_NOC_PWRCTL_SET) &
					PWRC_NOC_REGT_IDLE));

	iobridge_register_write(A7DA_PWRC_RTC_NOC_PWRCTL_SET,
					PWRC_NOC_DRAMT_IDLE_REQ);

	while (!(iobridge_register_read(A7DA_PWRC_RTC_NOC_PWRCTL_SET) &
					PWRC_NOC_DRAMT_IDLE));
}

void pm_enable_can_wakup( u32 type )
{
	switch (type)
	{
	case PM_CAN_PARTIAL:
		iobridge_register_write( A7DA_PWRC_RTC_CAN_CTRL,
				PWRC_CAN_WAKEUP_EN );
		break;
	case PM_CAN_WAKEUP_LISTENER0:
		iobridge_register_write(A7DA_PWRC_RTC_CAN_CTRL,
				PWRC_CAN_LIST0_EN |
				PWRC_CAN_PRE_WAKEUP_CAN0 |
				PWRC_CAN_PRE_WAKEUP_MODE_M3PD |
				PWRC_CAN_WAKEUP_EN);
		break;
	case PM_CAN_WAKEUP_LISTENER1:
		SOC_REG(A7DA_IOCRTC_FUNC_SEL_0_REG_CLR) = 0x7 << 8;
		SOC_REG(A7DA_IOCRTC_FUNC_SEL_0_REG_SET) = 0x2 << 8;
		iobridge_register_write(A7DA_PWRC_RTC_CAN_CTRL,
				PWRC_CAN_LIST1_EN |
				PWRC_CAN_PRE_WAKEUP_CAN1 |
				PWRC_CAN_PRE_WAKEUP_MODE_M3PD |
				PWRC_CAN_WAKEUP_EN);
		break;
	case PM_CAN_WAKEUP_CONTROLLER0:
		iobridge_register_write(A7DA_PWRC_RTC_CAN_CTRL,
				PWRC_CAN_LIST0_EN |
				PWRC_CAN_PRE_WAKEUP_CAN0 |
				PWRC_CAN_WAKEUP_EN);
		break;
	case PM_CAN_WAKEUP_CONTROLLER1:
		iobridge_register_write(A7DA_PWRC_RTC_CAN_CTRL,
				PWRC_CAN_LIST1_EN |
				PWRC_CAN_PRE_WAKEUP_CAN1 |
				PWRC_CAN_CAN0_SEL_TRANSCEIVER_1 |
				PWRC_CAN_WAKEUP_EN);
		break;
	case PM_CAN_WAKEUP_CONTROLLER0_OR_1:
		iobridge_register_write(A7DA_PWRC_RTC_CAN_CTRL,
				PWRC_CAN_LIST0_EN | PWRC_CAN_LIST1_EN |
				PWRC_CAN_PRE_WAKEUP_CAN0 |
				PWRC_CAN_PRE_WAKEUP_CAN1 |
				PWRC_CAN_PRE_WAKEUP_MODE_M3PD |
				PWRC_CAN_WAKEUP_EN);
		break;
	case PM_CAN_WAKEUP_TRANSCEIVER0:
		iobridge_register_write(A7DA_PWRC_RTC_CAN_CTRL,
				PWRC_CAN_PRE_WAKEUP_TRANSCEIVER |
				PWRC_CAN_WAKEUP_EN |
				PWRC_CAN_PRE_WAKEUP_MODE_M3PD);
		vGpioSetDirectionOutput( eGpioRtcm, GPIO_RTC_0, 0 );
		vGpioSetDirectionOutput( eGpioRtcm, GPIO_RTC_2, 1 );
		break;
	case PM_CAN_WAKEUP_TRANSCEIVER1:
		iobridge_register_write(A7DA_PWRC_RTC_CAN_CTRL,
				PWRC_CAN_PRE_WAKEUP_TRANSCEIVER |
				PWRC_CAN_EXT_IRQ_CONNECT_CAN1 |
				PWRC_CAN_WAKEUP_EN |
				PWRC_CAN_CAN0_SEL_TRANSCEIVER_1);
		break;
	default:
		DebugMsg( "can not support such type.\r\n" );
	}
}

void __on_retain m3_wakeup_a7(void)
{
	u32 reg;

	reg = iobridge_register_read(A7DA_PWRC_FSM_M3_CTRL);

	reg &= ~BIT30;	/* clear M3 power off bit */
	reg |= BIT31;	/* set wakeup bit */

	iobridge_register_write(A7DA_PWRC_FSM_M3_CTRL, reg);
}

/* SW_M3_POWER_OFF */
void __on_retain m3_sw_power_off(void)
{
	iobridge_register_write(A7DA_PWRC_FSM_M3_CTRL,
		iobridge_register_read(A7DA_PWRC_FSM_M3_CTRL) | BIT30);
}

void __on_retain wake_up_entry(void)
{
#ifdef __PIC_ENABLE__
	asm volatile(
		"ldr sp, =_stack_top_addr \n\t"
		"ldr r9, =_m3_got_table_addr \n\t"
	);
#else
	asm volatile(
		"ldr sp, =_stack_top_addr \n\t"
	);
#endif

	u32 boot_mode;
	u32 wakeup_src;

	boot_mode = pm_check_boot_mode();
	wakeup_src = pm_check_wakeup_source();
	if (wakeup_src == PM_WAKE_CAN) {
		portCHAR cret;

		/* Clear CAN WAKEUP flag */
		pm_clear_wakeup_source(PWRC_PON_CAN_BOOT);

		/* Call CAN wakeup handler */
		cret = xCanResume();

		/* Noting todo, back to sleep */
		if (cret == PM_WAKEUP_CANBUS_MODE_GOTO_SLEEP) {
			/* Reset CAN listener*/
			pm_reset_module( PWRC_RTC_SW_RESTC_CAN_LIST0_RESET );
			/* Reset Power ON Status Register */
			pm_clear_wakeup_source(0xFFFFFFFF);
			m3_sw_power_off();
		}
		/* Need A7 to support */
		else if (cret == PM_WAKEUP_CANBUS_MODE_WAKEUP_A7 ||
			cret == PM_WAKEUP_CANBUS_MODE_TRIGGER_REARVIEW ||
			(cret == PM_WAKEUP_CANBUS_MODE_WAKEUP_M3 &&
			boot_mode == PM_BOOT_DEPENDENT))
			m3_wakeup_a7();
	}

	if (PM_BOOT_DEPENDENT == boot_mode) {
		while (M3_WAKEUP_FLAG_VALID !=
				clkc_get_m3_wakeup_flag())
			__WFI();
	} else
		vQspiEnableXipFromWakeup();

	asm volatile (
		"mov r3, %0\n\t"
		"orr r3, r3, #1\n\t"
		"bx  r3\n\t"
		:
		:"r"(MEM(PM_ARG_BOOT_ENTRY))
		: "r3"
	);
}

/* power-off without retention */
static void __on_retain start_psaving_and_hibernation(void)
{
	iobridge_register_write(A7DA_PWRC_PDN_CTRL_SET, BIT0);
}

/* power-off with retention */
static void __on_retain start_psaving_and_deep_sleep(void)
{
	iobridge_register_write(A7DA_PWRC_PDN_CTRL_SET, BIT1);
	iobridge_register_write(A7DA_PWRC_PDN_CTRL_SET, BIT0);
}

void __on_retain goto_power_saving_mode(int pm_level)
{
#ifdef CONFIG_ENABLE_CANBUS_DEMO
	CAN_FILTEROBJECT Filter;

	Filter.amr.l = 0xffffffff;
	Filter.acr.l = 0;
	Filter.amcr_d.mask = 0xffff;
	Filter.amcr_d.code = 0;

	xCanSuspend( CAN_PORT0, &Filter, 0 );
#endif

#ifndef __PIC_ENABLE__
	/* save context for wake up */
	extern unsigned long _m3_rom_start_addr;
	MEM(PM_ARG_BOOT_ENTRY) = (ulong)&_m3_rom_start_addr;
#endif

	if (pm_level == PM_DEEP_SLEEP || pm_level == PM_DEEP_SLEEP_M3) {
		/* make ddr enter self-reflesh */
		clkc_set_ddrm_idle();
		memc_set_sleep_state();
	}

	SOC_REG(PWRC_M3_WAKEUP_ADDR) = (u32)wake_up_entry;

	noc_clk_disconnect();

	if (pm_level == PM_HIBERNATION || pm_level == PM_HIBERNATION_M3)
		start_psaving_and_hibernation();
	else
		start_psaving_and_deep_sleep();

	while (iobridge_register_read(A7DA_PWRC_FSM_STATE) !=
					PWRC_FSM_PSAVING_MODE_M3);

	noc_clk_reconnect_and_no_wait();

	/* Reset can listener before sleep */
	pm_reset_module(PWRC_RTC_SW_RESTC_CAN_LIST0_RESET);

	/* Reset Power ON Status Register */
	pm_clear_wakeup_source(0xFFFFFFFF);

	if (pm_level == PM_HIBERNATION ||
			pm_level == PM_DEEP_SLEEP)
		m3_sw_power_off();
}

void __on_retain goto_power_reset_a7(void)
{
	int i;

	SOC_REG(A7DA_CLKC_RSTC_SREFRESN_EN) = 0;

	/* set IO clock to 26MHz  */
	SOC_REG(A7DA_CLKC_I2S_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_USBPHY_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_BTSS_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_RGMII_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_CPU_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_SDPHY01_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_SDPHY23_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_SDPHY45_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_SDPHY67_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_CAN_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_DEINT_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_NAND_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_DISP0_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_DISP1_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_GPU_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_GNSS_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_IO_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_G2D_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_JPENC_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_VDEC_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_GMAC_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_USB_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_KAS_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_SEC_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_SDR_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_VIP_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_NOCD_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_NOCR_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_TPIU_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_TEST_CLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_TRG_REFCLK_SEL) = 0;
	SOC_REG(A7DA_CLKC_MEMPLL_AB_CTRL0) = 0x111;
	SOC_REG(A7DA_CLKC_SYS_CLK_SEL) = 0;

	iobridge_register_write(0x3038, 0x49);

	/* wait for ack */
	while (( iobridge_register_read(0x3038) & 0x1ff) != 0x1ff);

	/* Start reset */
	iobridge_register_write(0x3070, 0x2);

	for(i = 0; i < 1000; i++)
	;
	iobridge_register_write(0x303c, 0x49);

	/* End reset */
	iobridge_register_write(0x306c, 0x2);
	clkc_check_a7_ready_flags();
	/*
	 * Because A7 has been reset, the IO on core domain has been reset too,
	 * in order to continue print debug message on M3, we have to re-initialize
	 * Debug UART here.
	 */
	vUartDeviceReHwInitialize( UART0 );
}

void __on_retain INT_IPC_TRGT2_INIT0_INTR2_Handler(void)
{
	volatile u32 reg;
	u32 event;

	/*
	 * Disable System interrupts,
	 * to avoid intr handlers on DRAM to be run
	 */
	portDISABLE_INTERRUPTS();

	/* read register to clear the interrupt */
	reg = SOC_REG(A7DA_IPC_TRGT2_INIT0_2);

	/* read power management operation code */
	reg = SOC_REG(PWRC_PM_IPC_OPCODE);
	event = reg & PM_IPC_CODE_MASK;

	switch(event) {
	case PM_HIBERNATION:
	case PM_HIBERNATION_M3:
	case PM_DEEP_SLEEP:
	case PM_DEEP_SLEEP_M3:
		DebugMsg("Going to power saving..%d\r\n", event);
		goto_power_saving_mode(event);
		break;

	case PM_RTC_WAKEUP:
		atlas7_m3_rtc_config();
		break;

	case PM_RESET:
		DebugMsg("Going to reset...\r\n");
		goto_power_reset_a7();
		break;

	case PM_FORCE_SHUTDOWN:
		DebugMsg("Going to shutdown...\r\n");
		/* Using hibernation to simulate shutdown */
		goto_power_saving_mode(PM_HIBERNATION);
		break;
	case PM_M3_NOC_DISCONNECT:
		DebugMsg("m3 noc clock disconnect and reconnect.\r\n");
		noc_clk_disconnect();
		noc_clk_reconnect_and_no_wait();
		break;
	default:
		DebugMsg("Unknown Power Management opcode:%d\r\n", reg);
		break;
	}

	portENABLE_INTERRUPTS();
}
