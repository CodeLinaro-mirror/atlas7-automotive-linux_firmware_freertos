/******************************************************************************
 * timer.c - Timer driver for Atlas7 M3 core
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#include "ctypes.h"
#include "debug.h"
#include "io.h"
#include "soc_timer.h"

static u32 s_timeout_value;
static u32 s_timer_start_point;

void __on_retain us_wait(u32 us)
{
	u32 target = os_get_current_tick() + us + 1;
	while (os_get_current_tick() < target);
}

/* microsecond  */
void set_timeout(u32 us)
{
	s_timer_start_point = os_get_current_tick();
	s_timeout_value = s_timer_start_point+us+1;
}

/* microsecond  */
u32 get_spend_time(void)
{
	return os_get_current_tick() - s_timer_start_point;
}


u32 is_timeout(void)
{
	if(os_get_current_tick() < s_timeout_value)
		return 0;
	return 1;
}

uint32_t ulGetRunTimeCounterValue( void )
{
	return os_get_current_tick();
}

void INT_TIMER_5_Handler(void)
{
	SOC_REG(A7DA_TIMER_INTR_STATUS) = BIT5;
	SOC_REG(A7DA_TIMER_WATCHDOG_STATUS) = 1;
	DebugMsg( "handler:end watchdog test\r\n" );
}
