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
#include "canbus_sw_test_lib.h"
#include "canbus_sw_test_link.h"

static CAN_HANDLE*  pCan0Handle = NULL;
static CAN_HANDLE*  pCan1Handle = NULL;

/*-----------------------------------------------------------*/

static bool
canbus_link_cfg_test( CAN_HANDLE*  pRxHandle,
			xQueueHandle queue,
			CAN_HANDLE*  pTxHandle,
			int buf_num )
{
	int i, j, cfg;
	int can0_clk[] = { CAN_SPEED_40M_5K, CAN_SPEED_40M_10K, CAN_SPEED_40M_20K,
			CAN_SPEED_40M_50K, CAN_SPEED_40M_100K, CAN_SPEED_40M_125K,
			CAN_SPEED_40M_250K, CAN_SPEED_40M_500K, CAN_SPEED_40M_800K,
			CAN_SPEED_40M_1M};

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
	num = 32 - pRxHandle->pmod3_can->basic_can_rx_mb;
	queue = CAN_ReceiveQueueCreate( pRxHandle, &Filter, num, pRxHandle->pmod3_can->basic_can_rx_mb );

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

bool canbus_link_start( void )
{
	xTaskCreate( canbus_link_test, 0, configMINIMAL_STACK_SIZE + 1024,
		NULL, tskIDLE_PRIORITY + 1, NULL );
	return true;
}

bool canbus_sw_test_link_init( int basic_can_num )
{
	if( (NULL != pCan0Handle) && (NULL != pCan1Handle) )
		return false;
	pCan0Handle = CAN_Init(CAN_PORT0,
			CAN_SPEED_40M_125K | CAN_AUTO_RESTART | CAN_BIG_ENDIAN | CAN_ARB_FIXED_PRIO,
			(PCAN_CONFIG_REG)0,
			basic_can_num,
			basic_can_num);

	if ( NULL == pCan0Handle )
	{
		DebugMsg("can 0 init failed \r\n");
		return false;
	}

	CAN_Start(pCan0Handle, CANOP_MODE_NORMAL);

	pCan1Handle = CAN_Init(CAN_PORT1,
			CAN_SPEED_48M_125K | CAN_AUTO_RESTART | CAN_BIG_ENDIAN | CAN_ARB_FIXED_PRIO ,
			(PCAN_CONFIG_REG)0,
			basic_can_num,
			basic_can_num);
	if (NULL == pCan1Handle)
	{
		DebugMsg("can 1 init failed \r\n");
		return false;
	}

	CAN_Start(pCan1Handle, CANOP_MODE_NORMAL);

	return true;
}


