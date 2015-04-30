/******************************************************************************
 * canbus_sw_test_error_detect.c - Util for Software team (core validation) CANBUS test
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

#include "canbus.h"
#include "canbus_test_lib.h"
#include "canbus_sw_test_lib.h"
#include "canbus_sw_test_error_detect.h"

extern CAN_HANDLE*  pCan0Handle;
extern CAN_HANDLE*  pCan1Handle;

static xTaskHandle xCan0ReceiveTask = NULL;
static xTaskHandle xCan1ReceiveTask = NULL;
static xTaskHandle xCanSWErrorArbTask = NULL;
static xTaskHandle xCanSWErrorSSTTask = NULL;
static xTaskHandle xCan0SWOverloadRxTask = NULL;
static xTaskHandle xCan0SWOverloadTxTask = NULL;
static xTaskHandle xCan1SWOverloadRxTask = NULL;
static xTaskHandle xCan1SWOverloadTxTask = NULL;
/*-----------------------------------------------------------*/
static void canbus_0_error_detect_test_arb( int ide )
{
	portTickType xLastWakeTime = xTaskGetTickCount();
	CAN_MSGOBJECT packet0, packet1;
	int ret, i;

	for( i = 0; i < CAN_ERROR_DETECT_TEST_NUM; i++ )
	{
		packet0.ide = 0;
		packet0.rtr = 0;
		if(1 == ide)
			packet0.id = rand_ul()%CAN_BUS_TEST_EXT_ID_MAX;
		else
			packet0.id = rand_ul()%CAN_BUS_TEST_NORMAL_ID_MAX;
		//packet0.id = 0x11;
		if(packet0.id > CAN_BUS_TEST_NORMAL_ID_MAX)
			packet0.ide = 1;
		packet0.dlc = rand_ul()%9;
		packet0.dataHigh = rand_ul();
		packet0.dataLow = rand_ul();

		packet1.id = packet0.id + 1;
		packet1.rtr = 0;
		packet1.ide = packet0.ide;
		packet1.dlc = rand_ul()%9;
		packet1.dataHigh = rand_ul();
		packet1.dataLow = rand_ul();
		DebugMsg("can 0 id(0x%x) \r\n", packet0.id);
		DebugMsg("can 0 dlc(%d) data(0x%x) (0x%x) \r\n",
			packet0.dlc, packet0.dataHigh, packet0.dataLow);
		DebugMsg("can 1 id(0x%x) \r\n", packet1.id);
		DebugMsg("can 1 dlc(%d) data(0x%x) (0x%x) \r\n",
			packet1.dlc, packet1.dataHigh, packet1.dataLow);

		ret = CAN_ArbTestFunction( pCan0Handle, &packet0,
			pCan1Handle, &packet1, CAN_ERROR_TEST_ARB_BUF_NUM, CAN_SEND_NORMAL );
		if ( CANmod3_OK != ret)
		{
			DebugMsg("send failed, ret is 0x%x \r\n", ret);
			if(CANmod3_OK != CAN_AbortTxBufferN(pCan0Handle, CAN_ERROR_TEST_ARB_BUF_NUM))
				DebugMsg("abort tx message failed \r\n");
			if(CANmod3_OK != CAN_AbortTxBufferN(pCan1Handle, CAN_ERROR_TEST_ARB_BUF_NUM))
				DebugMsg("abort tx message failed \r\n");
		}
		DebugMsg("test time(%d) \r\n", i);
		vTaskDelayUntil( &xLastWakeTime, CAN_ERROR_TEST_TIMEOUT );
	}
}

