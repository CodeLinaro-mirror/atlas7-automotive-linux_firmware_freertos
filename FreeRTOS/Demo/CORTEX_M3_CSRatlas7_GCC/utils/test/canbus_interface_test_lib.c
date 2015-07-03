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

static xTaskHandle xCan0ReceiveTask = NULL;
static xTaskHandle xCan1ReceiveTask = NULL;
static xTaskHandle xCan0RobusSendTask = NULL;
static xTaskHandle xCan0RobusReceiveTask = NULL;
static xTaskHandle xCan1RobusSendTask = NULL;
static xTaskHandle xCan1RobusReceiveTask = NULL;
static xTaskHandle xCan0RetransSendTask = NULL;
static xTaskHandle xCan0RetransReceiveTask = NULL;
static xTaskHandle xCan1RetransSendTask = NULL;
static xTaskHandle xCan1RetransReceiveTask = NULL;
static xTaskHandle xCanArbTask = NULL;

int g_robus_err_num = 0;
int g_robus_test_num = 0;

#define CAN_NORMAL_LOW_ARB		0x3ff
#define CAN_EXT_LOW_ARB			0x1fffffff
/*-----------------------------------------------------------*/
static void arbitrary_test_function( void *pvParameters )
{
	portTickType xLastWakeTime = xTaskGetTickCount();
	CAN_MSGOBJECT packet0, packet1;
	int ret;
	int rec_data = 0;
	int can0_id, can1_id;
	int ext_id = ( int )pvParameters;

	if( 0 != ext_id)
		DebugMsg("it is extended id mode. \r\n");

	for( ;; )
	{
		if(0 == ext_id)
		{
			packet0.ide = 0;
			packet1.ide = 0;
			can0_id = CAN_NORMAL_LOW_ARB - 1;
			can1_id = CAN_NORMAL_LOW_ARB;
		}
		else
		{
			packet0.ide = 1;
			packet1.ide = 1;
			can0_id = CAN_EXT_LOW_ARB - 1;
			can1_id = CAN_EXT_LOW_ARB;
		}
		xQueueReceive( g_QueueArb, &rec_data, portMAX_DELAY );

		while( can0_id >= 0 )
		{
#if 0
			if(0 == ext_id)
				can1_id = CAN_NORMAL_LOW_ARB;
			else
				can1_id = CAN_EXT_LOW_ARB;
#endif
			packet0.id = can0_id;
			while( can1_id > can0_id )
			{
				packet1.id = can1_id;
				packet0.dlc = rand_ul()%9;
				packet0.dataHigh = rand_ul();
				packet0.dataLow = rand_ul();
				packet1.dlc = rand_ul()%9;
				packet1.dataHigh = rand_ul();
				packet1.dataLow = rand_ul();
				ret = xCanArbTestFunction( &packet0, &packet1, CAN_ARB_TEST_BUF_NUM,
					CAN_SEND_NORMAL );
				if ( CANmod3_OK != ret)
					DebugMsg("send failed, ret is 0x%x \r\n", ret);
				vTaskDelayUntil( &xLastWakeTime, 3 );
				can1_id--;
			}
			can0_id--;
		}
		if(0 == ext_id)
		{
			packet0.ide = 0;
			packet1.ide = 0;
			can0_id = CAN_NORMAL_LOW_ARB - 1;
			can1_id = CAN_NORMAL_LOW_ARB;
		}
		else
		{
			packet0.ide = 1;
			packet1.ide = 1;
			can0_id = CAN_EXT_LOW_ARB - 1;
			can1_id = CAN_EXT_LOW_ARB;
		}
		while( can1_id >= 0 )
		{
			packet1.id = can1_id;

#if 0
			if(0 == ext_id)
				can0_id = CAN_NORMAL_LOW_ARB;
			else
				can0_id = CAN_EXT_LOW_ARB;
#endif
			while( can0_id > can1_id )
			{
				packet0.id = can0_id;
				packet0.dlc = rand_ul()%9;
				packet0.dataHigh = rand_ul();
				packet0.dataLow = rand_ul();
				packet1.dlc = rand_ul()%9;
				packet1.dataHigh = rand_ul();
				packet1.dataLow = rand_ul();

				ret = xCanArbTestFunction( &packet0, &packet1, CAN_ARB_TEST_BUF_NUM, CAN_SEND_NORMAL );
				if ( CANmod3_OK != ret)
				ret = xCanArbTestFunction( &packet0, &packet1, CAN_ARB_TEST_BUF_NUM, CAN_SEND_NORMAL );
				if ( CANmod3_OK != ret)
					DebugMsg("send failed, ret is 0x%x \r\n", ret);
				vTaskDelayUntil( &xLastWakeTime, 3 );
				can0_id--;
			}
			can1_id--;
		}
	}
}

