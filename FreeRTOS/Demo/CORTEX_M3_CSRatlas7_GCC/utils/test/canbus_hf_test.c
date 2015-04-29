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
#include "canbus_hf_test_lib.h"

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
			canbus_hf_test_start( CAN_SPEED_40M_125K, CAN_SPEED_48M_125K );
			break;
		case CAN_CLK_1M:
			canbus_hf_test_start( CAN_SPEED_40M_1M, CAN_SPEED_48M_1M );
			break;
		default:
			break;
		}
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
	if( CAN_PORT0 == port )
		ret = can_send_msg(CAN_PORT0, &packet, CAN_SEND_TEST_BUF_NUM);
	else
		ret = can_send_msg(CAN_PORT1, &packet, CAN_SEND_TEST_BUF_NUM);

	if ( CANmod3_OK != ret)
		DebugMsg("send failed, ret is 0x%x \r\n", ret);

	return 0;
}


enum can_sleep_type
{
	CAN_SLEEP_PARTIAL = 0,
	CAN_SLEEP_BYPASS_CONTROLLER,
	CAN_SLEEP_TRANSCEIVER0,
	CAN_SLEEP_TRANSCEIVER1,
	CAN_SLEEP_TRANSCEIVER0_OR_1,
	CAN_SLEEP_EXT_INT_TO_CAN0,
	CAN_SLEEP_EXT_INT_TO_CAN1,
};

static portBASE_TYPE prvCanBusSleepTestCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1;
	BaseType_t xParameter1StringLength;
	uint32_t type = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	if(NULL != pcParameter1)
	{
		pcParameter1[ xParameter1StringLength ] = 0x00;
		type = (uint32_t)strtoul(pcParameter1, NULL, 0);
	}

	can_sleep();

	DebugMsg( "sleep type is %d\r\n", type );
	/* operation type:
	0 - partial-connect, CAN 0 is power on;
	1 - bypass CAN controller;
	2 - CAN transceiver 0;
	3 - CAN transceiver 1;
	4 - CAN transceiver 0 or 1;
	5 - external interrupt to CAN 0;
	6 - external interrupt t0 CAN 1;
	*/
	switch (type)
	{
	case CAN_SLEEP_PARTIAL:
		iobridge_register_write( A7DA_PWRC_RTC_CAN_CTRL,
				PWRC_CAN_WAKEUP_EN );
		break;
	case CAN_SLEEP_BYPASS_CONTROLLER:
		iobridge_register_write(A7DA_PWRC_RTC_CAN_CTRL,
				PWRC_CAN_LIST0_EN |
				PWRC_CAN_PRE_WAKEUP_CAN0 |
				PWRC_CAN_PRE_WAKEUP_MODE_M3PD |
				PWRC_CAN_WAKEUP_EN);
		break;
	case CAN_SLEEP_TRANSCEIVER0:
		iobridge_register_write(A7DA_PWRC_RTC_CAN_CTRL,
				PWRC_CAN_LIST0_EN |
				PWRC_CAN_PRE_WAKEUP_CAN0 |
				PWRC_CAN_WAKEUP_EN);
		break;
	case CAN_SLEEP_TRANSCEIVER1:
		iobridge_register_write(A7DA_PWRC_RTC_CAN_CTRL,
				PWRC_CAN_LIST1_EN |
				PWRC_CAN_PRE_WAKEUP_CAN1 |
				PWRC_CAN_CAN0_SEL_TRANSCEIVER_1 |
				PWRC_CAN_WAKEUP_EN);
		break;
	case CAN_SLEEP_TRANSCEIVER0_OR_1:
		iobridge_register_write(A7DA_PWRC_RTC_CAN_CTRL,
				PWRC_CAN_LIST0_EN | PWRC_CAN_LIST1_EN |
				PWRC_CAN_PRE_WAKEUP_CAN0 |
				PWRC_CAN_PRE_WAKEUP_CAN1 |
				PWRC_CAN_PRE_WAKEUP_MODE_M3PD |
				PWRC_CAN_WAKEUP_EN);
		break;
	case CAN_SLEEP_EXT_INT_TO_CAN0:
		iobridge_register_write(A7DA_PWRC_RTC_CAN_CTRL,
				PWRC_CAN_PRE_WAKEUP_TRANSCEIVER |
				PWRC_CAN_WAKEUP_EN |
				PWRC_CAN_PRE_WAKEUP_MODE_M3PD);
		break;
	case CAN_SLEEP_EXT_INT_TO_CAN1:
		iobridge_register_write(A7DA_PWRC_RTC_CAN_CTRL,
				PWRC_CAN_PRE_WAKEUP_TRANSCEIVER |
				PWRC_CAN_EXT_IRQ_CONNECT_CAN1 |
				PWRC_CAN_WAKEUP_EN |
				PWRC_CAN_CAN0_SEL_TRANSCEIVER_1);
		break;
	default:
		DebugMsg( "can not support such type.\r\n" );
		return 0;
	}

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


static portBASE_TYPE prvCanBusEnablePortCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1;
	BaseType_t xParameter1StringLength;
	uint32_t port = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	if(NULL != pcParameter1)
	{
		pcParameter1[ xParameter1StringLength ] = 0x00;
		port = (uint32_t)strtoul(pcParameter1, NULL, 0);
	}

	DebugMsg( "can enable port is %d\r\n", port );

	can_port_enable(port);

	return 0;
}

static portBASE_TYPE prvCanBusDisablePortCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1;
	BaseType_t xParameter1StringLength;
	uint32_t port = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	if(NULL != pcParameter1)
	{
		pcParameter1[ xParameter1StringLength ] = 0x00;
		port = (uint32_t)strtoul(pcParameter1, NULL, 0);
	}

	DebugMsg( "can disable port is %d\r\n", port );

	can_port_disable(port);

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

CLI_Command_Definition_t xCanbusSleepTestParameter =
{
	"can_sleep",
	"\r\ncan_sleep <wakeup_source>\r\n \
	wakeup_source: \r\n \
	0 - partial-connect, CAN 0 is power on;\r\n \
	1 - bypass CAN controller;\r\n \
	2 - CAN transceiver 0;\r\n \
	3 - CAN transceiver 1;\r\n \
	4 - CAN transceiver 0 or 1;\r\n \
	5 - external interrupt to CAN 0;\r\n \
	6 - external interrupt t0 CAN 1;\r\n",
	prvCanBusSleepTestCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_SleepTest_CLI_Parameter = &xCanbusSleepTestParameter;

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

CLI_Command_Definition_t xCanbusEnablePortParameter =
{
	"can_enable",
	"\r\ncan_enable <port_num>\r\n \
	port_num: 0 - CAN0, 1 - CAN1\r\n",
	prvCanBusEnablePortCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_EnablePort_CLI_Parameter = &xCanbusEnablePortParameter;

CLI_Command_Definition_t xCanbusDisablePortParameter =
{
	"can_disable",
	"\r\ncan_disable <port_num>\r\n \
	port_num: 0 - CAN0, 1 - CAN1\r\n",
	prvCanBusDisablePortCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_DisablePort_CLI_Parameter = &xCanbusDisablePortParameter;
