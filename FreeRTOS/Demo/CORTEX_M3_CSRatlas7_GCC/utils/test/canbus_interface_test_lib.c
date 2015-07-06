/******************************************************************************
 * canbus_interface_test_lib.c - Library for CANBUS interface validation test
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
/* Scheduler include files. */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

/* Library include files. */
#include "ctypes.h"
#include "debug.h"
#include "misclib.h"

#include "canbus.h"
#include "canbus_interface_test_lib.h"
#include "canbus_test_lib.h"

static xQueueHandle g_QueueRobust;
static xQueueHandle g_QueueArb;

static xTaskHandle s_xCan0ReceiveTask = NULL;
static xTaskHandle s_xCan1ReceiveTask = NULL;
static xTaskHandle s_xCan0RobusSendTask = NULL;
static xTaskHandle s_xCan0RobusReceiveTask = NULL;
static xTaskHandle s_xCan1RobusSendTask = NULL;
static xTaskHandle s_xCan1RobusReceiveTask = NULL;
static xTaskHandle s_xCan0RetransSendTask = NULL;
static xTaskHandle s_xCan0RetransReceiveTask = NULL;
static xTaskHandle s_xCan1RetransSendTask = NULL;
static xTaskHandle s_xCan1RetransReceiveTask = NULL;
static xTaskHandle s_xCanArbTask = NULL;

static UINT32 s_xRobusErrNum = 0;
static UINT32 s_xRobusTestNum = 0;

#define CAN_NORMAL_LOW_ARB		0x3ff
#define CAN_EXT_LOW_ARB			0x1fffffff
/*-----------------------------------------------------------*/
static void prvCanbusInterfaceArbTestFunction( void *pvParameters )
{
	portTickType xLastWakeTime = xTaskGetTickCount();
	CAN_MSGOBJECT xPacket0, xPacket1;
	UINT32 uxRet;
	UINT32 uxRecData = 0;
	UINT32 uxCan0Id, uxCan1Id;
	UINT32 uxExtId = ( UINT32 )pvParameters;

	if( 0 != uxExtId )
		DebugMsg( "it is extended id uxMode. \r\n" );

	for( ;; )
	{
		if(0 == uxExtId )
		{
			xPacket0.ide = 0;
			xPacket1.ide = 0;
			uxCan0Id = CAN_NORMAL_LOW_ARB - 1;
			uxCan1Id = CAN_NORMAL_LOW_ARB;
		}
		else
		{
			xPacket0.ide = 1;
			xPacket1.ide = 1;
			uxCan0Id = CAN_EXT_LOW_ARB - 1;
			uxCan1Id = CAN_EXT_LOW_ARB;
		}
		xQueueReceive( g_QueueArb, &uxRecData, portMAX_DELAY );

		while( uxCan0Id >= 0 )
		{
#if 0
			if(0 == uxExtId )
				uxCan1Id = CAN_NORMAL_LOW_ARB;
			else
				uxCan1Id = CAN_EXT_LOW_ARB;
#endif
			xPacket0.id = uxCan0Id;
			while( uxCan1Id > uxCan0Id )
			{
				xPacket1.id = uxCan1Id;
				xPacket0.dlc = rand_ul() % 9;
				xPacket0.dataHigh = rand_ul();
				xPacket0.dataLow = rand_ul();
				xPacket1.dlc = rand_ul() % 9;
				xPacket1.dataHigh = rand_ul();
				xPacket1.dataLow = rand_ul();
				uxRet = xCanArbTestFunction( &xPacket0, &xPacket1, CAN_ARB_TEST_BUF_NUM,
					CAN_SEND_NORMAL );
				if ( CANmod3_OK != uxRet )
					DebugMsg( "send failed, uxRet is 0x%x \r\n", uxRet );
				vTaskDelayUntil( &xLastWakeTime, 3 );
				uxCan1Id--;
			}
			uxCan0Id--;
		}
		if(0 == uxExtId )
		{
			xPacket0.ide = 0;
			xPacket1.ide = 0;
			uxCan0Id = CAN_NORMAL_LOW_ARB - 1;
			uxCan1Id = CAN_NORMAL_LOW_ARB;
		}
		else
		{
			xPacket0.ide = 1;
			xPacket1.ide = 1;
			uxCan0Id = CAN_EXT_LOW_ARB - 1;
			uxCan1Id = CAN_EXT_LOW_ARB;
		}
		while( uxCan1Id >= 0 )
		{
			xPacket1.id = uxCan1Id;

#if 0
			if(0 == uxExtId )
				uxCan0Id = CAN_NORMAL_LOW_ARB;
			else
				uxCan0Id = CAN_EXT_LOW_ARB;
#endif
			while( uxCan0Id > uxCan1Id )
			{
				xPacket0.id = uxCan0Id;
				xPacket0.dlc = rand_ul() % 9;
				xPacket0.dataHigh = rand_ul();
				xPacket0.dataLow = rand_ul();
				xPacket1.dlc = rand_ul() % 9;
				xPacket1.dataHigh = rand_ul();
				xPacket1.dataLow = rand_ul();

				uxRet = xCanArbTestFunction( &xPacket0, &xPacket1, CAN_ARB_TEST_BUF_NUM, CAN_SEND_NORMAL );
				if ( CANmod3_OK != uxRet )
				uxRet = xCanArbTestFunction( &xPacket0, &xPacket1, CAN_ARB_TEST_BUF_NUM, CAN_SEND_NORMAL );
				if ( CANmod3_OK != uxRet )
					DebugMsg( "send failed, uxRet is 0x%x \r\n", uxRet );
				vTaskDelayUntil( &xLastWakeTime, 3 );
				uxCan0Id--;
			}
			uxCan1Id--;
		}
	}
}

