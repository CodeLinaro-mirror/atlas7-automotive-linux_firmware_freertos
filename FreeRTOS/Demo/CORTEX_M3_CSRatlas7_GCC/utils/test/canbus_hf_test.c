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

#include "CANmod3.h"
#include "canbus.h"

#include "misclib.h"
#include "canbus_hf_test_lib.h"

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


static portBASE_TYPE prvCanBusTranMesTestCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1, *pcParameter2, *pcParameter3, *pcParameter4, *pcParameter5, *pcParameter6;
	BaseType_t xParameter1StringLength, xParameter2StringLength, xParameter3StringLength, xParameter4StringLength, xParameter5StringLength, xParameter6StringLength;
	uint32_t port, mesg_type, id, len;
	int32_t data_high, data_low;
	CAN_MSGOBJECT packet;
	int ret;

	port = mesg_type = id = len = data_high = data_low = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	pcParameter2 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 2, &xParameter2StringLength );
	pcParameter3 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 3, &xParameter3StringLength );
	pcParameter4 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 4, &xParameter4StringLength );
	pcParameter5 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 5, &xParameter5StringLength );
	pcParameter6 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 6, &xParameter6StringLength );

	if( NULL == pcParameter1 && NULL == pcParameter2)
		return 0;

	pcParameter1[ xParameter1StringLength ] = 0x00;
	port = ( uint32_t )strtoul( pcParameter1, NULL, 0 );

	pcParameter2[ xParameter2StringLength ] = 0x00;
	mesg_type = ( uint32_t )strtoul( pcParameter2, NULL, 0 );

	if( NULL != pcParameter3 )
	{
		pcParameter3[ xParameter3StringLength ] = 0x00;
		id = ( uint32_t )strtoul( pcParameter3, NULL, 0 );
	}

	if( NULL != pcParameter4 )
	{
		pcParameter4[ xParameter4StringLength ] = 0x00;
		len = (uint32_t)strtoul(pcParameter4, NULL, 0);
	}

	if( NULL != pcParameter5 )
	{
		pcParameter5[ xParameter5StringLength ] = 0x00;
		data_high = (uint32_t)strtoul(pcParameter5, NULL, 0);
	}

	if( NULL != pcParameter6 )
	{
		pcParameter6[ xParameter6StringLength ] = 0x00;
		data_low = (uint32_t)strtoul(pcParameter6, NULL, 0);
	}

	DebugMsg( "mesage port is %d, type is %d, id is %x, len is %d, data is 0x%x, 0x%x\r\n", port, mesg_type, id, len, data_high, data_low );

	if( mesg_type == 0 )
		packet.rtr = 0;
	else
		packet.rtr = 1;

	if( id & 0x1ffff800)
		packet.ide = 1;
	else
		packet.ide = 0;
	packet.id = id;
	packet.dlc = len;
	packet.dataHigh = data_high;
	packet.dataLow = data_low;
	if( CAN_PORT0 == port )
		ret = can_send_msg(CAN_PORT0, &packet, CAN_SEND_TEST_BUF_NUM);
	else
		ret = can_send_msg(CAN_PORT1, &packet, CAN_SEND_TEST_BUF_NUM);

	if ( CANmod3_OK != ret)
		DebugMsg("send failed, ret is 0x%x \r\n", ret);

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
	char *pcParameter1, *pcParameter2;
	BaseType_t xParameter1StringLength, xParameter2StringLength;
	uint32_t en, cycles;

	en = cycles = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	pcParameter2 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 2, &xParameter2StringLength );
	if(NULL == pcParameter1)
		return 0;

	pcParameter1[ xParameter1StringLength ] = 0x00;
	en = (uint32_t)strtoul(pcParameter1, NULL, 0);
	if(NULL != pcParameter2)
	{
		pcParameter2[ xParameter2StringLength ] = 0x00;
		cycles = (uint32_t)strtoul(pcParameter2, NULL, 0);
	}
	DebugMsg( "en is %d, cycles is %d\r\n", en, cycles );

	if( 0 == cycles )
		cycles = 0xfffffff;

	if( 0 == en )
	{
		can_test_end( CAN_TASK_INDEX_ARB, 0);
	}
	else
	{
		can_arb_start( cycles );
	}
}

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
const CLI_Command_Definition_t *P_CANBUS_RobusTestTest_CLI_Parameter = &xCanbusRobusTestParameter;

static const CLI_Command_Definition_t xCanbusTranMesTestParameter =
{
	"can_tran_mes",
	"\r\ncan_tran_mes <port> <type> <ID> <length> <data1> <data2>\r\n \
	port: 0 - can0; 1 - can1 \r\n \
	type: 0 - data; 1 - remote\r\n",
	prvCanBusTranMesTestCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_TranMesTest_CLI_Parameter = &xCanbusTranMesTestParameter;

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
	"\r\ncan_arb <EN> <Cycles>\r\n \
	EN:1 - start; 0 - end\r\n \
	cycles: 0 - infinite\r\n",
	prvCanBusArbTestCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_ArbTest_CLI_Parameter = &xCanbusArbTestParameter;