bool can_arb_start( int cycle, int ext_id)
{
	int i;
	int send_data = 1;

	DebugMsg( "can_arb_start cycles is %d\r\n", cycle );
	DebugMsg( "ext_id is %d.\r\n", ext_id );

	if( NULL == xCanArbTask )
		xTaskCreate( arbitrary_test_function, 0, configMINIMAL_STACK_SIZE + 256,
			(void *)ext_id, tskIDLE_PRIORITY + 1, &xCanArbTask );

	for( i = 0; i < cycle; i++)
		xQueueSend( g_QueueArb, &send_data, portMAX_DELAY );
	return true;
}

/*
 * robus test
 */
static void robust_send_function( void* pvPort )
{
	portTickType xLastWakeTime = xTaskGetTickCount();
	CAN_MSGOBJECT packet;
	int ret;
	int mode = 0;
	int rec_data = 0;
	int port = ( int )pvPort;

	packet.ide = 1;
	packet.rtr = 0;
	packet.id =  CAN_ID_FOR_ROBUS_TEST;
	packet.dlc = 8;
	packet.dataHigh = 0;
	packet.dataLow = 0;

	for( ;; )
	{
		xQueueReceive( g_QueueRobust, &rec_data, portMAX_DELAY );
		g_robus_test_num++;
		do
		{
			vTaskDelayUntil( &xLastWakeTime, 1 );
			ret = xCanSend( port, &packet, CAN_ROBUS_TEST_BUF_NUM, CAN_SEND_NORMAL);
			if ( CANmod3_OK != ret)
				DebugMsg("send failed, ret is 0x%x \r\n", ret);

			if (packet.dataHigh == 0xffffffff)
				mode = 1;

			if (0 == mode)
			{
				packet.dataHigh += 0x01010101;
				packet.dataLow += 0x01010101;
			}
			else
			{
				packet.dataHigh -= 0x01010101;
				packet.dataLow -= 0x01010101;
			}
		}while(packet.dataLow != 0);
		DebugMsg("===================== \r\n");
		DebugMsg("the (%d) test done, failed number is %d \r\n",g_robus_test_num, g_robus_err_num);
		g_robus_test_num = 0;
	}
}

static CAN_MSGOBJECT g_robus_tmp_packet;
static void robust_receive_function( void* pvPort )
{
	CAN_MSGOBJECT rx_packet;
	CAN_FILTEROBJECT Filter;
	int port = (int)pvPort;

	Filter.amr.l = 0x6;
	Filter.acr.l = 0;
	Filter.acr.normal_id = CAN_ID_FOR_ROBUS_TEST >> 18;
	Filter.acr.ext_id = CAN_ID_FOR_ROBUS_TEST & 0x3ffff;

	Filter.amcr_d.mask = 0xffff;
	Filter.amcr_d.code = 0;

	xQueueHandle queue = xCanReceiveQueueCreate( port, &Filter, CAN_ROBUS_TEST_BUF_NUM, 32 );
	if(queue == NULL)
	{
		DebugMsg( "robus test create queue failed.\r\n" );
		while(1);
	}
	xCanStopReceiveQueue( port, CAN_ROBUS_TEST_BUF_NUM );
	for( ;; )
	{
		xQueueReceive(queue, &rx_packet, portMAX_DELAY);
		DebugMsg( "robus test can(%d) receive id(0x%x), dlc(%d), data is 0x%x, 0x%x\r\n",
			port,
			rx_packet.id, rx_packet.dlc, rx_packet.dataHigh, rx_packet.dataLow );

		if( rx_packet.dataHigh > g_robus_tmp_packet.dataHigh )
		{
			if( rx_packet.dataHigh - g_robus_tmp_packet.dataHigh != 0x01010101 ||
				rx_packet.dataLow - g_robus_tmp_packet.dataLow != 0x01010101 )
				g_robus_err_num++;
		}
		else if( rx_packet.dataHigh < g_robus_tmp_packet.dataHigh )
		{
			if( g_robus_tmp_packet.dataHigh - rx_packet.dataHigh != 0x01010101 ||
				g_robus_tmp_packet.dataLow - rx_packet.dataLow != 0x01010101 )
				g_robus_err_num++;
		}
		g_robus_tmp_packet = rx_packet;
	}
}

