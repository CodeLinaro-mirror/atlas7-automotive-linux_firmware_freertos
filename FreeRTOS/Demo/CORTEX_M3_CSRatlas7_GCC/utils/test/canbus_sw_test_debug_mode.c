/******************************************************************************
 * canbus_sw_test_debug_mode.c - Library for CANBUS debug mode test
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
#include "canbus_test_lib.h"
#include "canbus_sw_test_debug_mode.h"

extern CAN_HANDLE*  pCan0Handle;
extern CAN_HANDLE*  pCan1Handle;

static xTaskHandle xCan0ReceiveTask = NULL;
static xTaskHandle xCan1ReceiveTask = NULL;
/*-----------------------------------------------------------*/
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

	xQueueHandle queue = CAN_ReceiveQueueCreate(pCanHandle, &Filter, 2, 4);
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
		DebugMsg( "can(%d) receive id(0x%x), dlc(%d),data is 0x%x, 0x%x\r\n", pCanHandle->ucCanPortNum,
			rx_packet.id, rx_packet.dlc, rx_packet.dataHigh, rx_packet.dataLow );
	}
 }

bool canbus_debug_mode_test_start( int can0_clk, int can1_clk )
{
	canbus_test_init( can0_clk, can1_clk, 16, 16 );

	CAN_Start(pCan0Handle, CANOP_MODE_NORMAL);

	CAN_Start(pCan1Handle, CANOP_MODE_NORMAL);

	if( !xCan0ReceiveTask )
		xTaskCreate( receive_function, 	0, configMINIMAL_STACK_SIZE,
			( void * )pCan0Handle, tskIDLE_PRIORITY + 1 , &xCan0ReceiveTask );

	if( !xCan1ReceiveTask )
		xTaskCreate( receive_function, 	0, configMINIMAL_STACK_SIZE,
			( void * )pCan1Handle, tskIDLE_PRIORITY + 1 , NULL );

	return true;
}

void canbus_debug_mode_test_stop( void )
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

	CAN_Stop( pCan0Handle );

	CAN_Stop( pCan1Handle );

	canbus_test_deinit();
}