static void canbus_1_error_detect_test_arb( int ide )
{
	portTickType xLastWakeTime = xTaskGetTickCount();
	CAN_MSGOBJECT packet0, packet1;
	int ret, i;

	for( i = 0; i < CAN_ERROR_DETECT_TEST_NUM; i++ )
	{
		packet0.ide = 0;
		packet0.rtr = 0;
		if(1 == ide)
			packet0.id = rand_ul()%CAN_BUS_TEST_EXT_ID_MAX;
		else
			packet0.id = rand_ul()%CAN_BUS_TEST_NORMAL_ID_MAX;
		if(packet0.id > CAN_BUS_TEST_NORMAL_ID_MAX)
			packet0.ide = 1;
		packet0.dlc = rand_ul()%9;
		packet0.dataHigh = rand_ul();
		packet0.dataLow = rand_ul();

		packet1.id = packet0.id - 1;
		packet1.ide = packet0.ide;
		packet1.rtr = 0;
		packet1.dlc = rand_ul()%9;
		packet1.dataHigh = rand_ul();
		packet1.dataLow = rand_ul();
		DebugMsg("can 0 id(0x%x) \r\n", packet0.id);
		DebugMsg("can 0 dlc(%d) data(0x%x) (0x%x) \r\n",packet0.dlc, packet0.dataHigh, packet0.dataLow);
		DebugMsg("can 1 id(0x%x) \r\n", packet1.id);
		DebugMsg("can 1 dlc(%d) data(0x%x) (0x%x) \r\n",packet1.dlc, packet1.dataHigh, packet1.dataLow);

		ret = CAN_ArbTestFunction( pCan0Handle, &packet0,
			pCan1Handle, &packet1, CAN_ERROR_TEST_ARB_BUF_NUM, CAN_SEND_NORMAL );
		if ( CANmod3_OK != ret)
		{
			DebugMsg("send failed, ret is 0x%x \r\n", ret);
			if(CANmod3_OK != CAN_AbortTxBufferN(pCan0Handle, CAN_ERROR_TEST_ARB_BUF_NUM))
				DebugMsg("abort tx message failed \r\n");
			if(CANmod3_OK != CAN_AbortTxBufferN(pCan1Handle, CAN_ERROR_TEST_ARB_BUF_NUM))
				DebugMsg("abort tx message failed \r\n");
		}
		DebugMsg("test time(%d) \r\n", i);
		vTaskDelayUntil( &xLastWakeTime, CAN_ERROR_TEST_TIMEOUT );
	}
}

void canbus_sw_test_error_detect_arb(void *pvParameters)
{
	for(;;)
	{
		DebugMsg("can 0 is high priority...\r\n");
		DebugMsg("normal id:\r\n");
		canbus_0_error_detect_test_arb(0);
		DebugMsg("extend id:\r\n");
		canbus_0_error_detect_test_arb(1);
		DebugMsg("can 1 is high priority...\r\n");
		DebugMsg("normal id:\r\n");
		canbus_1_error_detect_test_arb(0);
		DebugMsg("extend id:\r\n");
		canbus_1_error_detect_test_arb(1);
		DebugMsg("can arb error detect finish.\r\n");
		for(;;);
	}
}

bool canbus_sw_test_error_detect_arb_start(void)
{
	DebugMsg("can arb error detect start.\r\n");
	if( !xCanSWErrorArbTask )
	xTaskCreate( canbus_sw_test_error_detect_arb, 0, configMINIMAL_STACK_SIZE,
			NULL, tskIDLE_PRIORITY + 1 , &xCanSWErrorArbTask );
	return true;
}


static void canbus_0_error_detect_test_sst( int ide )
{
	portTickType xLastWakeTime = xTaskGetTickCount();
	CAN_MSGOBJECT packet0, packet1;
	int ret, i;

	for( i = 0; i < CAN_ERROR_DETECT_TEST_NUM; i++ )
	{
		packet0.ide = 0;
		packet0.rtr = 0;
		if(1 == ide)
			packet0.id = rand_ul()%CAN_BUS_TEST_EXT_ID_MAX;
		else
			packet0.id = rand_ul()%CAN_BUS_TEST_NORMAL_ID_MAX;
		DebugMsg("can 0 id(0x%x) \r\n", packet0.id);
		//packet0.id = 0x11;
		if(packet0.id > CAN_BUS_TEST_NORMAL_ID_MAX)
			packet0.ide = 1;
		packet0.dlc = rand_ul()%9;
		packet0.dataHigh = rand_ul();
		packet0.dataLow = rand_ul();
		//DebugMsg("can 0 data(0x%x) (0x%x) \r\n", packet0.dataHigh, packet0.dataLow);

		packet1.id = packet0.id + 1;
		DebugMsg("can 1 id(0x%x) \r\n", packet1.id);
		packet1.rtr = 0;
		packet1.ide = packet0.ide;
		packet1.dlc = rand_ul()%9;
		packet1.dataHigh = rand_ul();
		packet1.dataLow = rand_ul();

		ret = CAN_ArbTestFunction( pCan0Handle, &packet0,
			pCan1Handle, &packet1, CAN_ERROR_TEST_SST_BUF_NUM, CAN_SEND_SST );
		if ( CANmod3_OK != ret)
			DebugMsg("send failed, ret is 0x%x \r\n", ret);
		DebugMsg("test time(%d) \r\n", i);
		vTaskDelayUntil( &xLastWakeTime, CAN_ERROR_TEST_TIMEOUT );
	}
}