void can_robus_start( int port, int cycle )
{
	int i;
	int send_data = 1;
	CAN_FILTEROBJECT Filter;

	Filter.amr.l = 0x6;
	Filter.acr.l = 0;
	Filter.acr.normal_id = CAN_ID_FOR_ROBUS_TEST >> 18;
	Filter.acr.ext_id = CAN_ID_FOR_ROBUS_TEST & 0x3ffff;

	Filter.amcr_d.mask = 0xffff;
	Filter.amcr_d.code = 0;

	DebugMsg( "can_robus_start send port is %d, cycles is %d\r\n", port, cycle );

	if(( port == CAN_PORT0 ) && ( NULL == xCan0RobusSendTask ))
	{
		xCanReceiveQueueReConfig( CAN_PORT1, &Filter, CAN_ROBUS_TEST_BUF_NUM );
		xTaskCreate( robust_send_function, 0, configMINIMAL_STACK_SIZE + 200,
			( void * )CAN_PORT0, tskIDLE_PRIORITY + 1, &xCan0RobusSendTask );
	}

	if(( port == CAN_PORT1 ) && ( NULL == xCan1RobusSendTask ))
	{
		xCanReceiveQueueReConfig( CAN_PORT0, &Filter, CAN_ROBUS_TEST_BUF_NUM );
		xTaskCreate( robust_send_function, 0, configMINIMAL_STACK_SIZE + 200,
			( void * )CAN_PORT1, tskIDLE_PRIORITY + 1, &xCan1RobusSendTask );
	}

	g_robus_err_num = 0;

	for( i = 0; i < cycle; i++)
		xQueueSend( g_QueueRobust, &send_data, portMAX_DELAY );
}


/*
* retrans test
*/
static void retrans_receiver_function( void* pvPort )
{
	CAN_MSGOBJECT rx_packet;
	CAN_FILTEROBJECT Filter;
	int port = (int)pvPort;

	Filter.amr.l = 0xffffffff;
	Filter.amr.normal_id = 0;
	Filter.acr.normal_id = CAN_ID_FOR_ROTRANS_TEST;
	Filter.amcr_d.mask = 0xffff;
	Filter.amcr_d.code = 0;

	rx_packet.dataHigh = rx_packet.dataLow = 0;
	rx_packet.ide = 0;
	rx_packet.rtr = 0;
	rx_packet.id = 0;
	rx_packet.dlc = 0;
	xQueueHandle queue = xCanReceiveQueueCreate( port, &Filter, CAN_RETRANS_TEST_RX_BUF_NUM, 32);
	if(queue == NULL)
	{
		DebugMsg( "retrans test create queue failed.\r\n" );
		while(1);
	}
	xCanStopReceiveQueue( port, CAN_RETRANS_TEST_RX_BUF_NUM );
	for( ;; )
	{
		xQueueReceive(queue, &rx_packet, portMAX_DELAY);
		DebugMsg("retrans test can(%d) receive id(0x%x), dlc(%d), data is 0x%x, 0x%x\r\n",
			port, rx_packet.id, rx_packet.dlc,
			rx_packet.dataHigh, rx_packet.dataLow);
	}
}

static void retrans_send_task_function( void* pvPort )
{
	portTickType xLastWakeTime = xTaskGetTickCount();
	CAN_MSGOBJECT tx_packet;
	int ret;
	int port = ( int )pvPort;

	tx_packet.ide	= 0;
	tx_packet.id	= CAN_ID_FOR_ROTRANS_TEST;
	tx_packet.rtr	= 1;
	tx_packet.dlc	= 8;
	tx_packet.dataHigh	= 0x00000000;
	tx_packet.dataLow	= 0x00000000;
	for( ;; )
	{
		vTaskDelayUntil( &xLastWakeTime, 10 );
		ret = xCanSend( port, &tx_packet, CAN_RETRANS_TEST_TX_BUF_NUM, CAN_SEND_NORMAL);
		if ( CANmod3_OK != ret)
			DebugMsg("send failed, ret is 0x%x \r\n", ret);
	}
}

