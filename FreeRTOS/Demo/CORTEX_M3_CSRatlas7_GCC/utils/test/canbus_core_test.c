/******************************************************************************
 * canbus_core_test.c - Util for CANBUS core validation test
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

#include "misclib.h"
#include "canbus.h"
#include "canbus_test_lib.h"
#include "canbus_core_test_basic.h"
#include "canbus_core_test_link.h"
#include "canbus_core_test_sst.h"
#include "canbus_core_test_error_detect.h"
#include "canbus_core_test_debug_mode.h"

static portBASE_TYPE prvCanBusCoreBasicTestCommand( char *pcWriteBuffer,
		size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1;
	BaseType_t xParameter1StringLength;
	uint32_t en = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	if( NULL != pcParameter1 )
	{
		pcParameter1[ xParameter1StringLength ] = 0x00;
		en = ( uint32_t )strtoul( pcParameter1, NULL, 0 );
	}

	DebugMsg( "%s canbus basic test\r\n", ( 0 == en ? "stop" : "start" ) );
	if( 0 == en)
		canbus_core_test_basic_stop();
	else
	{
		if( configCPU_CLOCK_HZ == 192000000 )
			canbus_test_init( CAN_SPEED_48M_125K, CAN_SPEED_48M_125K );
		else
			canbus_test_init( CAN_SPEED_40M_125K, CAN_SPEED_48M_125K );
		canbus_core_test_basic_start();
	}

	return 0;
}

static portBASE_TYPE prvCanBusCoreLinkTestCommand( char *pcWriteBuffer,
	size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1, *pcParameter2;
	BaseType_t xParameter1StringLength, xParameter2StringLength;
	uint32_t num;
	uint32_t en = 0;

	num = 32;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	pcParameter2 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 2, &xParameter2StringLength );
	if( NULL != pcParameter1 )
	{
		pcParameter1[ xParameter1StringLength ] = 0x00;
		en = ( uint32_t )strtoul( pcParameter1, NULL, 0 );
	}
	if( NULL != pcParameter2 )
	{
		pcParameter2[ xParameter2StringLength ] = 0x00;
		num = ( uint32_t )strtoul( pcParameter2, NULL, 0 );
	}

	DebugMsg( "%s basic link test, basic number is %d.\r\n",
			( 0 == en ? "stop" : "start" ), num );
	if( 0 == en )
		canbus_core_test_link_stop();
	else
		canbus_core_test_link_start( num );
	return 0;
}

static portBASE_TYPE prvCanBusCoreSSTTestCommand( char *pcWriteBuffer,
	size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1;
	BaseType_t xParameter1StringLength;
	uint32_t en = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	if( NULL != pcParameter1 )
	{
		pcParameter1[ xParameter1StringLength ] = 0x00;
		en = ( uint32_t )strtoul( pcParameter1, NULL, 0 );
	}

	DebugMsg( "%s sst test\r\n", ( 0 == en ? "stop" : "start" ) );
	if( 0 == en)
		canbus_core_test_sst_stop();
	else
	{
		if( configCPU_CLOCK_HZ == 192000000 )
			canbus_test_init( CAN_SPEED_48M_125K, CAN_SPEED_48M_125K );
		else
			canbus_test_init( CAN_SPEED_40M_125K, CAN_SPEED_48M_125K );
		canbus_core_test_sst_start();
	}
	return 0;
}

enum {
	CAN_CORE_ERROR_DETECT_STOP = 0,
	CAN_CORE_ERROR_DETECT_ARB,
	CAN_CORE_ERROR_DETECT_SST,
	CAN_CORE_ERROR_DETECT_RX_MESSAGE_LOST,
};
static portBASE_TYPE prvCanBusCoreErrorDetectTestCommand( char *pcWriteBuffer,
	size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1;
	BaseType_t xParameter1StringLength;
	uint32_t type;

	type = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	if( NULL != pcParameter1 )
	{
		pcParameter1[ xParameter1StringLength ] = 0x00;
		type = ( uint32_t )strtoul( pcParameter1, NULL, 0 );
	}

	DebugMsg( "%s canbus error detect test, type is %d.\r\n",
			(CAN_CORE_ERROR_DETECT_STOP == type ? "stop" : "start" ), type );
	switch (type)
	{
	case CAN_CORE_ERROR_DETECT_STOP:
		canbus_core_test_error_detect_stop();
		break;
	case CAN_CORE_ERROR_DETECT_ARB:
		if( configCPU_CLOCK_HZ == 192000000 )
			canbus_test_init( CAN_SPEED_48M_125K, CAN_SPEED_48M_125K );
		else
			canbus_test_init( CAN_SPEED_40M_125K, CAN_SPEED_48M_125K );
		canbus_core_test_error_detect_start();
		canbus_core_test_error_detect_arb_start();
		break;
	case CAN_CORE_ERROR_DETECT_SST:
		if( configCPU_CLOCK_HZ == 192000000 )
			canbus_test_init( CAN_SPEED_48M_125K, CAN_SPEED_48M_125K );
		else
			canbus_test_init( CAN_SPEED_40M_125K, CAN_SPEED_48M_125K );
		canbus_core_test_error_detect_start();
		canbus_core_test_error_detect_sst_start();
		break;
	case CAN_CORE_ERROR_DETECT_RX_MESSAGE_LOST:
		if( configCPU_CLOCK_HZ == 192000000 )
			canbus_test_init( CAN_SPEED_48M_125K, CAN_SPEED_48M_125K );
		else
			canbus_test_init( CAN_SPEED_40M_125K, CAN_SPEED_48M_125K );
		canbus_core_test_error_detect_start();
		canbus_core_test_overload_detect_start();
		break;
	default:
		DebugMsg( "cannot support such type.\r\n" );
		return 0;
	}
	return 0;
}

enum {
	CAN_CLK_125k = 0,
	CAN_CLK_1M,
};
static portBASE_TYPE prvCanBusCoreDebugModeTestInitCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1;
	BaseType_t xParameter1StringLength;
	uint32_t en = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	if(NULL != pcParameter1)
	{
		pcParameter1[ xParameter1StringLength ] = 0x00;
		en = (uint32_t)strtoul(pcParameter1, NULL, 0);
	}

	DebugMsg( "canbus debug mode test %s\r\n", ( 0 == en ? "stop" : "start" ) );

	if( 0 == en )
		canbus_core_test_error_detect_stop();
	else
	{
		if( configCPU_CLOCK_HZ == 192000000 )
			canbus_test_init( CAN_SPEED_48M_125K, CAN_SPEED_48M_125K );
		else
			canbus_test_init( CAN_SPEED_40M_125K, CAN_SPEED_48M_125K );
		canbus_debug_mode_test_start();
	}

	return 0;
}

enum {
	CAN_DENUG_NORMAL = 0,
	CAN_DENUG_LISTEN_ONLY,
	CAN_DENUG_INTERNAL_LOOPBACK,
	CAN_DENUG_EXTERNAL_LOOPBACK,
};
static portBASE_TYPE prvCanBusCoreDebugmodeCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1, *pcParameter2;
	BaseType_t xParameter1StringLength, xParameter2StringLength;
	uint32_t uxPort = 0;
	uint32_t uxMode = 0;
	uint32_t uxModeCmd = CANOP_MODE_NORMAL;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	pcParameter2 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 2, &xParameter2StringLength );
	if(NULL != pcParameter1)
	{
		pcParameter1[ xParameter1StringLength ] = 0x00;
		uxPort = (uint32_t)strtoul(pcParameter1, NULL, 0);
	}

	if(NULL != pcParameter2)
	{
		pcParameter2[ xParameter2StringLength ] = 0x00;
		uxMode = (uint32_t)strtoul(pcParameter2, NULL, 0);
	}
	DebugMsg( "can port is %d\r\n", uxPort );

	switch( uxMode )
	{
	case CAN_DENUG_NORMAL:
		uxModeCmd = CANOP_MODE_NORMAL;
		break;
	case CAN_DENUG_LISTEN_ONLY:
		uxModeCmd = CANOP_MODE_LISTEN_ONLY;
		break;
	case CAN_DENUG_INTERNAL_LOOPBACK:
		uxModeCmd = CANOP_MODE_INT_LOOPBACK;
		break;
	case CAN_DENUG_EXTERNAL_LOOPBACK:
		uxModeCmd = CANOP_MODE_EXT_LOOPBACK;
		break;
	default:
		DebugMsg( "can not support such type.\r\n" );
	}
	xCanStop( uxPort );
	xCanStart( uxPort, uxModeCmd );

	return 0;
}

static portBASE_TYPE prvCanBusCoreDebugTranCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1, *pcParameter2, *pcParameter3, *pcParameter4, *pcParameter5, *pcParameter6;
	BaseType_t xParameter1StringLength, xParameter2StringLength, xParameter3StringLength, xParameter4StringLength, xParameter5StringLength, xParameter6StringLength;
	uint32_t port, mesg_type, id, len;
	int32_t data_high, data_low;
	CAN_MSGOBJECT packet;
	int ret = CAN_OK;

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

	DebugMsg( "message port is %d, type is %d, id is %x, len is %d, data is 0x%x, 0x%x\r\n",
			port, mesg_type, id, len, data_high, data_low );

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

	if( port > CAN_PORT1 )
		port = CAN_PORT1;

	ret = xCanSend( port, &packet, 2, CAN_SEND_NORMAL );

	if ( CAN_OK != ret )
		DebugMsg("send failed, ret is 0x%x \r\n", ret);

	return 0;
}

CLI_Command_Definition_t xCanbusCoreBasicTestParameter =
{
	"can_basic",
	"\r\ncan_basic <en>\r\n \
	en:	0 - stop \r\n \
		1 - start \r\n",
	prvCanBusCoreBasicTestCommand,
	1
};
const CLI_Command_Definition_t *P_CANBUS_CORE_BasicTest_CLI_Parameter = &xCanbusCoreBasicTestParameter;

CLI_Command_Definition_t xCanbusCoreLinkTestParameter =
{
	"can_link",
	"\r\ncan_link <en> <basic_can_num>: can basic link test\r\n \
	en:	0 - stop \r\n \
		1 - start \r\rn \
	basic_can_num: 1 - 32\r\n",
	prvCanBusCoreLinkTestCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_CORE_LinkTest_CLI_Parameter = &xCanbusCoreLinkTestParameter;

CLI_Command_Definition_t xCanbusCoreSSTTestParameter =
{
	"can_sst",
	"\r\ncan_sst: <en>\r\n \
	en:	0 - stop \r\n \
		1 - start \r\n",
	prvCanBusCoreSSTTestCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_CORE_SSTTest_CLI_Parameter = &xCanbusCoreSSTTestParameter;

CLI_Command_Definition_t xCanbusCoreErrorDetectTestParameter =
{
	"can_error",
	"\r\ncan_error <type>: canbus error detect\r\n \
	type: \r\n \
	0 - stop test\r\n \
	1 - canbus arb error detect\r\n \
	2 - canbus sst error detect\r\n \
	3 - canbus rx message loss detect\r\n",
	prvCanBusCoreErrorDetectTestCommand,
	1
};
const CLI_Command_Definition_t *P_CANBUS_CORE_ErrorDetectTest_CLI_Parameter =
			&xCanbusCoreErrorDetectTestParameter;

CLI_Command_Definition_t xCanbusCoreDebugModeTestInitParameter =
{
	"can_debug",
	"\r\ncan_debug: <en>\r\n \
	en:	0 - stop \r\n \
		1 - start \r\n",
	prvCanBusCoreDebugModeTestInitCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_CORE_Debugmode_Init_CLI_Parameter =
			&xCanbusCoreDebugModeTestInitParameter;

CLI_Command_Definition_t xCanbusCoreDebugmodeParameter =
{
	"can_mode",
	"\r\ncan_mode <port_num> <mode>\r\n \
	port_num: 0 - CAN0, 1 - CAN1\r\n \
	mode: 	0 - normal, \r\n \
		1 - listen only, \r\n \
		2 - internel loop back, \r\n \
		3 - external loop back.\r\n",
	prvCanBusCoreDebugmodeCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_CORE_Debugmode_CLI_Parameter = &xCanbusCoreDebugmodeParameter;

static const CLI_Command_Definition_t xCanbusCoreDebugTranParameter =
{
	"can_debug_tran",
	"\r\ncan_debug_tran <port> <type> <ID> <length> <data1> <data2>\r\n \
	port: 0 - can0; 1 - can1 \r\n \
	type: 0 - data; 1 - remote\r\n",
	prvCanBusCoreDebugTranCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_CORE_DebugTran_CLI_Parameter = &xCanbusCoreDebugTranParameter;
