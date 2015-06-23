/******************************************************************************
 * canbus_demo.c - Util for CANBUS demo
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
#include "FreeRTOS_CLI.h"

/* Library include files. */
#include "ctypes.h"
#include "debug.h"

#include "soc_pwrc.h"
#include "soc_iobridge.h"

#include "CANmod3.h"
#include "canbus.h"

#include "misclib.h"

#include "canbus_test_lib.h"
#include "canbus_demo_lib.h"

enum {
	CAN_CLK_125k = 0,
	CAN_CLK_1M,
};
static portBASE_TYPE prvCanBusDemoInitCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1, *pcParameter2, *pcParameter3;
	BaseType_t xParameter1StringLength, xParameter2StringLength, xParameter3StringLength;
	uint32_t en = 0;
	uint32_t can0_clk = 0;
	uint32_t can1_clk = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	pcParameter2 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 2, &xParameter2StringLength );
	pcParameter3 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 3, &xParameter3StringLength );
	if( NULL != pcParameter1 )
	{
		pcParameter1[ xParameter1StringLength ] = 0x00;
		en = (uint32_t)strtoul( pcParameter1, NULL, 0 );
	}

	if( NULL != pcParameter2 )
	{
		pcParameter2[ xParameter2StringLength ] = 0x00;
		can0_clk = (uint32_t)strtoul( pcParameter2, NULL, 0 );
	}

	if( NULL != pcParameter3 )
	{
		pcParameter3[ xParameter3StringLength ] = 0x00;
		can1_clk = (uint32_t)strtoul( pcParameter3, NULL, 0 );
	}

	if( 1 == en )
	{
		DebugMsg( "can init, can0 clock is %s, can1 clock is %s\r\n",
				( CAN_CLK_125k == can0_clk? "125K" : "1M" ),
				( CAN_CLK_125k == can1_clk? "125K" : "1M" ) );

		if( configCPU_CLOCK_HZ == 192000000 )
			canbus_test_init( ( CAN_CLK_125k == can0_clk ? CAN_SPEED_48M_125K : CAN_SPEED_48M_1M ),
					( CAN_CLK_125k == can1_clk ? CAN_SPEED_48M_125K : CAN_SPEED_48M_1M ) );
		else
			canbus_test_init( ( CAN_CLK_125k == can0_clk ? CAN_SPEED_40M_125K : CAN_SPEED_40M_1M ),
					( CAN_CLK_125k == can1_clk ? CAN_SPEED_48M_125K : CAN_SPEED_48M_1M ) );

		canbus_demo_start();
	}
	else
	{
		DebugMsg( "can deinit.\r\n" );
		canbus_demo_stop();
	}

	return 0;
}

CLI_Command_Definition_t xCanbusDemoInitParameter =
{
	"can_demo",
	"\r\ncan_demo <EN> <can0 clk> <can1 clk>\r\n \
	EN: \r\n \
		0 - stop \r\n \
		1 - start \r\n \
	can0 clk: \r\n \
		0 - 125K\r\n \
		1 - 1M \r\n \
	can1 clk: \r\n \
		0 - 125K\r\n \
		1 - 1M \r\n",
	prvCanBusDemoInitCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_DemoInit_CLI_Parameter = &xCanbusDemoInitParameter;
