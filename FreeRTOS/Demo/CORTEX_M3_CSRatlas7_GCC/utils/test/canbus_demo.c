/******************************************************************************
 * canbus_hf_test.c - Util for HaiFa team (interface validation) CANBUS test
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

#include "soc_pwrc.h"
#include "soc_iobridge.h"

#include "CANmod3.h"
#include "canbus.h"

#include "misclib.h"
#include "canbus_demo_lib.h"

enum {
	CAN_CLK_125k = 0,
	CAN_CLK_1M,
};
static portBASE_TYPE prvCanBusDemoInitCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1, *pcParameter2;
	BaseType_t xParameter1StringLength, xParameter2StringLength;
	uint32_t en = 0;
	uint32_t clk = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	pcParameter2 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 2, &xParameter2StringLength );
	if(NULL != pcParameter1)
	{
		pcParameter1[ xParameter1StringLength ] = 0x00;
		en = (uint32_t)strtoul(pcParameter1, NULL, 0);
	}

	if(NULL != pcParameter2)
	{
		pcParameter2[ xParameter2StringLength ] = 0x00;
		clk = (uint32_t)strtoul(pcParameter2, NULL, 0);
	}

	DebugMsg( "can %s, clock is %s\r\n",
			( 0 == en? "deinit" : "init" ),
			( 0 == clk? "125K" : "1M" ) );
	if( 1 == en )
	{
		switch (clk)
		{
		case CAN_CLK_125k:
			canbus_demo_start( CAN_SPEED_40M_125K, CAN_SPEED_48M_125K );
			break;
		case CAN_CLK_1M:
			canbus_demo_start( CAN_SPEED_40M_1M, CAN_SPEED_48M_1M );
			break;
		default:
			break;
		}
	}
	else
		canbus_demo_stop();
	return 0;
}

CLI_Command_Definition_t xCanbusDemoInitParameter =
{
	"can_demo",
	"\r\ncan_demo <EN> <clk>\r\n \
	EN:	0 - stop \r\n \
		1 - start \r\n \
	clk:	0 - 125K\r\n \
		1 - 1M \r\n",
	prvCanBusDemoInitCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_DemoInit_CLI_Parameter = &xCanbusDemoInitParameter;
