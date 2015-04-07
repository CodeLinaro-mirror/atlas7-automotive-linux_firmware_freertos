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

static CAN_HANDLE*  pCan0Handle = NULL;
static CAN_HANDLE*  pCan1Handle = NULL;

/*-----------------------------------------------------------*/
int can_debug_send_msg( int port, PCAN_MSGOBJECT pMsg, int buf)
{
	if( port == CAN_PORT0 )
		return CAN_Send(pCan0Handle, pMsg, buf, CAN_SEND_NORMAL);
	else
		return CAN_Send(pCan1Handle, pMsg, buf, CAN_SEND_NORMAL);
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
		DebugMsg( "can(%d) receive id(0x%x), dlc(%d),data is 0x%x, 0x%x\r\n", pCanHandle->can_port_num,
			rx_packet.id, rx_packet.dlc, rx_packet.dataHigh, rx_packet.dataLow );
	}
 }

bool canbus_debug_mode_test_init(int can0_clk, int can1_clk)
{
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

	return true;
}

void can_debug_mode(int port_num, int mode)
{
	if( 0 == port_num )
	{
		CAN_Stop( pCan0Handle );
		CAN_Start( pCan0Handle, mode );
	}
	else
	{
		CAN_Stop( pCan1Handle );
		CAN_Start( pCan1Handle, mode );
	}
}
