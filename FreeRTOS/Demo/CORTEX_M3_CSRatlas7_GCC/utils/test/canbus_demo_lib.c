/******************************************************************************
 * canbus_demo_lib.c - Library for CANBUS demo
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
#include "canbus_demo_lib.h"


static xTaskHandle xCan0ReceiveTask = NULL;
static xTaskHandle xCan1ReceiveTask = NULL;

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

void canbus_demo_start( void )
{
	if( CANBUS_TRIGGER_REARVIEW_MAGIC == MEM( PM_ARG_CAN_TRIGGER_REARVIEW ) )
	{
		DebugMsg( "CANbus triger rearview\r\n" );
		canbus_trigger_rearview( 1 );
	}

	if( !xCan0ReceiveTask )
		xTaskCreate( receive_function, "CAN0RX", configMINIMAL_STACK_SIZE + 128,
			( void* )CAN_PORT0, tskIDLE_PRIORITY + 1, &xCan0ReceiveTask );
	else
		DebugMsg( "CAN 0 receiver task handle is not NULL\r\n" );

	if( !xCan1ReceiveTask )
		xTaskCreate( receive_function, "CAN1RX", configMINIMAL_STACK_SIZE + 128,
			( void* )CAN_PORT1, tskIDLE_PRIORITY + 1, &xCan1ReceiveTask );
	else
		DebugMsg( "CAN 1 receiver task handle is not NULL\r\n" );
}

void canbus_demo_stop( void )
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

	CAN_Stop( CAN_PORT0 );
	CAN_Stop( CAN_PORT1 );

	CAN_Deinit( CAN_PORT0 );
	CAN_Deinit( CAN_PORT1 );
}
