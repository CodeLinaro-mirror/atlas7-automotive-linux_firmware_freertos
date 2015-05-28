/******************************************************************************
 * canbus_sw_test_link.c - Util for Software team (core validation) CANBUS test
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
#include "canbus_test_lib.h"
#include "canbus_sw_test_lib.h"
#include "canbus_sw_test_link.h"

extern CAN_HANDLE*  pCan0Handle;
extern CAN_HANDLE*  pCan1Handle;

static xTaskHandle xCanSWLinkTask = NULL;
/*-----------------------------------------------------------*/

static bool
canbus_link_cfg_test( CAN_HANDLE*  pRxHandle,
			xQueueHandle queue,
			CAN_HANDLE*  pTxHandle,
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
			CAN_ReConfigCoreInRunning( pCan0Handle, cfg | can0_clk[i] | CAN_AUTO_RESTART );
			CAN_ReConfigCoreInRunning( pCan1Handle, cfg | can1_clk[i] | CAN_AUTO_RESTART );

			if( false == canbus_basic_data_test( pRxHandle, queue, pTxHandle, buf_num, j ))
			{
				DebugMsg( "data test failed\r\n");
				return false;
			}
			if( false == canbus_basic_rtr_test( pRxHandle, queue, pTxHandle, buf_num ))
			{
				DebugMsg( "rtr test failed\r\n");
				return false;
			}
			if( false == canbus_basic_filter_test( pRxHandle, queue, pTxHandle, buf_num, j ))
			{
				DebugMsg( "filter test failed\r\n");
				return false;
			}
		}
	}
	return true;
}
static bool canbus_link_buffer_test(CAN_HANDLE *pRxHandle, CAN_HANDLE *pTxHandle)
{
	int num;
	CAN_FILTEROBJECT Filter;
	xQueueHandle queue = NULL;

	Filter.amr.l = 0xffffffff;
	Filter.acr.l = 0;
	Filter.amcr_d.mask = 0xffff;
	Filter.amcr_d.code = 0;
	num = 32 - pRxHandle->CanMod3Instance.basic_can_rx_mb;
	queue = CAN_ReceiveQueueCreate( pRxHandle, &Filter, num, pRxHandle->CanMod3Instance.basic_can_rx_mb );

	DebugMsg( "buffer number is %d\r\n", num);
	if( NULL == queue )
	{
		DebugMsg( "create queue failed.\r\n");
		return false;
	}
	if( false == canbus_link_cfg_test( pRxHandle, queue, pTxHandle, num ))
		return false;
	return true;
}


static void canbus_link_test( void *pvParameters )
{
	for(;;)
	{
		DebugMsg( "can bus basic link test start, can0 is rx, can1 is tx\r\n");
		if( false == canbus_link_buffer_test( pCan0Handle, pCan1Handle ))
			break;
		DebugMsg( "can bus basic link test start, can1 is rx, can0 is tx\r\n");
		if( false == canbus_link_buffer_test( pCan1Handle, pCan0Handle ))
			break;
		DebugMsg( "can bus basic link test success.\r\n");
		while(1);
	}
	DebugMsg( "can bus basic link test failed\r\n");
	while(1);
}

bool canbus_sw_test_link_start( int basic_can_num )
{
	canbus_test_init( CAN_SPEED_40M_125K, CAN_SPEED_48M_125K,
			basic_can_num, basic_can_num );

	CAN_Start(pCan0Handle, CANOP_MODE_NORMAL);

	CAN_Start(pCan1Handle, CANOP_MODE_NORMAL);

	if( !xCanSWLinkTask )
		xTaskCreate( canbus_link_test, 0, configMINIMAL_STACK_SIZE + 1024,
			NULL, tskIDLE_PRIORITY + 1, &xCanSWLinkTask );

	return true;
}


void canbus_sw_test_link_stop( void )
{
	if( xCanSWLinkTask )
	{
		vTaskDelete( xCanSWLinkTask );
		xCanSWLinkTask = NULL;
	}

	CAN_Stop( pCan0Handle );

	CAN_Stop( pCan1Handle );

	canbus_test_deinit();
}
