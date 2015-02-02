/******************************************************************************
 * watchdog_test.c - Util for watchdog test
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
/* FreeRTOS include files. */
#include "FreeRTOS.h"

/* FreeRTOS+CLI includes. */
#include "FreeRTOS-Plus-CLI/FreeRTOS_CLI.h"

/* Library include files. */
#include "ctypes.h"
#include "io.h"
#include "debug.h"
#include "soc_irq.h"
#include "soc_timer.h"
#include "core_cm3.h"

static portBASE_TYPE wdgcmd( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{
	int i,j;
	unsigned long value;
	DebugMsg( "start watchdog test\r\n" );

	NVIC_EnableIRQ(INT_TIMER_5_IRQn);
	NVIC_SetPriority(INT_TIMER_5_IRQn, 1);


	SOC_REG(A7DA_TIMER_MATCH_5) = 0x100;
	SOC_REG(A7DA_TIMER_32COUNTER_5_MATCH_NUM) = 0;
	SOC_REG(A7DA_TIMER_COUNTER_5) = 0;

	/*
	 * 0 - Timer match register 5 matches cause an interrupt request.
	 * 1 - Timer match register 5 matches cause a second watchdog count
	 * which will be followed by reset.
	 */
	SOC_REG(A7DA_TIMER_WATCHDOG_EN) = 0;
	/*
	 * generates interrupts if the counter matches the
	 * value of matches register
	 */
	SOC_REG(A7DA_TIMER_32COUNTER_5_CTRL) = BIT16 | BIT1 | BIT0;

	return 0;
}

const CLI_Command_Definition_t wdgParameter =
{
	"wdg",
	"\r\nwdg <...>:\r\n",
	wdgcmd,
	0
};
const CLI_Command_Definition_t *P_WATCHDOG_CLI_Parameter = &wdgParameter;

