/******************************************************************************
 * canbus_sw_test_sst.c - Util for Software team (core validation) CANBUS test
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
#include "misclib.h"

#include "canbus.h"
#include "canbus_sw_test_lib.h"
#include "canbus_sw_test_sst.h"
static CAN_HANDLE*  pCan0Handle = NULL;
static CAN_HANDLE*  pCan1Handle = NULL;

static bool canbus_sst_buffer_test(CAN_HANDLE *pCanHandle)
{
	portTickType xLastWakeTime = xTaskGetTickCount();
	CAN_MSGOBJECT  tx_packet;
	int buf_num;
	int i, ret;

	for( buf_num=0; buf_num < 32; buf_num++ )
	{
		DebugMsg("buffer(%d) test start.\r\n", buf_num);
		for( i = 0; i < CAN_SST_TEST_NUM; i++ )
		{
			tx_packet.dlc = rand_ul()%9;
			tx_packet.rtr = 0;
			tx_packet.ide = 0;
			tx_packet.dataHigh = rand_ul();
			tx_packet.dataLow = rand_ul();
			tx_packet.id = rand_ul()%CAN_BUS_TEST_EXT_ID_MAX;
			if( tx_packet.id > CAN_BUS_TEST_NORMAL_ID_MAX )
				tx_packet.id = 1;

			ret = CAN_Send(pCanHandle, &tx_packet, buf_num, CAN_SEND_SST);
			if ( CANmod3_OK != ret)
			{
				DebugMsg("send failed, ret is 0x%x \r\n", ret);
				return false;
			}
			DebugMsg( "test(%d) success.\r\n", i );
			vTaskDelayUntil( &xLastWakeTime, 1 );
		}
	}
	return true;
}

static void canbus_sst_test(void *pvParameters)
{
	for(;;)
	{
		DebugMsg( "can bus 0 single shot test start.\r\n");
		if( false == canbus_sst_buffer_test( pCan0Handle ))
			break;
		DebugMsg( "can bus 1 single shot test start.\r\n");
		if( false == canbus_sst_buffer_test( pCan1Handle ))
			break;
		DebugMsg( "can bus single shot test success.\r\n");
		while(1);
	}
	DebugMsg( "can bus single shot test failed\r\n");
	while(1);
}

bool canbus_sst_start( void )
{
	xTaskCreate( canbus_sst_test, 0, configMINIMAL_STACK_SIZE + 100,
		0, tskIDLE_PRIORITY + 1, NULL );
	return true;
}

bool canbus_sw_test_sst_init(void)
{
	if( (NULL != pCan0Handle) && (NULL != pCan1Handle))
		return false;
	pCan0Handle = CAN_Init(CAN_PORT0,
				CAN_SPEED_40M_125K | CAN_AUTO_RESTART | CAN_BIG_ENDIAN,
				(PCAN_CONFIG_REG)0,
				0,
				0);

	if ( NULL == pCan0Handle )
	{
		DebugMsg("can 0 init failed \r\n");
		return false;
	}

	CAN_Start(pCan0Handle, CANOP_MODE_NORMAL);

	pCan1Handle = CAN_Init(CAN_PORT1,
				CAN_SPEED_48M_125K | CAN_AUTO_RESTART | CAN_BIG_ENDIAN,
				(PCAN_CONFIG_REG)0,
				0,
				0);
	if (NULL == pCan1Handle)
	{
		DebugMsg("can 1 init failed \r\n");
		return false;
	}

	CAN_Start(pCan1Handle, CANOP_MODE_NORMAL);

	return true;
}
