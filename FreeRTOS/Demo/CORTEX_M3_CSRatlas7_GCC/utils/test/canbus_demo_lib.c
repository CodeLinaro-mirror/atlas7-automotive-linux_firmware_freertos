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
#include "soc_pwrc_retain.h"
#include "soc_ipc.h"
#include "io.h"
#include "pm.h"

#include "canbus.h"
#include "canbus_test_lib.h"

static xTaskHandle xCan0ReceiveTask = NULL;
static xTaskHandle xCan1ReceiveTask = NULL;
extern CAN_HANDLE*  pCan0Handle;
extern CAN_HANDLE*  pCan1Handle;

/*-----------------------------------------------------------*/
static void canbus_trigger_rearview( bool en )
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

	xQueueHandle queue = CAN_ReceiveQueueCreate(pCanHandle, &Filter, 20, 4);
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
		if( CANBUS_ID_REARVIEW_START == rx_packet.id )
			canbus_trigger_rearview(1);
		else if ( CANBUS_ID_REARVIEW_STOP == rx_packet.id )
			canbus_trigger_rearview(0);

		DebugMsg( "can(%d) receive id(0x%x), dlc(%d),data is 0x%x, 0x%x\r\n", pCanHandle->ucCanPortNum,
			rx_packet.id, rx_packet.dlc, rx_packet.dataHigh, rx_packet.dataLow );
	}
}

void canbus_demo_start( int can0_clk, int can1_clk )
{
	canbus_test_init( can0_clk, can1_clk, 20, 20 );

	CAN_Start( pCan0Handle, CANOP_MODE_NORMAL );

	CAN_Start( pCan1Handle, CANOP_MODE_NORMAL );

	if( CANBUS_TRIGGER_REARVIEW_MAGIC == MEM( PM_ARG_CAN_TRIGGER_REARVIEW ) )
	{
		DebugMsg( "CANbus triger rearview\r\n" );
		canbus_trigger_rearview( 1 );
	}

	if( !xCan0ReceiveTask )
		xTaskCreate( receive_function, 0, configMINIMAL_STACK_SIZE,
			( void * )pCan0Handle, tskIDLE_PRIORITY + 1, &xCan0ReceiveTask );
	else
		DebugMsg( "CAN 0 receiver task handle is not NULL\r\n" );

	if( !xCan1ReceiveTask )
		xTaskCreate( receive_function, 0, configMINIMAL_STACK_SIZE,
			( void * )pCan1Handle, tskIDLE_PRIORITY + 1, &xCan1ReceiveTask );
	else
		DebugMsg( "CAN 1 receiver task handle is not NULL\r\n" );
}

void canbus_demo_stop()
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
