/******************************************************************************
 * canbus_test_lib.c - Library for HaiFa team (interface validation) CANBUS test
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
#include "canbus_hf_test_lib.h"

xQueueHandle g_QueueRobust;
xQueueHandle g_QueueArb;
xTaskHandle xCan0RobusTask = NULL;
xTaskHandle xCan1RobusTask = NULL;
xTaskHandle xCan0RetransTask = NULL;
xTaskHandle xCan1RetransTask = NULL;
xTaskHandle xCanArbTask = NULL;
static CAN_HANDLE*  pCan0Handle = NULL;
static CAN_HANDLE*  pCan1Handle = NULL;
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
	int ext_id = *(int*)pvParameters;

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
				ret = CAN_ArbTestFunction( pCan0Handle, &packet0,
					pCan1Handle, &packet1, CAN_ARB_TEST_BUF_NUM,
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

				ret = CAN_ArbTestFunction( pCan0Handle, &packet0,
					pCan1Handle, &packet1, CAN_ARB_TEST_BUF_NUM, CAN_SEND_NORMAL );
				if ( CANmod3_OK != ret)
				ret = CAN_ArbTestFunction( pCan0Handle, &packet0,
					pCan1Handle, &packet1, CAN_ARB_TEST_BUF_NUM, CAN_SEND_NORMAL );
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
	const int extend_id = ext_id;

	DebugMsg( "can_arb_start cycles is %d\r\n", cycle );
	DebugMsg( "ext_id is %d.\r\n", extend_id );

	if( NULL == xCanArbTask )
		xTaskCreate( arbitrary_test_function, 0, configMINIMAL_STACK_SIZE + 500,
			(void *)&extend_id, tskIDLE_PRIORITY + 1, &xCanArbTask );

	for( i = 0; i < cycle; i++)
		xQueueSend( g_QueueArb, &send_data, portMAX_DELAY );
	return true;
}

/*
 * robus test
 */