bool can_retrans_start( int port )
{
	CAN_MSGOBJECT packet;
	CAN_FILTEROBJECT Filter;

	Filter.amr.l = 0xffffffff;
	Filter.amr.normal_id = 0;
	Filter.acr.normal_id = CAN_ID_FOR_ROTRANS_TEST;
	Filter.amcr_d.mask = 0xffff;
	Filter.amcr_d.code = 0;

	packet.ide = 0;
	packet.id = CAN_ID_FOR_ROTRANS_TEST;
	packet.dlc = 8;
	packet.dataHigh = 0x01020304;
	packet.dataLow = 0x05060708;

	DebugMsg( "can_retrans_start send port is %d\r\n", port );

	if( port == CAN_PORT0 )
	{
		xCanReceiveQueueReConfig( CAN_PORT0, &Filter, CAN_RETRANS_TEST_RX_BUF_NUM );

		xCanRTRMessageNCreate( CAN_PORT1, &packet, &Filter, CAN_RETRANS_TEST_TX_BUF_NUM );

		xTaskCreate( retrans_send_task_function, 0, configMINIMAL_STACK_SIZE + 100,
			( void* )CAN_PORT0, tskIDLE_PRIORITY + 1, &xCan0RetransSendTask );
	}
	else
	{
		xCanReceiveQueueReConfig( CAN_PORT1, &Filter, CAN_RETRANS_TEST_RX_BUF_NUM );

		xCanRTRMessageNCreate( CAN_PORT0, &packet, &Filter, CAN_RETRANS_TEST_TX_BUF_NUM );

		xTaskCreate( retrans_send_task_function, 0, configMINIMAL_STACK_SIZE + 100,
			( void* )CAN_PORT1, tskIDLE_PRIORITY + 1, &xCan1RetransSendTask );
	}
	return true;
}

void can_test_end( int index, int port )
{
	switch( index )
	{
		case CAN_TASK_INDEX_ROBUS:
			if( (CAN_PORT0 == port) && (NULL != xCan0RobusSendTask) )
			{
				vTaskDelete( xCan0RobusSendTask );
				xCan0RobusSendTask = NULL;
				xCanStopReceiveQueue( CAN_PORT1, CAN_ROBUS_TEST_BUF_NUM );
			}
			else if( NULL != xCan1RobusSendTask )
			{
				vTaskDelete( xCan1RobusSendTask );
				xCan1RobusSendTask = NULL;
				xCanStopReceiveQueue( CAN_PORT0, CAN_ROBUS_TEST_BUF_NUM );
			}
			g_robus_tmp_packet.dataHigh = 0;
			g_robus_tmp_packet.dataLow = 0;
			DebugMsg("===================== \r\n");
			DebugMsg("test done: test cycles is %d, failed number is %d \r\n",
							g_robus_test_num, g_robus_err_num);
			g_robus_test_num = 0;
			break;
		case CAN_TASK_INDEX_ROTRANS:
			if( (CAN_PORT0 == port) && (NULL != xCan0RetransSendTask) )
			{
				vTaskDelete( xCan0RetransSendTask );
				xCan0RetransSendTask = NULL;
				xCanStopReceiveQueue( CAN_PORT0, CAN_RETRANS_TEST_RX_BUF_NUM );
				xCanRTRMessageNDelete(CAN_PORT1,CAN_RETRANS_TEST_TX_BUF_NUM);
			}
			else if(  NULL != xCan1RetransSendTask)
			{
				vTaskDelete( xCan1RetransSendTask );
				xCan1RetransSendTask = NULL;
				xCanStopReceiveQueue( CAN_PORT1, CAN_RETRANS_TEST_RX_BUF_NUM );
				xCanRTRMessageNDelete(CAN_PORT0,CAN_RETRANS_TEST_TX_BUF_NUM);
			}
			break;
		case CAN_TASK_INDEX_ARB:
			if( NULL != xCanArbTask )
			{
				vTaskDelete( xCanArbTask );
				xCanArbTask = NULL;
			}
			break;
		default:
			break;
	}
}