static void canbus_1_error_detect_test_sst( int ide )
{
	portTickType xLastWakeTime = xTaskGetTickCount();
	CAN_MSGOBJECT packet0, packet1;
	int ret, i;

	for( i = 0; i < CAN_ERROR_DETECT_TEST_NUM; i++ )
	{
		packet0.ide = 0;
		packet0.rtr = 0;
		if(1 == ide)
			packet0.id = rand_ul()%CAN_BUS_TEST_EXT_ID_MAX;
		else
			packet0.id = rand_ul()%CAN_BUS_TEST_NORMAL_ID_MAX;
		if(packet0.id > CAN_BUS_TEST_NORMAL_ID_MAX)
			packet0.ide = 1;
		packet0.dlc = rand_ul()%9;
		packet0.dataHigh = rand_ul();
		packet0.dataLow = rand_ul();

		packet1.id = packet0.id - 1;
		packet1.ide = packet0.ide;
		packet1.rtr = 0;
		packet1.dlc = rand_ul()%9;
		packet1.dataHigh = rand_ul();
		packet1.dataLow = rand_ul();

		ret = CAN_ArbTestFunction( pCan0Handle, &packet0,
			pCan1Handle, &packet1, CAN_ERROR_TEST_SST_BUF_NUM, CAN_SEND_SST );
		if ( CANmod3_OK != ret)
			DebugMsg("send failed, ret is 0x%x \r\n", ret);
		DebugMsg("test time(%d) \r\n", i);
		vTaskDelayUntil( &xLastWakeTime, CAN_ERROR_TEST_TIMEOUT );
	}
}

void canbus_sw_test_error_detect_sst(void *pvParameters)
{
	for(;;)
	{
		DebugMsg("can 0 is high priority...\r\n");
		DebugMsg("normal id:\r\n");
		canbus_0_error_detect_test_sst(0);
		DebugMsg("extend id:\r\n");
		canbus_0_error_detect_test_sst(1);
		DebugMsg("can 1 is high priority...\r\n");
		DebugMsg("normal id:\r\n");
		canbus_1_error_detect_test_sst(0);
		DebugMsg("extend id:\r\n");
		canbus_1_error_detect_test_sst(1);
		DebugMsg("can sst error detect finish.\r\n");
		for(;;);
	}
}

bool canbus_sw_test_error_detect_sst_start(void)
{
	DebugMsg("can sst error detect start.\r\n");
	if( !xCanSWErrorSSTTask )
		xTaskCreate( canbus_sw_test_error_detect_sst, 0, configMINIMAL_STACK_SIZE,
			NULL, tskIDLE_PRIORITY + 1 ,&xCanSWErrorSSTTask );
	return true;
}

static void canbus_sw_test_overload_detect_rx( void* pvParameters )
{
	portTickType xLastWakeTime = xTaskGetTickCount();
	CAN_MSGOBJECT rx_packet;
	CAN_FILTEROBJECT Filter;
	CAN_HANDLE *pCanHandle;

	pCanHandle = (CAN_HANDLE *)pvParameters;
	Filter.amr.l = 0xffffffff;
	Filter.amr.normal_id = CAN_ID_FOR_OVER_LOAD;
	Filter.acr.l = 0;
	Filter.acr.normal_id = CAN_ID_FOR_OVER_LOAD;
	Filter.amcr_d.mask = 0xffff;
	Filter.amcr_d.code = 0;

	xQueueHandle queue = CAN_ReceiveQueueCreate(pCanHandle, &Filter, CAN_ERROR_TEST_OVER_LOAD_BUF_NUM, 1);
	if(queue == NULL)
	{
		DebugMsg( "receive function create queue failed.\r\n" );
		while(1);
	}
	for( ;; )
	{
		xQueueReceive(queue, &rx_packet, portMAX_DELAY);
		DebugMsg( "can(%d) receive id is 0x%x, data is 0x%x, 0x%x\r\n", pCanHandle->can_port_num,
			rx_packet.id, rx_packet.dataHigh, rx_packet.dataLow );
		vTaskDelayUntil( &xLastWakeTime, 200 );
	}
}

static void canbus_sw_test_overload_detect_tx( void* pvParameters )
{
	CAN_MSGOBJECT packet;
	CAN_HANDLE *pCanHandle;
	int ret;

	pCanHandle = (CAN_HANDLE *)pvParameters;

	packet.ide = 0;
	packet.id = CAN_ID_FOR_OVER_LOAD;

    	for( ;; )
	{
		packet.dlc = rand_ul()%9;
		packet.dataHigh = rand_ul();
		packet.dataLow = rand_ul();
		ret = CAN_Send(pCanHandle, &packet, CAN_ERROR_TEST_OVER_LOAD_BUF_NUM, CAN_SEND_NORMAL);
		if ( CANmod3_OK != ret)
			DebugMsg("send failed, ret is 0x%x \r\n", ret);
	}
}

