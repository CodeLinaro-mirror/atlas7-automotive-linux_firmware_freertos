/******************************************************************************
 * canbus_interface_test.c - Util for CANBUS interface validation test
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

#include "soc_iobridge.h"

#include "CANmod3.h"
#include "canbus.h"

#include "misclib.h"
#include "canbus_test_lib.h"
#include "canbus_interface_test_lib.h"

enum {
	CAN_CLK_125k = 0,
	CAN_CLK_1M,
};
static portBASE_TYPE prvCanBusHFTestInitCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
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

	DebugMsg( "can hf test %s, clock is %s\r\n",
			( 0 == en ? "stop" : "start" ),
			( 0 == clk ? "125K" : "1M" ) );

	if( 1 == en )
	{
		switch (clk)
		{
		case CAN_CLK_125k:
			if( configCPU_CLOCK_HZ == 192000000 )
				canbus_test_init( CAN_SPEED_48M_125K, CAN_SPEED_48M_125K );
			else
				canbus_test_init( CAN_SPEED_40M_125K, CAN_SPEED_48M_125K );
			break;
		case CAN_CLK_1M:
			if( configCPU_CLOCK_HZ == 192000000 )
				canbus_test_init( CAN_SPEED_48M_1M, CAN_SPEED_48M_1M );
			else
				canbus_test_init( CAN_SPEED_40M_1M, CAN_SPEED_48M_1M );
			break;
		default:
			break;
		}

		canbus_hf_test_start();
	}
	else
		canbus_hf_test_stop();
	return 0;
}

static portBASE_TYPE prvCanBusRobusTestCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1, *pcParameter2, *pcParameter3;
	BaseType_t xParameter1StringLength, xParameter2StringLength, xParameter3StringLength;
	uint32_t en, id, cycle;

	en = id = cycle =0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	pcParameter2 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 2, &xParameter2StringLength );
	pcParameter3 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 3, &xParameter3StringLength );
	if(NULL == pcParameter1)
		return 0;

	pcParameter1[ xParameter1StringLength ] = 0x00;
	en = (uint32_t)strtoul(pcParameter1, NULL, 0);
	if(NULL != pcParameter2)
	{
		pcParameter2[ xParameter2StringLength ] = 0x00;
		id = (uint32_t)strtoul(pcParameter2, NULL, 0);
	}

	if(NULL != pcParameter3)
	{
		pcParameter3[ xParameter3StringLength ] = 0x00;
		cycle = (uint32_t)strtoul(pcParameter3, NULL, 0);
	}

	DebugMsg( "en is %d, id is %d, cycles is %d\r\n", en, id, cycle );
#if 1
	if(0 == en)
	{
		if( 0 == id)
			can_test_end( CAN_TASK_INDEX_ROBUS, CAN_PORT0 );
		else
			can_test_end( CAN_TASK_INDEX_ROBUS, CAN_PORT1 );
	}
	else
	{
		if( cycle == 0)
			cycle = 0xfffffff;
		if( id == 0)
			can_robus_start( CAN_PORT0, cycle );
		else
			can_robus_start( CAN_PORT1, cycle );
	}
#endif
	return 0;
}

static portBASE_TYPE prvCanBusRetranTestCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1, *pcParameter2;
	BaseType_t xParameter1StringLength, xParameter2StringLength;
	uint32_t en, id;

	en = id = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	pcParameter2 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 2, &xParameter2StringLength );
	if(NULL == pcParameter1)
		return 0;

	pcParameter1[ xParameter1StringLength ] = 0x00;
	en = (uint32_t)strtoul(pcParameter1, NULL, 0);
	if(NULL != pcParameter2)
	{
		pcParameter2[ xParameter2StringLength ] = 0x00;
		id = (uint32_t)strtoul(pcParameter2, NULL, 0);
	}
	DebugMsg( "en is %d, id is %d\r\n", en, id );

	if( 0 == en )
	{
		if( 0 == id )
			can_test_end( CAN_TASK_INDEX_ROTRANS, CAN_PORT0 );
		else
			can_test_end( CAN_TASK_INDEX_ROTRANS, CAN_PORT1 );
	}
	else
	{
		if( 0 == id )
			can_retrans_start( CAN_PORT0 );
		else
			can_retrans_start( CAN_PORT1 );
	}
	return 0;
}

static portBASE_TYPE prvCanBusArbTestCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1, *pcParameter2, *pcParameter3;
	BaseType_t xParameter1StringLength, xParameter2StringLength, xParameter3StringLength;
	int en, cycles, ext_id;

	en = cycles = ext_id = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	pcParameter2 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 2, &xParameter2StringLength );
	pcParameter3 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 3, &xParameter3StringLength );
	if(NULL == pcParameter1)
		return 0;

	pcParameter1[ xParameter1StringLength ] = 0x00;
	en = (uint32_t)strtoul(pcParameter1, NULL, 0);
	if(NULL != pcParameter2)
	{
		pcParameter2[ xParameter2StringLength ] = 0x00;
		cycles = (uint32_t)strtoul(pcParameter2, NULL, 0);
	}
	if(NULL != pcParameter3)
	{
		pcParameter3[ xParameter3StringLength ] = 0x00;
		ext_id = (uint32_t)strtoul(pcParameter3, NULL, 0);
	}
	DebugMsg( "en is %d, cycles is %d, %s ID mode\r\n", en, cycles, 1 == ext_id? "extand":"normal" );
	DebugMsg( "id is %d\r\n", ext_id );

	if( 0 == cycles )
		cycles = 0xfffffff;

	if( 0 == en )
	{
		can_test_end( CAN_TASK_INDEX_ARB, 0);
	}
	else
	{
		can_arb_start( cycles, ext_id);
	}
	return 0;
}




CLI_Command_Definition_t xCanbusHFTestInitParameter =
{
	"can_hf_init",
	"\r\ncan_hf_init <en> <clk>\r\n \
	en:	0 - stop \r\n \
		1 - start \r\n \
	clk:	0 - 125K;\r\n \
		1 - 1M \r\n",
	prvCanBusHFTestInitCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_HFTestInit_CLI_Parameter = &xCanbusHFTestInitParameter;

static const CLI_Command_Definition_t xCanbusRobusTestParameter =
{
	"can_robus",
	"\r\ncan_robus <EN> <ID> <Cycles>\r\n \
	EN:1 - start; 0 - end\r\n \
	ID:0 - can0 is tx; 1 - can1 is tx\r\n \
	cycles: 0 - infinite\r\n",
	prvCanBusRobusTestCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_RobusTest_CLI_Parameter = &xCanbusRobusTestParameter;

static const CLI_Command_Definition_t xCanbusRetranTestParameter =
{
	"can_retran",
	"\r\ncan_retran <EN> <ID>\r\n \
	EN:1 - start; 0 - end\r\n \
	ID:0 - can0 is tx; 1 - can1 is tx\r\n",
	prvCanBusRetranTestCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_RetanTest_CLI_Parameter = &xCanbusRetranTestParameter;

static const CLI_Command_Definition_t xCanbusArbTestParameter =
{
	"can_arb",
	"\r\ncan_arb <EN> <Cycles> <ect_id>\r\n \
	EN:1 - start; 0 - end\r\n \
	cycles: 0 - infinite\r\n \
	ext_id: 1 - extend id mode\r\n",
	prvCanBusArbTestCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_ArbTest_CLI_Parameter = &xCanbusArbTestParameter;