void robust_send_function( void* pvParameters )
{
	portTickType xLastWakeTime = xTaskGetTickCount();
	CAN_MSGOBJECT packet;
	CAN_HANDLE *pCanHandle;
	int ret;
	int mode = 0;
	int rec_data = 0;

	pCanHandle = (CAN_HANDLE *)pvParameters;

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
			ret = CAN_Send(pCanHandle, &packet, CAN_ROBUS_TEST_BUF_NUM, CAN_SEND_NORMAL);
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
void robust_receive_function( void* pvParameters )
{
	CAN_MSGOBJECT rx_packet;
	CAN_FILTEROBJECT Filter;
	CAN_HANDLE *pCanHandle;

	pCanHandle = (CAN_HANDLE *)pvParameters;
	Filter.amr.l = 0x6;
	Filter.acr.l = 0;
	Filter.acr.normal_id = CAN_ID_FOR_ROBUS_TEST >> 18;
	Filter.acr.ext_id = CAN_ID_FOR_ROBUS_TEST & 0x3ffff;

	Filter.amcr_d.mask = 0xffff;
	Filter.amcr_d.code = 0;

	xQueueHandle queue = CAN_ReceiveQueueCreate(pCanHandle, &Filter, CAN_ROBUS_TEST_BUF_NUM, 4);
	if(queue == NULL)
	{
		DebugMsg( "robus test create queue failed.\r\n" );
		while(1);
	}
	CAN_StopReceiveQueue( pCanHandle, CAN_ROBUS_TEST_BUF_NUM );
	for( ;; )
	{
		xQueueReceive(queue, &rx_packet, portMAX_DELAY);
		DebugMsg( "robus test can(%d) receive id(0x%x), dlc(%d), data is 0x%x, 0x%x\r\n",
			pCanHandle->can_port_num,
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

	if(( port == CAN_PORT0 ) && ( NULL == xCan0RobusTask ))
	{
		CAN_ReceiveQueueReConfig( pCan1Handle, &Filter, CAN_ROBUS_TEST_BUF_NUM );
		xTaskCreate( robust_send_function, 0, configMINIMAL_STACK_SIZE + 200,
			( void * )pCan0Handle, tskIDLE_PRIORITY + 1, &xCan0RobusTask );
	}

	if(( port == CAN_PORT1 ) && ( NULL == xCan1RobusTask ))
	{
		CAN_ReceiveQueueReConfig( pCan0Handle, &Filter, CAN_ROBUS_TEST_BUF_NUM );
		xTaskCreate( robust_send_function, 0, configMINIMAL_STACK_SIZE + 200,
			( void * )pCan1Handle, tskIDLE_PRIORITY + 1, &xCan1RobusTask );
	}

	g_robus_err_num = 0;

	for( i = 0; i < cycle; i++)
		xQueueSend( g_QueueRobust, &send_data, portMAX_DELAY );
}


int can_send_msg( int port, PCAN_MSGOBJECT pMsg, int buf)
{
	if( port == CAN_PORT0 )
		return CAN_Send(pCan0Handle, pMsg, buf, CAN_SEND_NORMAL);
	else
		return CAN_Send(pCan1Handle, pMsg, buf, CAN_SEND_NORMAL);
}

/*
* retrans test
*/
void retrans_receiver_function( void* pvParameters )
{
	CAN_MSGOBJECT rx_packet;
	CAN_FILTEROBJECT Filter;
	CAN_HANDLE *pCanHandle;

	pCanHandle = (CAN_HANDLE *)pvParameters;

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
	xQueueHandle queue=CAN_ReceiveQueueCreate(pCanHandle, &Filter, CAN_RETRANS_TEST_RX_BUF_NUM, 4);
	if(queue == NULL)
	{
		DebugMsg( "retrans test create queue failed.\r\n" );
		while(1);
	}
	CAN_StopReceiveQueue( pCanHandle, CAN_RETRANS_TEST_RX_BUF_NUM );
	for( ;; )
	{
		xQueueReceive(queue, &rx_packet, portMAX_DELAY);
		DebugMsg("retrans test can(%d) receive id(0x%x), dlc(%d), data is 0x%x, 0x%x\r\n",
			pCanHandle->can_port_num, rx_packet.id, rx_packet.dlc,
			rx_packet.dataHigh, rx_packet.dataLow);
	}
}

void retrans_task_function( void* pvParameters )
{
	portTickType xLastWakeTime = xTaskGetTickCount();
	CAN_MSGOBJECT tx_packet;
	CAN_HANDLE *pCanHandle;
	int ret;

	pCanHandle = (CAN_HANDLE *)pvParameters;
	tx_packet.ide	= 0;
	tx_packet.id	= CAN_ID_FOR_ROTRANS_TEST;
	tx_packet.rtr	= 1;
	tx_packet.dlc	= 8;
	tx_packet.dataHigh	= 0x00000000;
	tx_packet.dataLow	= 0x00000000;
	for( ;; )
	{
		vTaskDelayUntil( &xLastWakeTime, 10 );
		ret = CAN_Send(pCanHandle, &tx_packet, CAN_RETRANS_TEST_TX_BUF_NUM, CAN_SEND_NORMAL);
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
		CAN_ReceiveQueueReConfig( pCan0Handle, &Filter, CAN_RETRANS_TEST_RX_BUF_NUM );

		CAN_RTRMessageNCreate( pCan1Handle, &packet, &Filter, CAN_RETRANS_TEST_TX_BUF_NUM );

		xTaskCreate( retrans_task_function, 0, configMINIMAL_STACK_SIZE + 100,
			( void * )pCan0Handle, tskIDLE_PRIORITY + 1, &xCan0RetransTask );
	}
	else
	{
		CAN_ReceiveQueueReConfig( pCan1Handle, &Filter, CAN_RETRANS_TEST_RX_BUF_NUM );

		CAN_RTRMessageNCreate( pCan0Handle, &packet, &Filter, CAN_RETRANS_TEST_TX_BUF_NUM );

		xTaskCreate( retrans_task_function, 0, configMINIMAL_STACK_SIZE + 100,
			( void * )pCan1Handle, tskIDLE_PRIORITY + 1, &xCan1RetransTask );
	}
	return true;
}

void can_test_end( int index, int port)
{
	switch( index )
	{
		case CAN_TASK_INDEX_ROBUS:
			if( (CAN_PORT0 == port) && (NULL != xCan0RobusTask) )
			{
				vTaskDelete( xCan0RobusTask );
				xCan0RobusTask = NULL;
				CAN_StopReceiveQueue( pCan1Handle, CAN_ROBUS_TEST_BUF_NUM );
			}
			else if( NULL != xCan1RobusTask )
			{
				vTaskDelete( xCan1RobusTask );
				xCan1RobusTask = NULL;
				CAN_StopReceiveQueue( pCan0Handle, CAN_ROBUS_TEST_BUF_NUM );
			}
			g_robus_tmp_packet.dataHigh = 0;
			g_robus_tmp_packet.dataLow = 0;
			DebugMsg("===================== \r\n");
			DebugMsg("test done: test cycles is %d, failed number is %d \r\n",
							g_robus_test_num, g_robus_err_num);
			g_robus_test_num = 0;
			break;
		case CAN_TASK_INDEX_ROTRANS:
			if( (CAN_PORT0 == port) && (NULL != xCan0RetransTask) )
			{
				vTaskDelete( xCan0RetransTask );
				xCan0RetransTask = NULL;
				CAN_StopReceiveQueue( pCan0Handle, CAN_RETRANS_TEST_RX_BUF_NUM );
				CAN_RTRMessageNDelete(pCan1Handle,CAN_RETRANS_TEST_TX_BUF_NUM);
			}
			else if(  NULL != xCan1RetransTask)
			{
				vTaskDelete( xCan1RetransTask );
				xCan1RetransTask = NULL;
				CAN_StopReceiveQueue( pCan1Handle, CAN_RETRANS_TEST_RX_BUF_NUM );
				CAN_RTRMessageNDelete(pCan0Handle,CAN_RETRANS_TEST_TX_BUF_NUM);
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

static void receive_function( void* pvParameters )
{
	CAN_MSGOBJECT rx_packet;
	CAN_FILTEROBJECT Filter;
	CAN_HANDLE *pCanHandle;

	pCanHandle = (CAN_HANDLE *)pvParameters;
	Filter.amr.l = 0xffffffff;
	Filter.acr.l = 0;
	Filter.amcr_d.mask = 0xffff;
	Filter.amcr_d.code = 0;

	xQueueHandle queue = CAN_ReceiveQueueCreate(pCanHandle, &Filter, CAN_DEMO_BUF_NUM, 4);
	if(queue == NULL)
	{
		DebugMsg( "receive function create queue failed.\r\n" );
		while(1);
	}
	for( ;; )
	{
		rx_packet.id = 0;
		rx_packet.ide = 0;
		rx_packet.dlc = 0;
		rx_packet.dataHigh = 0;
		rx_packet.dataLow = 0;
		xQueueReceive(queue, &rx_packet, portMAX_DELAY);
		DebugMsg( "can(%d) receive id(0x%x), dlc(%d),data is 0x%x, 0x%x\r\n", pCanHandle->can_port_num,
			rx_packet.id, rx_packet.dlc, rx_packet.dataHigh, rx_packet.dataLow );
	}
 }

void __on_spram can_sleep(void)
{
	CAN_FILTEROBJECT Filter;

	Filter.amr.l = 0xffffffff;
	Filter.acr.l = 0;
	Filter.amcr_d.mask = 0xffff;
	Filter.amcr_d.code = 0;

	CAN_Suspend( pCan0Handle, &Filter, 0 );
}

bool canbus_hf_test_init(int can0_clk, int can1_clk)
{
	g_QueueRobust = xQueueCreate( 4, sizeof(int));
	if ( g_QueueRobust == NULL )
	{
		DebugMsg("ERR: xQueueCreate failed in CAN_Init!\r\n");
		return false;
	}

	g_QueueArb = xQueueCreate( 4, sizeof(int));
	if ( g_QueueArb == NULL )
	{
		DebugMsg("ERR: xQueueCreate failed in CAN_Init!\r\n");
		return false;
	}

	pCan0Handle = CAN_Init(CAN_PORT0,
				can0_clk | CAN_AUTO_RESTART | CAN_BIG_ENDIAN,
				(PCAN_CONFIG_REG)0,
				16,
				16);
	if ( NULL == pCan0Handle )
	{
		DebugMsg("can 0 init failed \r\n");
		return false;
	}

	CAN_Start(pCan0Handle, CANOP_MODE_NORMAL);

	xTaskCreate( receive_function, 	0, configMINIMAL_STACK_SIZE,
			( void * )pCan0Handle, tskIDLE_PRIORITY + 1 , NULL );

	xTaskCreate(robust_receive_function, 	0, configMINIMAL_STACK_SIZE,
			( void * )pCan0Handle, tskIDLE_PRIORITY + 1 , NULL );

	xTaskCreate( retrans_receiver_function, 0, configMINIMAL_STACK_SIZE,
			( void * )pCan0Handle, tskIDLE_PRIORITY + 1 , NULL );
	pCan1Handle = CAN_Init(CAN_PORT1,
				can1_clk | CAN_AUTO_RESTART | CAN_BIG_ENDIAN,
				(PCAN_CONFIG_REG)0,
				16,
				16);
	if (NULL == pCan1Handle)
	{
		DebugMsg("can 1 init failed \r\n");
		return false;
	}

	CAN_Start(pCan1Handle, CANOP_MODE_NORMAL);

	xTaskCreate( receive_function, 	0, configMINIMAL_STACK_SIZE,
			( void * )pCan1Handle, tskIDLE_PRIORITY + 1 , NULL );

	xTaskCreate( robust_receive_function, 0, configMINIMAL_STACK_SIZE + 100,
			( void * )pCan1Handle, tskIDLE_PRIORITY + 1 , NULL );

	xTaskCreate( retrans_receiver_function, 0, configMINIMAL_STACK_SIZE + 100,
			( void * )pCan1Handle, tskIDLE_PRIORITY + 1 , NULL );
	return true;
}

bool can_port_enable(int port_num)
{
	if( 0 == port_num )
		CAN_Start( pCan0Handle, CANOP_MODE_NORMAL );
	else
		CAN_Start( pCan1Handle, CANOP_MODE_NORMAL );
	return true;
}

bool can_port_disable(int port_num)
{
	if( 0 == port_num )
		CAN_Stop( pCan0Handle );
	else
		CAN_Stop( pCan1Handle );
	return true;
}
