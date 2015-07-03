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

static xTaskHandle xCan0ReceiveTask = NULL;
static xTaskHandle xCan1ReceiveTask = NULL;
/*-----------------------------------------------------------*/
bool canbus_debug_mode_test_start()
{
	if( !xCan0ReceiveTask )
		xTaskCreate( receive_function, 	0, configMINIMAL_STACK_SIZE,
			( void* )CAN_PORT0, tskIDLE_PRIORITY + 1 , &xCan0ReceiveTask );

	if( !xCan1ReceiveTask )
		xTaskCreate( receive_function, 	0, configMINIMAL_STACK_SIZE,
			( void* )CAN_PORT1, tskIDLE_PRIORITY + 1 , NULL );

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

	xCanStop( CAN_PORT0 );
	xCanStop( CAN_PORT1 );

	xCanDeinit( CAN_PORT0 );
	xCanDeinit( CAN_PORT1 );

}