void vCanbusInterfaceArbStart( UINT32 uxCycle, UINT32 uxExtId )
{
	UINT32 uxN;
	UINT32 uxSendData = 1;

	DebugMsg( "vCanbusInterfaceArbStart uxCycles is %d\r\n", uxCycle );
	DebugMsg( "uxExtId is %d.\r\n", uxExtId );

	if( NULL == s_xCanArbTask )
		xTaskCreate( prvCanbusInterfaceArbTestFunction, 0, configMINIMAL_STACK_SIZE + 256,
			(void *)uxExtId, tskIDLE_PRIORITY + 1, &s_xCanArbTask );

	for( uxN = 0; uxN < uxCycle; uxN++ )
		xQueueSend( g_QueueArb, &uxSendData, portMAX_DELAY );
}

/*
 * robus test
 */
static void prvCanbusInterfaceRobustSendFunction( void* pvPort )
{
	portTickType xLastWakeTime = xTaskGetTickCount();
	CAN_MSGOBJECT xPacket;
	UINT32 uxRet;
	UINT32 uxMode = 0;
	UINT32 uxRecData = 0;
	UINT32 uxPort = ( UINT32 )pvPort;

	xPacket.ide = 1;
	xPacket.rtr = 0;
	xPacket.id =  CAN_ID_FOR_ROBUS_TEST;
	xPacket.dlc = 8;
	xPacket.dataHigh = 0;
	xPacket.dataLow = 0;

	for( ;; )
	{
		xQueueReceive( g_QueueRobust, &uxRecData, portMAX_DELAY );
		s_xRobusTestNum++;
		do
		{
			vTaskDelayUntil( &xLastWakeTime, 1 );
			uxRet = xCanSend( uxPort, &xPacket, CAN_ROBUS_TEST_BUF_NUM, CAN_SEND_NORMAL );
			if ( CANmod3_OK != uxRet )
				DebugMsg( "send failed, uxRet is 0x%x \r\n", uxRet );

			if (xPacket.dataHigh == 0xffffffff)
				uxMode = 1;

			if (0 == uxMode )
			{
				xPacket.dataHigh += 0x01010101;
				xPacket.dataLow += 0x01010101;
			}
			else
			{
				xPacket.dataHigh -= 0x01010101;
				xPacket.dataLow -= 0x01010101;
			}
		}while(xPacket.dataLow != 0 );
		DebugMsg( "===================== \r\n" );
		DebugMsg( "the (%d) test done, failed number is %d \r\n", s_xRobusTestNum, s_xRobusErrNum );
		s_xRobusTestNum = 0;
	}
}

