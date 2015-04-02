/******************************************************************************
 * pm.c - power management for Atlas7
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/

/* Scheduler include files. */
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
#include "soc_pwrc.h"
#include "soc_pwrc_retain.h"
#include "soc_clkc.h"
#include "soc_memc.h"
#include "soc_timer.h"
#include "soc_iobridge.h"
#include "pm.h"
#include "canbus.h"

extern unsigned long _m3_rom_start_addr;

void __on_spram noc_clk_reconnect(void)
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
static void __on_spram noc_clk_reconnect_and_no_wait(void)
{
	iobridge_register_write(A7DA_PWRC_RTC_NOC_PWRCTL_CLR,
					PWRC_NOC_REGI_IDLE_REQ);

	iobridge_register_write(A7DA_PWRC_RTC_NOC_PWRCTL_CLR,
					PWRC_NOC_REGT_IDLE_REQ);

	iobridge_register_write(A7DA_PWRC_RTC_NOC_PWRCTL_CLR,
					PWRC_NOC_DRAMT_IDLE_REQ);
}

/* disconnect RTCM's NOC */
static void __on_spram noc_clk_disconnect(void)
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

static void __on_spram m3_wakeup_a7(void)
{
	u32 reg;

	reg = iobridge_register_read(A7DA_PWRC_FSM_M3_CTRL);

	reg &= ~BIT30;	/* clear M3 power off bit */
	reg |= BIT31;	/* set wakeup bit */

	iobridge_register_write(A7DA_PWRC_FSM_M3_CTRL, reg);
}

/* SW_M3_POWER_OFF */
static void __on_spram m3_sw_power_off(void)
{
	iobridge_register_write(A7DA_PWRC_FSM_M3_CTRL,
		iobridge_register_read(A7DA_PWRC_FSM_M3_CTRL) | BIT30);
}

/* power-off without retention */
static void __on_spram start_psaving_and_hibernation(void)
{
	iobridge_register_write(A7DA_PWRC_PDN_CTRL_SET, BIT0);
}

/* power-off with retention */
static void __on_spram start_psaving_and_deep_sleep(void)
{
	iobridge_register_write(A7DA_PWRC_PDN_CTRL_SET, BIT1);
	iobridge_register_write(A7DA_PWRC_PDN_CTRL_SET, BIT0);
}

void __on_spram goto_power_saving_mode(int pm_level)
{
	/*
	 * Disable System interrupts,
	 * to avoid intr handlers on DRAM to be run
	 */
	portDISABLE_INTERRUPTS();

#ifndef __M3_INDEPENDENT__
	/*
	 * If current context is running in Process Mode,
	 * the SP link to the SP_PROCESS, this STACK is
	 * allocated from HEAP, it maybe in DDRAM, so we
	 * have to Switch SP to SP_MAIN, Because SP_MAIN
	 * link to SPRAM.
	 *
	 * We never return from this function, so we drop
	 * all data in STACK.
	 */
	asm volatile("ldr sp, =_stack_top_addr");
#endif

	if (pm_level == PM_DEEP_SLEEP) {
		/* make ddr enter self-reflesh */
		clkc_set_ddrm_idle();
		memc_set_sleep_state();
	}

	SOC_REG(PWRC_M3_WAKEUP_ADDR) = &_m3_rom_start_addr;

	noc_clk_disconnect();

	if (pm_level == PM_HIBERNATION)
		start_psaving_and_hibernation();
	else
		start_psaving_and_deep_sleep();

	while (iobridge_register_read(A7DA_PWRC_FSM_STATE) !=
					PWRC_FSM_PSAVING_MODE_M3);

	noc_clk_reconnect_and_no_wait();

	m3_sw_power_off();
}

void __on_spram canbus_goto_power_saving_mode(int pm_level)
{
	/*
	 * Disable System interrupts,
	 * to avoid intr handlers on DRAM to be run
	 */
	portDISABLE_INTERRUPTS();

#ifndef __M3_INDEPENDENT__
	/*
	 * If current context is running in Process Mode,
	 * the SP link to the SP_PROCESS, this STACK is
	 * allocated from HEAP, it maybe in DDRAM, so we
	 * have to Switch SP to SP_MAIN, Because SP_MAIN
	 * link to SPRAM.
	 *
	 * We never return from this function, so we drop
	 * all data in STACK.
	 */
	asm volatile("ldr sp, =_stack_top_addr");
#endif

	if (pm_level == PM_DEEP_SLEEP) {
		/* make ddr enter self-reflesh */
		clkc_set_ddrm_idle();
		memc_set_sleep_state();
	}

	SOC_REG(PWRC_M3_WAKEUP_ADDR) = (int)CAN_Resume;

	noc_clk_disconnect();

	if (pm_level == PM_HIBERNATION)
		start_psaving_and_hibernation();
	else
		start_psaving_and_deep_sleep();

	while (iobridge_register_read(A7DA_PWRC_FSM_STATE) !=
					PWRC_FSM_PSAVING_MODE_M3);

	noc_clk_reconnect_and_no_wait();

	m3_sw_power_off();
}
void INT_IPC_TRGT2_INIT0_INTR2_Handler(void)
{
	volatile u32 reg;

	/* read register to clear the interrupt */
	reg = SOC_REG(A7DA_IPC_TRGT2_INIT0_2);

	/* read power management operation code */
	reg = SOC_REG(PWRC_PM_IPC_OPCODE);
	switch(reg) {
	case PM_HIBERNATION:
		DebugMsg("Going to hibernation...\n");
		goto_power_saving_mode(PM_HIBERNATION);
		break;

	case PM_DEEP_SLEEP:
		DebugMsg("Going to deep sleep...\n");
		goto_power_saving_mode(PM_DEEP_SLEEP);
		break;

	case PM_RESET:
		DebugMsg("Going to reset...\n");
		break;

	case PM_FORCE_SHUTDOWN:
		DebugMsg("Going to shutdown...\n");
		/* Using hibernation to simulate shutdown */
		goto_power_saving_mode(PM_HIBERNATION);
		break;

	default:
		DebugMsg("Unknown Power Management opcode:%d\n", reg);
		break;
	}
}
