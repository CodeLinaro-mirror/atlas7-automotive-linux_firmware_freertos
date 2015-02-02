/******************************************************************************
 * rtc_test.c - Test utils for Atlas7 SYSRTC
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
#include "debug.h"
#include "soc_sysrtc.h"

static portBASE_TYPE rtccmd( char *pcWriteBuffer,
			size_t xWriteBufferLen,
			const char *pcCommandString )
{
	atlas7_m3_rtc_config();
	return 0;
}


const CLI_Command_Definition_t rtcParameter =
{
	"rtc",
	"\r\nrtc <...>:\r\n",
	rtccmd,
	0
};
const CLI_Command_Definition_t *P_RTC_CLI_Parameter = &rtcParameter;