static CAN_MSGOBJECT s_xRobusTmpPacket;
static void prvCanbusInterfaceRobustReceiveFunction( void* pvPort )
{
	CAN_MSGOBJECT xRxPacket;
	CAN_FILTEROBJECT xFilter;
	UINT32 uxPort = ( UINT32 )pvPort;

	xFilter.amr.l = 0x6;
	xFilter.acr.l = 0;
	xFilter.acr.normal_id = CAN_ID_FOR_ROBUS_TEST >> 18;
	xFilter.acr.ext_id = CAN_ID_FOR_ROBUS_TEST & 0x3ffff;

	xFilter.amcr_d.mask = 0xffff;
	xFilter.amcr_d.code = 0;

	xQueueHandle queue = xCanReceiveQueueCreate( uxPort, &xFilter, CAN_ROBUS_TEST_BUF_NUM, 32 );
	if(queue == NULL)
	{
		DebugMsg( "robus test create queue failed.\r\n" );
		while( 1 );
	}
	xCanStopReceiveQueue( uxPort, CAN_ROBUS_TEST_BUF_NUM );
	for( ;; )
	{
		xQueueReceive(queue, &xRxPacket, portMAX_DELAY );
		DebugMsg( "robus test can(%d) receive id(0x%x), dlc(%d), data is 0x%x, 0x%x\r\n",
			uxPort,
			xRxPacket.id, xRxPacket.dlc, xRxPacket.dataHigh, xRxPacket.dataLow );

		if( xRxPacket.dataHigh > s_xRobusTmpPacket.dataHigh )
		{
			if( xRxPacket.dataHigh - s_xRobusTmpPacket.dataHigh != 0x01010101 ||
				xRxPacket.dataLow - s_xRobusTmpPacket.dataLow != 0x01010101 )
				s_xRobusErrNum++;
		}
		else if( xRxPacket.dataHigh < s_xRobusTmpPacket.dataHigh )
		{
			if( s_xRobusTmpPacket.dataHigh - xRxPacket.dataHigh != 0x01010101 ||
				s_xRobusTmpPacket.dataLow - xRxPacket.dataLow != 0x01010101 )
				s_xRobusErrNum++;
		}
		s_xRobusTmpPacket = xRxPacket;
	}
}

void vCanbusInterfaceRobusStart( UINT32 uxPort, UINT32 uxCycle )
{
	UINT32 uxN;
	UINT32 uxSendData = 1;
	CAN_FILTEROBJECT xFilter;

	xFilter.amr.l = 0x6;
	xFilter.acr.l = 0;
	xFilter.acr.normal_id = CAN_ID_FOR_ROBUS_TEST >> 18;
	xFilter.acr.ext_id = CAN_ID_FOR_ROBUS_TEST & 0x3ffff;

	xFilter.amcr_d.mask = 0xffff;
	xFilter.amcr_d.code = 0;

	DebugMsg( "vCanbusInterfaceRobusStart send uxPort is %d, uxCycles is %d\r\n", uxPort, uxCycle );

	if( ( uxPort == CAN_PORT0 ) && ( NULL == s_xCan0RobusSendTask ) )
	{
		xCanReceiveQueueReConfig( CAN_PORT1, &xFilter, CAN_ROBUS_TEST_BUF_NUM );
		xTaskCreate( prvCanbusInterfaceRobustSendFunction, 0, configMINIMAL_STACK_SIZE + 128,
			( void * )CAN_PORT0, tskIDLE_PRIORITY + 1, &s_xCan0RobusSendTask );
	}

	if( ( uxPort == CAN_PORT1 ) && ( NULL == s_xCan1RobusSendTask ) )
	{
		xCanReceiveQueueReConfig( CAN_PORT0, &xFilter, CAN_ROBUS_TEST_BUF_NUM );
		xTaskCreate( prvCanbusInterfaceRobustSendFunction, 0, configMINIMAL_STACK_SIZE + 128,
			( void * )CAN_PORT1, tskIDLE_PRIORITY + 1, &s_xCan1RobusSendTask );
	}

	s_xRobusErrNum = 0;

	for( uxN = 0; uxN < uxCycle; uxN++ )
		xQueueSend( g_QueueRobust, &uxSendData, portMAX_DELAY );
}