bool canbus_hf_test_start()
{
	if( !g_QueueRobust )
	{
		g_QueueRobust = xQueueCreate( 4, sizeof(int));
		if ( !g_QueueRobust )
		{
			DebugMsg("ERR: xQueueCreate failed in canbus_hf_test_init!\r\n");
			return false;
		}
	}

	if( !g_QueueArb )
	{
		g_QueueArb = xQueueCreate( 4, sizeof(int));
		if ( !g_QueueArb )
		{
			DebugMsg("ERR: xQueueCreate failed in canbus_hf_test_init!\r\n");
			return false;
		}
	}

	if( !xCan0ReceiveTask )
		xTaskCreate( receive_function, 	0, configMINIMAL_STACK_SIZE + 128,
			( void* )CAN_PORT0, tskIDLE_PRIORITY + 1 , &xCan0ReceiveTask );

	if( !xCan0RobusReceiveTask )
		xTaskCreate(robust_receive_function, 	0, configMINIMAL_STACK_SIZE + 128,
			( void* )CAN_PORT0, tskIDLE_PRIORITY + 1 , &xCan0RobusReceiveTask );

	if( !xCan0RetransReceiveTask )
		xTaskCreate( retrans_receiver_function, 0, configMINIMAL_STACK_SIZE + 128,
			( void* )CAN_PORT0, tskIDLE_PRIORITY + 1 , &xCan0RetransReceiveTask );

	if( !xCan1ReceiveTask )
		xTaskCreate( receive_function, 	0, configMINIMAL_STACK_SIZE + 128,
			( void* )CAN_PORT1, tskIDLE_PRIORITY + 1 , &xCan1ReceiveTask );

	if( !xCan1RobusReceiveTask )
		xTaskCreate( robust_receive_function, 0, configMINIMAL_STACK_SIZE + 128,
			( void* )CAN_PORT1, tskIDLE_PRIORITY + 1 , &xCan1RobusReceiveTask );

	if( !xCan1RetransReceiveTask )
		xTaskCreate( retrans_receiver_function, 0, configMINIMAL_STACK_SIZE + 128,
			( void* )CAN_PORT1, tskIDLE_PRIORITY + 1 , &xCan1RetransReceiveTask );
	return true;
}

void canbus_hf_test_stop()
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
	if ( xCan0ReceiveTask )
	{
		vTaskDelete( xCan0ReceiveTask );
		xCan0ReceiveTask = NULL;
	}

	if ( xCan1ReceiveTask )
	{
		vTaskDelete( xCan1ReceiveTask );
		xCan1ReceiveTask = NULL;
	}

	if ( xCan0RobusSendTask )
	{
		vTaskDelete( xCan0RobusSendTask );
		xCan0RobusSendTask = NULL;
	}

	if ( xCan0RobusReceiveTask )
	{
		vTaskDelete( xCan0RobusReceiveTask );
		xCan0RobusReceiveTask = NULL;
	}

	if ( xCan1RobusSendTask )
	{
		vTaskDelete( xCan1RobusSendTask );
		xCan1RobusSendTask = NULL;
	}

	if( xCan1RobusReceiveTask )
	{
		vTaskDelete( xCan1RobusReceiveTask );
		xCan1RobusReceiveTask = NULL;
	}

	if( xCan0RetransSendTask )
	{
		vTaskDelete( xCan0RetransSendTask );
		xCan0RetransSendTask = NULL;
	}

	if( xCan0RetransReceiveTask )
	{
		vTaskDelete( xCan0RetransReceiveTask );
		xCan0RetransReceiveTask = NULL;
	}

	if( xCan1RetransSendTask )
	{
		vTaskDelete( xCan1RetransSendTask );
		xCan1RetransSendTask = NULL;
	}

	if( xCan1RetransReceiveTask )
	{
		vTaskDelete( xCan1RetransReceiveTask );
		xCan1RetransReceiveTask = NULL;
	}

	if( xCanArbTask )
	{
		vTaskDelete( xCanArbTask );
		xCanArbTask = NULL;
	}

	xCanStop( CAN_PORT0 );
	xCanStop( CAN_PORT1 );

	xCanDeinit( CAN_PORT0 );
	xCanDeinit( CAN_PORT1 );

	g_robus_err_num = 0;

	g_robus_test_num = 0;
}

