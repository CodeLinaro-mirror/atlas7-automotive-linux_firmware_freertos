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
#include "canbus_sw_test_basic.h"
#include "canbus_sw_test_link.h"
#include "canbus_sw_test_sst.h"
#include "canbus_sw_test_error_detect.h"

static portBASE_TYPE prvCanBusSWBasicTestCommand( char *pcWriteBuffer,
		size_t xWriteBufferLen, const char *pcCommandString )
{
	DebugMsg( "start basic test\r\n" );
	canbus_sw_test_basic_init();
	canbus_basic_start();
	return 0;
}

static portBASE_TYPE prvCanBusSWLinkTestCommand( char *pcWriteBuffer,
	size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1;
	BaseType_t xParameter1StringLength;
	uint32_t num;

	num = 32;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	if( NULL != pcParameter1 )
	{
		pcParameter1[ xParameter1StringLength ] = 0x00;
		num = ( uint32_t )strtoul( pcParameter1, NULL, 0 );
	}

	DebugMsg( "start basic link test, basic number is %d.\r\n", num );
	canbus_sw_test_link_init(num);
	canbus_link_start();
	return 0;
}

static portBASE_TYPE prvCanBusSWSSTTestCommand( char *pcWriteBuffer,
	size_t xWriteBufferLen, const char *pcCommandString )
{
	DebugMsg( "start sst test\r\n" );
	canbus_sw_test_sst_init();
	canbus_sst_start();
	return 0;
}

enum {
	CAN_SW_ERROR_DETECT_ARB = 0,
	CAN_SW_ERROR_DETECT_SST,
	CAN_SW_ERROR_DETECT_OL,
	CAN_SW_ERROR_DETECT_RX_MESSAGE_LOST,
};
static portBASE_TYPE prvCanBusSWErrorDetectTestCommand( char *pcWriteBuffer,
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

	DebugMsg( "start canbus error detect test, type is %d.\r\n", type );
	canbus_sw_test_error_detect_init();
	switch (type)
	{
	case CAN_SW_ERROR_DETECT_ARB:
		canbus_sw_test_error_detect_arb_start();
		break;
	case CAN_SW_ERROR_DETECT_SST:
		canbus_sw_test_error_detect_sst_start();
		break;
	case CAN_SW_ERROR_DETECT_OL:
		canbus_sw_test_overload_detect_start();
		break;
	case CAN_SW_ERROR_DETECT_RX_MESSAGE_LOST:
		canbus_sw_test_overload_detect_start();
		break;
	default:
		DebugMsg( "cannot support such type.\r\n" );
		return 0;
	}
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

CLI_Command_Definition_t xCanbusSWLinkTestParameter =
{
	"can_link",
	"\r\ncan_link <basic_can_num>: can basic link test\r\n \
	basic_can_num: 0 - 31\r\n",
	prvCanBusSWLinkTestCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_SW_LinkTest_CLI_Parameter = &xCanbusSWLinkTestParameter;

CLI_Command_Definition_t xCanbusSWSSTTestParameter =
{
	"can_sst",
	"\r\ncan_sst: can single shot test\r\n",
	prvCanBusSWSSTTestCommand,
	0
};
const CLI_Command_Definition_t *P_CANBUS_SW_SSTTest_CLI_Parameter = &xCanbusSWSSTTestParameter;

CLI_Command_Definition_t xCanbusSWErrorDetectTestParameter =
{
	"can_error",
	"\r\ncan_error <type>: canbus error detect\r\n \
	type: \r\n \
	0 - canbus arb error detect\r\n \
	1 - canbus sst error detect\r\n \
	2 - canbus over load detect\r\n \
	3 - canbus rx message loss detect\r\n",
	prvCanBusSWErrorDetectTestCommand,
	1
};
const CLI_Command_Definition_t *P_CANBUS_SW_ErrorDetectTest_CLI_Parameter =
			&xCanbusSWErrorDetectTestParameter;
