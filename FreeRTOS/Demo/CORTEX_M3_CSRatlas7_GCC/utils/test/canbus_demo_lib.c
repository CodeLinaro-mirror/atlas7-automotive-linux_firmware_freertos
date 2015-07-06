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


static xTaskHandle s_xCan0ReceiveTask = NULL;
static xTaskHandle s_xCan1ReceiveTask = NULL;

/*-----------------------------------------------------------*/
void vCanbusDemoStart( void )
{
	if( CANBUS_TRIGGER_REARVIEW_MAGIC == MEM( PM_ARG_CAN_TRIGGER_REARVIEW ) )
	{
		DebugMsg( "CANbus triger rearview\r\n" );
		vCanbusTriggerRearview( 1 );
	}

	if( !s_xCan0ReceiveTask )
		xTaskCreate( vCanbusReceiveFunction, "CAN0RX", configMINIMAL_STACK_SIZE + 128,
			( void* )CAN_PORT0, tskIDLE_PRIORITY + 1, &s_xCan0ReceiveTask );
	else
		DebugMsg( "CAN 0 receiver task handle is not NULL\r\n" );

	if( !s_xCan1ReceiveTask )
		xTaskCreate( vCanbusReceiveFunction, "CAN1RX", configMINIMAL_STACK_SIZE + 128,
			( void* )CAN_PORT1, tskIDLE_PRIORITY + 1, &s_xCan1ReceiveTask );
	else
		DebugMsg( "CAN 1 receiver task handle is not NULL\r\n" );
}

void vCanbusDemoStop( void )
{
	if( s_xCan0ReceiveTask )
	{
		vTaskDelete( s_xCan0ReceiveTask );
		s_xCan0ReceiveTask = NULL;
	}

	if( s_xCan1ReceiveTask )
	{
		vTaskDelete( s_xCan1ReceiveTask );
		s_xCan1ReceiveTask = NULL;
	}

	xCanStop( CAN_PORT0 );
	xCanStop( CAN_PORT1 );

	xCanDeinit( CAN_PORT0 );
	xCanDeinit( CAN_PORT1 );
}
