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
#include "soc_pwrc_retain.h"
#include "soc_ipc.h"
#include "io.h"
#include "pm.h"

#include "canbus.h"

/*-----------------------------------------------------------*/
void vCanbusTriggerRearview( UINT8 ucEn  )
{
	UINT32 uxReg;

	/* Trigger interrupt to remote side */
	uxReg = SOC_REG( PWRC_PM_IPC_OPCODE );
	uxReg &= 0x7fffffff;
	SOC_REG( PWRC_PM_IPC_OPCODE ) = uxReg | ( ucEn << 31 );
	DebugMsg( "pm ipc is 0x%x.\r\n", ( UINT32 )SOC_REG( PWRC_PM_IPC_OPCODE ) );
	/* Trigger interrupt to remote side */
	SOC_REG( A7DA_IPC_TRGT1_INIT2_2 ) = 0x01;
}

void vCanbusReceiveFunction( void* pvPort )
{
	CAN_MSGOBJECT xRxPacket;
	CAN_FILTEROBJECT xFilter;
	UINT32 uxPort = ( UINT32 )pvPort;

	xFilter.amr.l = 0xffffffff;
	xFilter.acr.l = 0;
	xFilter.amcr_d.mask = 0xffff;
	xFilter.amcr_d.code = 0;

	xQueueHandle xQueue = xCanReceiveQueueCreate( uxPort, &xFilter, 31, 32 );
	if( xQueue == NULL )
	{
		DebugMsg( "receive function create xQueue failed.\r\n" );
		while( 1 );
	}
	for( ;; )
	{
		xQueueReceive( xQueue, &xRxPacket, portMAX_DELAY );
		if( CANBUS_ID_REARVIEW_START == xRxPacket.id )
			vCanbusTriggerRearview( 1 );
		else if ( CANBUS_ID_REARVIEW_STOP == xRxPacket.id )
			vCanbusTriggerRearview( 0 );

		DebugMsg( "can(%d) receive id is 0x%x, dlc is %d, data is 0x%x, 0x%x\r\n",
			uxPort, xRxPacket.id, xRxPacket.dlc,
			xRxPacket.dataHigh, xRxPacket.dataLow );
	}
}

void vCanbusTestInit( UINT32 uxCan0Clk, UINT32 uxCan1Clk )
{
	xCanInit( CAN_PORT0, uxCan0Clk | CAN_AUTO_RESTART | CAN_BIG_ENDIAN,
				( PCAN_CONFIG_REG )0, 0, 0 );

	xCanInit( CAN_PORT1, uxCan1Clk | CAN_AUTO_RESTART | CAN_BIG_ENDIAN,
				( PCAN_CONFIG_REG )0, 0, 0 );

	xCanStart( CAN_PORT0, CANOP_MODE_NORMAL );

	xCanStart( CAN_PORT1, CANOP_MODE_NORMAL );
}

