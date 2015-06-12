/******************************************************************************
 * canbus_test_lib.c - Library for CANBUS test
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

/*-----------------------------------------------------------*/
void receive_function( void* pvPort )
{
	CAN_MSGOBJECT rx_packet;
	CAN_FILTEROBJECT Filter;
	int port = (int)pvPort;

	Filter.amr.l = 0xffffffff;
	Filter.acr.l = 0;
	Filter.amcr_d.mask = 0xffff;
	Filter.amcr_d.code = 0;

	xQueueHandle queue = CAN_ReceiveQueueCreate( port, &Filter, 31, 32 );
	if(queue == NULL)
	{
		DebugMsg( "receive function create queue failed.\r\n" );
		while(1);
	}
	for( ;; )
	{
		xQueueReceive(queue, &rx_packet, portMAX_DELAY);
		DebugMsg( "can(%d) receive id is 0x%x, dlc is %d, data is 0x%x, 0x%x\r\n",
		port, rx_packet.id, rx_packet.dlc,
		rx_packet.dataHigh, rx_packet.dataLow );
	}
}

void canbus_test_init( int can0_clk, int can1_clk )
{
	CAN_Init( CAN_PORT0, can0_clk | CAN_AUTO_RESTART | CAN_BIG_ENDIAN,
				(PCAN_CONFIG_REG)0, 0, 0 );

	CAN_Init( CAN_PORT1, can1_clk | CAN_AUTO_RESTART | CAN_BIG_ENDIAN,
				(PCAN_CONFIG_REG)0, 0, 0 );

	CAN_Start( CAN_PORT0, CANOP_MODE_NORMAL );

	CAN_Start( CAN_PORT1, CANOP_MODE_NORMAL );
}

