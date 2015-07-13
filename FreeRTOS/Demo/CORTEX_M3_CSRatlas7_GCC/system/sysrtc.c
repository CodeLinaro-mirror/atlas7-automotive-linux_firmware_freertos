/******************************************************************************
 * sysrtc.c - Driver for Atlas7 sysrtc
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
/* Scheduler include files. */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/* Library include files. */
#include "soc_irq.h"
#include "core_cm3.h"

/* platform include files */
#include "ctypes.h"
#include "io.h"
#include "utils.h"
#include "debug.h"

#include "soc_sysrtc.h"
#include "soc_iobridge.h"

void INT_SYSRTC_ALARM0_Handler(void)
{
	u32 value;

	value = iobridge_register_read(A7DA_SYSRTC_STATUS);
	value |= BIT0;
	iobridge_register_write(A7DA_SYSRTC_STATUS, value);

	DebugMsg("rtc_alarm0 Intr!\r\n");
}


void INT_SYSRTC_ALARM1_Handler(void)
{
	u32 value;

	value = iobridge_register_read(A7DA_SYSRTC_STATUS);
	value |= BIT4;
	iobridge_register_write(A7DA_SYSRTC_STATUS, value);

	DebugMsg("rtc_alarm1 Intr!\r\n");
}

void atlas7_m3_rtc_config(void)
{
	DebugMsg("start sysrtc test\r\n");
	u32 value;

	/* configure the clock switch registers to 0x3 */
	iobridge_register_write(A7DA_SYSRTC_CLK_SWITCH, 0x3);

	/* To generate a 16-Hz divided real-time clock */
	iobridge_register_write(A7DA_SYSRTC_DIV, 0x3FF);

	iobridge_register_write(A7DA_SYSRTC_COUNTER, 0);
	iobridge_register_write(A7DA_SYSRTC_ALARM0, 0x30);

	value = iobridge_register_read(A7DA_SYSRTC_STATUS);
	value |= BIT0;
	iobridge_register_write(A7DA_SYSRTC_STATUS, value);

	/* enable interrupt */
	NVIC_EnableIRQ(INT_SYSRTC_ALARM0_IRQn);
	NVIC_SetPriority(INT_SYSRTC_ALARM0_IRQn, API_SAFE_INTR_PRIO_0);

	/* enable the RTC alarm0 interrupt */
	iobridge_register_write(A7DA_SYSRTC_STATUS, BIT2);

	DebugMsg("end sysrtc test\r\n");
}