bool canbus_sw_test_overload_detect_start(void)
{
	DebugMsg("can over load message detect start.\r\n");
	if( !xCan0SWOverloadRxTask )
		xTaskCreate( canbus_sw_test_overload_detect_rx, 0, configMINIMAL_STACK_SIZE,
			(void *)pCan0Handle, tskIDLE_PRIORITY + 1 , &xCan0SWOverloadRxTask );
	if( !xCan0SWOverloadTxTask )
		xTaskCreate( canbus_sw_test_overload_detect_tx, 0, configMINIMAL_STACK_SIZE,
			(void *)pCan0Handle, tskIDLE_PRIORITY + 1 , &xCan0SWOverloadTxTask );
	if( !xCan1SWOverloadRxTask )
		xTaskCreate( canbus_sw_test_overload_detect_rx, 0, configMINIMAL_STACK_SIZE,
			(void *)pCan1Handle, tskIDLE_PRIORITY + 1 , &xCan1SWOverloadRxTask );
	if( !xCan1SWOverloadTxTask )
		xTaskCreate( canbus_sw_test_overload_detect_tx, 0, configMINIMAL_STACK_SIZE,
			(void *)pCan1Handle, tskIDLE_PRIORITY + 1 , &xCan1SWOverloadTxTask );
	return true;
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

	xQueueHandle queue = CAN_ReceiveQueueCreate(pCanHandle, &Filter, CAN_ERROR_TEST_REC_BUF_NUM, 4);
	if(queue == NULL)
	{
		DebugMsg( "receive function create queue failed.\r\n" );
		while(1);
	}
	for( ;; )
	{
		xQueueReceive(queue, &rx_packet, portMAX_DELAY);
		DebugMsg( "can(%d) receive id is 0x%x, dlc is %d, data is 0x%x, 0x%x\r\n",
		pCanHandle->can_port_num, rx_packet.id, rx_packet.dlc,
		rx_packet.dataHigh, rx_packet.dataLow );
	}
}

bool canbus_sw_test_error_detect_start(void)
{
	canbus_test_init( CAN_SPEED_40M_125K, CAN_SPEED_48M_125K, 16, 16 );

	CAN_Start(pCan0Handle, CANOP_MODE_NORMAL);

	CAN_Start(pCan1Handle, CANOP_MODE_NORMAL);

	if( !xCan0ReceiveTask )
		xTaskCreate( receive_function, 	0, configMINIMAL_STACK_SIZE,
			( void * )pCan0Handle, tskIDLE_PRIORITY + 1 , &xCan0ReceiveTask );
	if( !xCan1ReceiveTask )
		xTaskCreate( receive_function, 	0, configMINIMAL_STACK_SIZE,
			( void * )pCan1Handle, tskIDLE_PRIORITY + 1 , &xCan1ReceiveTask );
	return true;
}

void canbus_sw_test_error_detect_stop( void )
{
	if( xCan0ReceiveTask )
	{
		vTaskDelete( xCan0ReceiveTask );
		xCan0ReceiveTask = NULL;
	}

	if( xCan1ReceiveTask )
	{
		vTaskDelete( xCan1ReceiveTask );
		xCan1ReceiveTask = NULL;
	}

	if( xCanSWErrorArbTask )
	{
		vTaskDelete( xCanSWErrorArbTask );
		xCanSWErrorArbTask = NULL;
	}

	if( xCanSWErrorSSTTask )
	{
		vTaskDelete( xCanSWErrorSSTTask );
		xCanSWErrorSSTTask = NULL;
	}

	if( xCan0SWOverloadRxTask )
	{
		vTaskDelete( xCan0SWOverloadRxTask );
		xCan0SWOverloadRxTask = NULL;
	}

	if( xCan0SWOverloadTxTask )
	{
		vTaskDelete( xCan0SWOverloadTxTask );
		xCan0SWOverloadTxTask = NULL;
	}

	if( xCan1SWOverloadRxTask )
	{
		vTaskDelete( xCan1SWOverloadRxTask );
		xCan1SWOverloadRxTask = NULL;
	}

	if( xCan1SWOverloadTxTask )
	{
		vTaskDelete( xCan1SWOverloadTxTask );
		xCan1SWOverloadTxTask = NULL;
	}

	CAN_Stop( pCan0Handle );

	CAN_Stop( pCan1Handle );

	canbus_test_deinit();
}