/*
* uxRetrans test
*/
static void prvCanbusInterfaceRetransReceiverFunction( void* pvPort )
{
	CAN_MSGOBJECT xRxPacket;
	CAN_FILTEROBJECT xFilter;
	UINT32 uxPort = ( UINT32 )pvPort;

	xFilter.amr.l = 0xffffffff;
	xFilter.amr.normal_id = 0;
	xFilter.acr.normal_id = CAN_ID_FOR_ROTRANS_TEST;
	xFilter.amcr_d.mask = 0xffff;
	xFilter.amcr_d.code = 0;

	xRxPacket.dataHigh = xRxPacket.dataLow = 0;
	xRxPacket.ide = 0;
	xRxPacket.rtr = 0;
	xRxPacket.id = 0;
	xRxPacket.dlc = 0;
	xQueueHandle queue = xCanReceiveQueueCreate( uxPort, &xFilter, CAN_RETRANS_TEST_RX_BUF_NUM, 32 );
	if( queue == NULL )
	{
		DebugMsg( "uxRetrans test create queue failed.\r\n" );
		while( 1 );
	}
	xCanStopReceiveQueue( uxPort, CAN_RETRANS_TEST_RX_BUF_NUM );
	for( ;; )
	{
		xQueueReceive(queue, &xRxPacket, portMAX_DELAY );
		DebugMsg( "uxRetrans test can(%d ) receive id(0x%x), dlc(%d ), data is 0x%x, 0x%x\r\n",
			uxPort, xRxPacket.id, xRxPacket.dlc,
			xRxPacket.dataHigh, xRxPacket.dataLow );
	}
}

static void prvCanbusInterfaceRetransSendTaskFunction( void* pvPort )
{
	portTickType xLastWakeTime = xTaskGetTickCount();
	CAN_MSGOBJECT xTxPacket;
	UINT32 uxRet;
	UINT32 uxPort = ( UINT32 )pvPort;

	xTxPacket.ide = 0;
	xTxPacket.id = CAN_ID_FOR_ROTRANS_TEST;
	xTxPacket.rtr = 1;
	xTxPacket.dlc = 8;
	xTxPacket.dataHigh = 0x00000000;
	xTxPacket.dataLow = 0x00000000;
	for( ;; )
	{
		vTaskDelayUntil( &xLastWakeTime, 10 );
		uxRet = xCanSend( uxPort, &xTxPacket, CAN_RETRANS_TEST_TX_BUF_NUM, CAN_SEND_NORMAL );
		if ( CANmod3_OK != uxRet )
			DebugMsg( "send failed, uxRet is 0x%x \r\n", uxRet );
	}
}

void vCanbusInterfaceRetransStart( UINT32 uxPort )
{
	CAN_MSGOBJECT xPacket;
	CAN_FILTEROBJECT xFilter;

	xFilter.amr.l = 0xffffffff;
	xFilter.amr.normal_id = 0;
	xFilter.acr.normal_id = CAN_ID_FOR_ROTRANS_TEST;
	xFilter.amcr_d.mask = 0xffff;
	xFilter.amcr_d.code = 0;

	xPacket.ide = 0;
	xPacket.id = CAN_ID_FOR_ROTRANS_TEST;
	xPacket.dlc = 8;
	xPacket.dataHigh = 0x01020304;
	xPacket.dataLow = 0x05060708;

	DebugMsg( "vCanbusInterfaceRetransStart send uxPort is %d\r\n", uxPort );

	if( uxPort == CAN_PORT0 )
	{
		xCanReceiveQueueReConfig( CAN_PORT0, &xFilter, CAN_RETRANS_TEST_RX_BUF_NUM );

		xCanRTRMessageNCreate( CAN_PORT1, &xPacket, &xFilter, CAN_RETRANS_TEST_TX_BUF_NUM );

		xTaskCreate( prvCanbusInterfaceRetransSendTaskFunction, 0, configMINIMAL_STACK_SIZE + 128,
			( void* )CAN_PORT0, tskIDLE_PRIORITY + 1, &s_xCan0RetransSendTask );
	}
	else
	{
		xCanReceiveQueueReConfig( CAN_PORT1, &xFilter, CAN_RETRANS_TEST_RX_BUF_NUM );

		xCanRTRMessageNCreate( CAN_PORT0, &xPacket, &xFilter, CAN_RETRANS_TEST_TX_BUF_NUM );

		xTaskCreate( prvCanbusInterfaceRetransSendTaskFunction, 0, configMINIMAL_STACK_SIZE + 128,
			( void* )CAN_PORT1, tskIDLE_PRIORITY + 1, &s_xCan1RetransSendTask );
	}
}

