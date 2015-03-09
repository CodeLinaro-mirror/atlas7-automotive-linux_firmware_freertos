/******************************************************************************
 * canbus_sw_test.c - Util for software team (core validation) CANBUS test
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
/* Scheduler include files. */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

/* FreeRTOS+CLI includes. */
#include "FreeRTOS-Plus-CLI/FreeRTOS_CLI.h"

/* Library include files. */
#include "ctypes.h"
#include "debug.h"

#include "misclib.h"
#include "canbus_sw_test_lib.h"
#include "canbus_sw_test_basic.h"

static portBASE_TYPE prvCanBusSWBasicTestCommand( char *pcWriteBuffer,
		size_t xWriteBufferLen, const char *pcCommandString )
{
	DebugMsg( "start basic test\r\n" );
	canbus_sw_test_basic_init();
	canbus_basic_start();
	return 0;
}

CLI_Command_Definition_t xCanbusSWBasicTestParameter =
{
	"can_basic",
	"\r\ncan_basic: can basic test\r\n",
	prvCanBusSWBasicTestCommand,
	0
};
const CLI_Command_Definition_t *P_CANBUS_SW_BasicTest_CLI_Parameter = &xCanbusSWBasicTestParameter;
