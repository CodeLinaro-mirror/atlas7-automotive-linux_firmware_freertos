/******************************************************************************
 * canbus_core_test_link.c -  Util for CANBUS core validation test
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
#include "FreeRTOS_CLI.h"

/* Library include files. */
#include "ctypes.h"
#include "debug.h"

#include "canbus.h"
#include "canbus_core_test_lib.h"
#include "canbus_core_test_link.h"

static xTaskHandle xCanSWLinkTask = NULL;
extern int g_rx_basic_can_mb;
/*-----------------------------------------------------------*/

static bool
canbus_link_cfg_test( int rx_port,
			xQueueHandle queue,
			int tx_port,
			int buf_num )
{
	int i, j, cfg;

	int can0_clk[] = { CAN_SPEED_40M_125K, CAN_SPEED_40M_1M };

	int can1_clk[] = { CAN_SPEED_48M_125K, CAN_SPEED_48M_1M };
	char *baud[] = { "125K", "1M" };


	for( i = 0; i < sizeof(can0_clk)/sizeof(int); i++)
	{
		for( j = 0; j < 2; j++ )
		{
			if( 0 == j )
				cfg = CAN_BIG_ENDIAN;
			else
				cfg = CAN_LITTLE_ENDIAN;

			DebugMsg( "buffer(%d) re-configure core configure:\r\n", buf_num );
			DebugMsg( "baudrate is %s\r\n", baud[i] );
			DebugMsg( "work mode is %s\r\n", ((0 == j)?"Big":"Little"));
			if( configCPU_CLOCK_HZ == 192000000 )
				xCanReConfigCoreInRunning( CAN_PORT0, cfg | can1_clk[i] | CAN_AUTO_RESTART );
			else
				xCanReConfigCoreInRunning( CAN_PORT0, cfg | can0_clk[i] | CAN_AUTO_RESTART );
			xCanReConfigCoreInRunning( CAN_PORT1, cfg | can1_clk[i] | CAN_AUTO_RESTART );

			if( false == canbus_basic_data_test( rx_port, queue, tx_port, buf_num, j ))
			{
				DebugMsg( "data test failed\r\n");
				return false;
			}
			if( false == canbus_basic_rtr_test( rx_port, queue, tx_port, buf_num ))
			{
				DebugMsg( "rtr test failed\r\n");
				return false;
			}
			if( false == canbus_basic_filter_test( rx_port, queue, tx_port, buf_num, j ))
			{
				DebugMsg( "filter test failed\r\n");
				return false;
			}
		}
	}
	return true;
}

static bool canbus_link_buffer_test( int rx_port, int tx_port )
{
	CAN_FILTEROBJECT Filter;
	xQueueHandle queue = NULL;

	Filter.amr.l = 0xffffffff;
	Filter.acr.l = 0;
	Filter.amcr_d.mask = 0xffff;
	Filter.amcr_d.code = 0;
	queue = xCanReceiveQueueCreate( rx_port, &Filter, 31, 32 );

	if( NULL == queue )
	{
		DebugMsg( "create queue failed.\r\n");
		return false;
	}
	if( false == canbus_link_cfg_test( rx_port, queue, tx_port, 31 ))
		return false;
	return true;
}


static void canbus_link_test( void *pvParameters )
{
	for(;;)
	{
		DebugMsg( "can bus basic link test start, can0 is rx, can1 is tx\r\n");
		if( false == canbus_link_buffer_test( CAN_PORT0, CAN_PORT1 ))
			break;
		DebugMsg( "can bus basic link test start, can1 is rx, can0 is tx\r\n");
		if( false == canbus_link_buffer_test( CAN_PORT1, CAN_PORT0 ))
			break;
		DebugMsg( "can bus basic link test success.\r\n");
		while(1);
	}
	DebugMsg( "can bus basic link test failed\r\n");
	while(1);
}

bool canbus_core_test_link_start( int basic_can_num )
{
	g_rx_basic_can_mb = basic_can_num;

	xCanInit( CAN_PORT0, CAN_SPEED_48M_125K | CAN_AUTO_RESTART | CAN_BIG_ENDIAN,
				(PCAN_CONFIG_REG)0, basic_can_num, 0 );

	xCanInit( CAN_PORT1, CAN_SPEED_48M_125K | CAN_AUTO_RESTART | CAN_BIG_ENDIAN,
				(PCAN_CONFIG_REG)0, basic_can_num, 0 );

	xCanStart( CAN_PORT0, CANOP_MODE_NORMAL );

	xCanStart( CAN_PORT1, CANOP_MODE_NORMAL );

	if( !xCanSWLinkTask )
		xTaskCreate( canbus_link_test, 0, configMINIMAL_STACK_SIZE + 256,
			NULL, tskIDLE_PRIORITY + 1, &xCanSWLinkTask );

	return true;
}


void canbus_core_test_link_stop( void )
{
	if( xCanSWLinkTask )
	{
		vTaskDelete( xCanSWLinkTask );
		xCanSWLinkTask = NULL;
	}

	xCanStop( CAN_PORT0 );
	xCanStop( CAN_PORT1 );

	xCanDeinit( CAN_PORT0 );
	xCanDeinit( CAN_PORT1 );

}
