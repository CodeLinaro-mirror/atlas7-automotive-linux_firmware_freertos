/******************************************************************************
 * canbus_core_test_debug_mode.c -  Util for CANBUS core validation test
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
#include "canbus_core_test_debug_mode.h"

static xTaskHandle s_xCan0ReceiveTask = NULL;
static xTaskHandle s_xCan1ReceiveTask = NULL;
/*-----------------------------------------------------------*/
void vCanbusDebugModeTestStart( void )
{
	if( !s_xCan0ReceiveTask )
		xTaskCreate( vCanbusReceiveFunction, 	0, configMINIMAL_STACK_SIZE,
			( void* )CAN_PORT0, tskIDLE_PRIORITY + 1 , &s_xCan0ReceiveTask );

	if( !s_xCan1ReceiveTask )
		xTaskCreate( vCanbusReceiveFunction, 	0, configMINIMAL_STACK_SIZE,
			( void* )CAN_PORT1, tskIDLE_PRIORITY + 1 , &s_xCan1ReceiveTask );
}

void vCanbusDebugModeTestStop( void )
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