void vCanbusInterfaceTestEnd( UINT32 uxIndex, UINT32 uxPort )
{
	switch( uxIndex )
	{
		case CAN_TASK_INDEX_ROBUS:
			if( ( CAN_PORT0 == uxPort ) && ( NULL != s_xCan0RobusSendTask ) )
			{
				vTaskDelete( s_xCan0RobusSendTask );
				s_xCan0RobusSendTask = NULL;
				xCanStopReceiveQueue( CAN_PORT1, CAN_ROBUS_TEST_BUF_NUM );
			}
			else if( NULL != s_xCan1RobusSendTask )
			{
				vTaskDelete( s_xCan1RobusSendTask );
				s_xCan1RobusSendTask = NULL;
				xCanStopReceiveQueue( CAN_PORT0, CAN_ROBUS_TEST_BUF_NUM );
			}
			s_xRobusTmpPacket.dataHigh = 0;
			s_xRobusTmpPacket.dataLow = 0;
			DebugMsg( "===================== \r\n" );
			DebugMsg( "test done: test uxCycles is %d, failed number is %d \r\n",
							s_xRobusTestNum, s_xRobusErrNum );
			s_xRobusTestNum = 0;
			break;
		case CAN_TASK_INDEX_ROTRANS:
			if( ( CAN_PORT0 == uxPort ) && ( NULL != s_xCan0RetransSendTask ) )
			{
				vTaskDelete( s_xCan0RetransSendTask );
				s_xCan0RetransSendTask = NULL;
				xCanStopReceiveQueue( CAN_PORT0, CAN_RETRANS_TEST_RX_BUF_NUM );
				xCanRTRMessageNDelete( CAN_PORT1,CAN_RETRANS_TEST_TX_BUF_NUM );
			}
			else if(  NULL != s_xCan1RetransSendTask )
			{
				vTaskDelete( s_xCan1RetransSendTask );
				s_xCan1RetransSendTask = NULL;
				xCanStopReceiveQueue( CAN_PORT1, CAN_RETRANS_TEST_RX_BUF_NUM );
				xCanRTRMessageNDelete( CAN_PORT0, CAN_RETRANS_TEST_TX_BUF_NUM );
			}
			break;
		case CAN_TASK_INDEX_ARB:
			if( NULL != s_xCanArbTask )
			{
				vTaskDelete( s_xCanArbTask );
				s_xCanArbTask = NULL;
			}
			break;
		default:
			break;
	}
}

