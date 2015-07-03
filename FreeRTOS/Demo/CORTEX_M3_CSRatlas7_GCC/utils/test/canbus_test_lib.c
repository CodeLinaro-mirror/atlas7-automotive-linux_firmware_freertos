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
#include "soc_pwrc_retain.h"
#include "soc_ipc.h"
#include "io.h"
#include "pm.h"

#include "canbus.h"

/*-----------------------------------------------------------*/
void canbus_trigger_rearview( bool en )
{
	u32 reg;

	/* Trigger interrupt to remote side */
	reg = SOC_REG(PWRC_PM_IPC_OPCODE);
	reg &= 0x7fffffff;
	SOC_REG(PWRC_PM_IPC_OPCODE) = reg | ( en << 31 );
	DebugMsg( "pm ipc is 0x%x.\r\n", (UINT32)SOC_REG(PWRC_PM_IPC_OPCODE) );
	/* Trigger interrupt to remote side */
	SOC_REG(A7DA_IPC_TRGT1_INIT2_2) = 0x01;
}

void receive_function( void* pvPort )
{
	CAN_MSGOBJECT rx_packet;
	CAN_FILTEROBJECT Filter;
	int port = (int)pvPort;

	Filter.amr.l = 0xffffffff;
	Filter.acr.l = 0;
	Filter.amcr_d.mask = 0xffff;
	Filter.amcr_d.code = 0;

	xQueueHandle queue = xCanReceiveQueueCreate( port, &Filter, 31, 32 );
	if(queue == NULL)
	{
		DebugMsg( "receive function create queue failed.\r\n" );
		while(1);
	}
	for( ;; )
	{
		xQueueReceive(queue, &rx_packet, portMAX_DELAY);
		if( CANBUS_ID_REARVIEW_START == rx_packet.id )
			canbus_trigger_rearview(1);
		else if ( CANBUS_ID_REARVIEW_STOP == rx_packet.id )
			canbus_trigger_rearview(0);

		DebugMsg( "can(%d) receive id is 0x%x, dlc is %d, data is 0x%x, 0x%x\r\n",
		port, rx_packet.id, rx_packet.dlc,
		rx_packet.dataHigh, rx_packet.dataLow );
	}
}

void canbus_test_init( int can0_clk, int can1_clk )
{
	xCanInit( CAN_PORT0, can0_clk | CAN_AUTO_RESTART | CAN_BIG_ENDIAN,
				(PCAN_CONFIG_REG)0, 0, 0 );

	xCanInit( CAN_PORT1, can1_clk | CAN_AUTO_RESTART | CAN_BIG_ENDIAN,
				(PCAN_CONFIG_REG)0, 0, 0 );

	xCanStart( CAN_PORT0, CANOP_MODE_NORMAL );

	xCanStart( CAN_PORT1, CANOP_MODE_NORMAL );
}

