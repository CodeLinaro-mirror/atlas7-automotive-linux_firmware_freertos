/******************************************************************************
 * canbus_core_test_basic.c - Util for CANBUS core validation test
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
#include "FreeRTOS-Plus-CLI/FreeRTOS_CLI.h"

/* Library include files. */
#include "ctypes.h"
#include "debug.h"

#include "canbus.h"
#include "canbus_core_test_lib.h"
#include "canbus_core_test_basic.h"

static xTaskHandle xCanSWBasicTestTask = NULL;
/*-----------------------------------------------------------*/
static int
canbus_basic_cfg_test( int rx_port,
			xQueueHandle queue,
			int tx_port,
			int buf_num )
{
	int i, j, cfg;
	#if 0
	int can0_clk[] = { CAN_SPEED_40M_5K, CAN_SPEED_40M_10K, CAN_SPEED_40M_20K,
			CAN_SPEED_40M_50K, CAN_SPEED_40M_100K, CAN_SPEED_40M_125K,
			CAN_SPEED_40M_250K, CAN_SPEED_40M_500K, CAN_SPEED_40M_800K,
			CAN_SPEED_40M_1M};
	#endif

	int can0_clk[] = { CAN_SPEED_48M_5K, CAN_SPEED_48M_10K, CAN_SPEED_48M_20K,
			CAN_SPEED_48M_50K, CAN_SPEED_48M_100K, CAN_SPEED_48M_125K,
			CAN_SPEED_48M_250K, CAN_SPEED_48M_500K, CAN_SPEED_48M_800K,
			CAN_SPEED_48M_1M};

	int can1_clk[] = { CAN_SPEED_48M_5K, CAN_SPEED_48M_10K, CAN_SPEED_48M_20K,
			CAN_SPEED_48M_50K, CAN_SPEED_48M_100K, CAN_SPEED_48M_125K,
			CAN_SPEED_48M_250K, CAN_SPEED_48M_500K, CAN_SPEED_48M_800K,
			CAN_SPEED_48M_1M};

	char *baud[] = { "5K", "10K", "20K", "50K", "100K", "150K", "250K", "500K", "800K", "1M"};
	for( i = 1; i < sizeof(can0_clk)/sizeof(int); i++)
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
			CAN_ReConfigCoreInRunning( CAN_PORT0, cfg | can0_clk[i] | CAN_AUTO_RESTART );
			CAN_ReConfigCoreInRunning( CAN_PORT1, cfg | can1_clk[i] | CAN_AUTO_RESTART );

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

static int canbus_basic_buffer_test( int rx_port, int tx_port )
{
	int num;
	CAN_FILTEROBJECT Filter;
	xQueueHandle queue = NULL;

	for( num=0; num < 32; num++ )
	{
		Filter.amr.l = 0xffffffff;
		Filter.acr.l = 0;
		Filter.amcr_d.mask = 0xffff;
		Filter.amcr_d.code = 0;
		DebugMsg( "buffer number is %d\r\n", num);
		queue = CAN_ReceiveQueueCreate( rx_port, &Filter, num, 4);
		if( NULL == queue )
		{
			DebugMsg( "create queue failed.\r\n");
			return false;
		}
		if( false == canbus_basic_cfg_test( rx_port, queue, tx_port, num ))
			return false;
		CAN_DeleteReceiveQueue(rx_port, num);
	}
	return true;
}

static void canbus_basic_test(void * pvParameters)
{
	for(;;)
	{
		DebugMsg( "can bus basic test start, can0 is rx, can1 is tx\r\n");
		if( false == canbus_basic_buffer_test( CAN_PORT0, CAN_PORT1 ))
			break;
		DebugMsg( "can bus basic test start, can1 is rx, can0 is tx\r\n");
		if( false == canbus_basic_buffer_test( CAN_PORT1, CAN_PORT0 ))
			break;
		DebugMsg( "can bus basic test success.\r\n");
		while(1);
	}
	DebugMsg( "can bus basic test failed\r\n");
	while(1);
}


bool canbus_core_test_basic_start( void )
{
	if( !xCanSWBasicTestTask )
		xTaskCreate( canbus_basic_test, 0, configMINIMAL_STACK_SIZE + 1024,
			NULL, tskIDLE_PRIORITY + 1, &xCanSWBasicTestTask );

	return true;
}

void canbus_core_test_basic_stop( void )
{

	if( xCanSWBasicTestTask )
	{
		vTaskDelete( xCanSWBasicTestTask );
		xCanSWBasicTestTask = NULL;
	}

	CAN_Stop( CAN_PORT0 );
	CAN_Stop( CAN_PORT1 );

	CAN_Deinit( CAN_PORT0 );
	CAN_Deinit( CAN_PORT1 );

}