void vCanbusInterfaceTestStart( void )
{
	if( !g_QueueRobust )
	{
		g_QueueRobust = xQueueCreate( 4, sizeof( UINT32 ) );
		if ( !g_QueueRobust )
		{
			DebugMsg( "ERR: xQueueCreate failed in canbus_hf_test_init!\r\n" );
			return;
		}
	}

	if( !g_QueueArb )
	{
		g_QueueArb = xQueueCreate( 4, sizeof( UINT32 ) );
		if ( !g_QueueArb )
		{
			DebugMsg( "ERR: xQueueCreate failed in canbus_hf_test_init!\r\n" );
			return;
		}
	}

	if( !s_xCan0ReceiveTask )
		xTaskCreate( vCanbusReceiveFunction, 	0, configMINIMAL_STACK_SIZE + 128,
			( void* )CAN_PORT0, tskIDLE_PRIORITY + 1 , &s_xCan0ReceiveTask );

	if( !s_xCan0RobusReceiveTask )
		xTaskCreate( prvCanbusInterfaceRobustReceiveFunction, 	0, configMINIMAL_STACK_SIZE + 128,
			( void* )CAN_PORT0, tskIDLE_PRIORITY + 1 , &s_xCan0RobusReceiveTask );

	if( !s_xCan0RetransReceiveTask )
		xTaskCreate( prvCanbusInterfaceRetransReceiverFunction, 0, configMINIMAL_STACK_SIZE + 128,
			( void* )CAN_PORT0, tskIDLE_PRIORITY + 1 , &s_xCan0RetransReceiveTask );

	if( !s_xCan1ReceiveTask )
		xTaskCreate( vCanbusReceiveFunction, 	0, configMINIMAL_STACK_SIZE + 128,
			( void* )CAN_PORT1, tskIDLE_PRIORITY + 1 , &s_xCan1ReceiveTask );

	if( !s_xCan1RobusReceiveTask )
		xTaskCreate( prvCanbusInterfaceRobustReceiveFunction, 0, configMINIMAL_STACK_SIZE + 128,
			( void* )CAN_PORT1, tskIDLE_PRIORITY + 1 , &s_xCan1RobusReceiveTask );

	if( !s_xCan1RetransReceiveTask )
		xTaskCreate( prvCanbusInterfaceRetransReceiverFunction, 0, configMINIMAL_STACK_SIZE + 128,
			( void* )CAN_PORT1, tskIDLE_PRIORITY + 1 , &s_xCan1RetransReceiveTask );
}

void vCanbusInterfaceTestStop( void )
{
	if( g_QueueRobust )
	{
		vQueueDelete( g_QueueRobust );
		g_QueueRobust = NULL;
	}

	if( !g_QueueArb )
	{
		vQueueDelete( g_QueueArb );
		g_QueueArb = NULL;
	}
	if ( s_xCan0ReceiveTask )
	{
		vTaskDelete( s_xCan0ReceiveTask );
		s_xCan0ReceiveTask = NULL;
	}

	if ( s_xCan1ReceiveTask )
	{
		vTaskDelete( s_xCan1ReceiveTask );
		s_xCan1ReceiveTask = NULL;
	}

	if ( s_xCan0RobusSendTask )
	{
		vTaskDelete( s_xCan0RobusSendTask );
		s_xCan0RobusSendTask = NULL;
	}

	if ( s_xCan0RobusReceiveTask )
	{
		vTaskDelete( s_xCan0RobusReceiveTask );
		s_xCan0RobusReceiveTask = NULL;
	}

	if ( s_xCan1RobusSendTask )
	{
		vTaskDelete( s_xCan1RobusSendTask );
		s_xCan1RobusSendTask = NULL;
	}

	if( s_xCan1RobusReceiveTask )
	{
		vTaskDelete( s_xCan1RobusReceiveTask );
		s_xCan1RobusReceiveTask = NULL;
	}

	if( s_xCan0RetransSendTask )
	{
		vTaskDelete( s_xCan0RetransSendTask );
		s_xCan0RetransSendTask = NULL;
	}

	if( s_xCan0RetransReceiveTask )
	{
		vTaskDelete( s_xCan0RetransReceiveTask );
		s_xCan0RetransReceiveTask = NULL;
	}

	if( s_xCan1RetransSendTask )
	{
		vTaskDelete( s_xCan1RetransSendTask );
		s_xCan1RetransSendTask = NULL;
	}

	if( s_xCan1RetransReceiveTask )
	{
		vTaskDelete( s_xCan1RetransReceiveTask );
		s_xCan1RetransReceiveTask = NULL;
	}

	if( s_xCanArbTask )
	{
		vTaskDelete( s_xCanArbTask );
		s_xCanArbTask = NULL;
	}

	xCanStop( CAN_PORT0 );
	xCanStop( CAN_PORT1 );

	xCanDeinit( CAN_PORT0 );
	xCanDeinit( CAN_PORT1 );

	s_xRobusErrNum = 0;

	s_xRobusTestNum = 0;
}

