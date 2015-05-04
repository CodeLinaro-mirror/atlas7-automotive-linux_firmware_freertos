/******************************************************************************
 * canbus_test_lib.c - Library for CANBUS test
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

CAN_HANDLE*  pCan0Handle = NULL;
CAN_HANDLE*  pCan1Handle = NULL;

/*-----------------------------------------------------------*/
void __on_spram canbus_test_sleep(void)
{
	CAN_FILTEROBJECT Filter;

	Filter.amr.l = 0xffffffff;
	Filter.acr.l = 0;
	Filter.amcr_d.mask = 0xffff;
	Filter.amcr_d.code = 0;

	CAN_Suspend( pCan0Handle, &Filter, 0 );
}

void canbus_work_mode( int port_num, int mode )
{
	if( 0 == port_num )
	{
		CAN_Stop( pCan0Handle );
		CAN_Start( pCan0Handle, mode );
	}
	else
	{
		CAN_Stop( pCan1Handle );
		CAN_Start( pCan1Handle, mode );
	}
}

int canbus_send_msg( int port, PCAN_MSGOBJECT pMsg, int buf )
{
	if( port == CAN_PORT0 )
		return CAN_Send( pCan0Handle, pMsg, buf, CAN_SEND_NORMAL );
	else
		return CAN_Send( pCan1Handle, pMsg, buf, CAN_SEND_NORMAL );
}

bool canbus_test_init( int can0_clk, int can1_clk, int rx_full_num, int tx_full_num )
{
	if( !pCan0Handle )
	{
		DebugMsg("can 0 init!\r\n");
		pCan0Handle = CAN_Init(CAN_PORT0,
				can0_clk | CAN_AUTO_RESTART | CAN_BIG_ENDIAN,
				(PCAN_CONFIG_REG)0,
				rx_full_num,
				tx_full_num);
		if ( !pCan0Handle )
		{
			DebugMsg("can 0 init failed \r\n");
			return false;
		}
	}

	if( !pCan1Handle )
	{
		DebugMsg("can 1 init!\r\n");
		pCan1Handle = CAN_Init(CAN_PORT1,
				can1_clk | CAN_AUTO_RESTART | CAN_BIG_ENDIAN,
				(PCAN_CONFIG_REG)0,
				rx_full_num,
				tx_full_num);
		if ( !pCan1Handle )
		{
			DebugMsg("can 1 init failed \r\n");
			return false;
		}
	}

	return true;
}

void canbus_test_deinit()
{
	if( pCan0Handle )
	{
		CAN_Deinit( pCan0Handle );
		pCan0Handle = NULL;
	}

	if( pCan1Handle )
	{
		CAN_Deinit( pCan1Handle );
		pCan1Handle = NULL;
	}
}
