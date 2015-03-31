/******************************************************************************
 * main.c - The main function of Atlas7 Demo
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
#include "io.h"
#include "utils.h"
#include "qspi.h"

#include "soc_clkc.h"
#include "soc_timer.h"
#include "soc_uart.h"
#include "soc_gpio.h"
#include "soc_pwrc_retain.h"

#include "debug.h"

#define RESET_LATCH_FLAG	0x3C1A
#define RESET_LATCH_STANDALONE	0x00BA
void check_and_boost_indep_mode(void)
{
	volatile unsigned int val;

	val = SOC_REG(PWRC_RESET_LATCH_REG);
	/* The Reset Latch is invalid, treat as dependent mode */
	if ((val >> 16) != RESET_LATCH_FLAG ||
		(val & 0xFFFF) == 0)
		return;

	qspi_boost();
}

/*-----------------------------------------------------------*/
/* if configUSE_IDLE_HOOK == 1, IDLE will call this function*/
void vApplicationIdleHook( void )
{
	/* The co-routines are executed in the idle task using the idle task
	hook. */
	for( ;; )
	{
		vCoRoutineSchedule();
	}
}

/*-----------------------------------------------------------*/
extern unsigned int Vectors;
/*-----------------------------------------------------------*/
void prvSetupHardware( void )
{
	/* boost QSPI in independent mode */
	check_and_boost_indep_mode();

	/* IPC need this clk */
	clkc_enable_audmscm_nocr();

	/* OTP need this clk */
	clkc_enable_gnssm_io();

	/* IOCTOP & TIMER need this clk */
	clkc_enable_audmscm_io();

	/* enable ioc_top */
	clkc_enable_ioc_top_io();

	/* enable timer */
	clkc_enable_timer_io();

	/* Write Vector table to SCB */
	SCB->VTOR = (unsigned int)(&Vectors);

	/* set priority grouping */
	NVIC_SetPriorityGrouping(0x0);

	/* Setup IPC interrupts' priority */
	NVIC_SetPriority(INT_IPC_TRGT2_INIT0_INTR1_IRQn, 0x1);
	NVIC_SetPriority(INT_IPC_TRGT2_INIT0_INTR2_IRQn, 0x1);
	NVIC_SetPriority(INT_IPC_TRGT2_INIT1_INTR1_IRQn, 0x1);
	NVIC_SetPriority(INT_IPC_TRGT2_INIT1_INTR2_IRQn, 0x1);
	NVIC_SetPriority(INT_IPC_TRGT2_INIT3_INTR1_IRQn, 0x1);
	NVIC_SetPriority(INT_IPC_TRGT2_INIT3_INTR2_IRQn, 0x1);

	/* enable ipc irq from m3 side */
	NVIC_EnableIRQ(INT_IPC_TRGT2_INIT0_INTR1_IRQn);
	NVIC_EnableIRQ(INT_IPC_TRGT2_INIT0_INTR2_IRQn);
	NVIC_EnableIRQ(INT_IPC_TRGT2_INIT1_INTR1_IRQn);
	NVIC_EnableIRQ(INT_IPC_TRGT2_INIT1_INTR2_IRQn);
	NVIC_EnableIRQ(INT_IPC_TRGT2_INIT3_INTR1_IRQn);
	NVIC_EnableIRQ(INT_IPC_TRGT2_INIT3_INTR2_IRQn);

	/* tell A7, M3 is ready */
	clkc_set_m3_ready_flags();
#if 0
	/* Wait A7 ready */
	clkc_check_a7_ready_flags();
#endif

	/* clear flag register */
	clkc_clr_m3_ready_flags();
	clkc_clr_a7_ready_flags();

	atlas7_gpio_rtcm_init();
	atlas7_uart_init(configCLI_BAUD_RATE, configSOC_IO_CLK);
}

void enable_icache(void)
{
	/*
	 * enable icache to avoid QSPI XIP BUGS
	 * http://jira.zoran.com/browse/AV-194
	 * http://jira.zoran.com/browse/AV-54
	 */
	REG(0x2000A004) = 0x01;
	while(REG(0x2000A004));
	REG(0x2000A000) = 0x01;
	__asm("ISB");
}

void Main(void)
{
	/* Setup the ports used by the demo and the clock. */
	prvSetupHardware();

	DebugMsg("FreeRTOS main entry\r\n");

	vTaskRemoteprocCreate();

	vUARTCommandConsoleStart( mainUART_COMMAND_CONSOLE_STACK_SIZE,
				mainUART_COMMAND_CONSOLE_TASK_PRIORITY );
	vRegisterSampleCLICommands();

	/* Start the scheduler running the tasks and co-routines just created. */
	vTaskStartScheduler();

	/* Should not get here unless we did not have enough memory to start the
	scheduler. */
	while ( 1 );
}
