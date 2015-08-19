/*
 * canbus.h - Driver for Atlas7 CANBUS
 *
 * Copyright (c) 2015-2016, The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *    * Redistributions of source code must retain the above copyright
 *      notice, this list of conditions and the following disclaimer.
 *
 *    * Redistributions in binary form must reproduce the above
 *      copyright notice, this list of conditions and the following
 *      disclaimer in the documentation and/or other materials provided
 *      with the distribution.
 *
 *    * Neither the name of The Linux Foundation nor the names of its
 *      contributors may be used to endorse or promote products derived
 *      from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 * IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

#include "ctypes.h"
#include "debug.h"
#include "io.h"
#include "pm.h"

#include "soc_irq.h"
#include "soc_pwrc.h"
#include "soc_can.h"
#include "soc_gpio.h"
#include "soc_iobridge.h"
#include "soc_ioc.h"

#include "misclib.h"

#include "core_cm3.h"
#include "CANmod3.h"
#include "canbus.h"

static PCAN_HANDLE s_pxCanHandle[ 2 ];

static void prvCanbusISR( UINT8 ucPort )
{
	portBASE_TYPE xRetval;
	portBASE_TYPE xHigherPriorityTaskWoken = pdFALSE;
	PCAN_HANDLE pxCanHandle = s_pxCanHandle[ ucPort ];

	if ( !pxCanHandle )
	{
		DebugMsg( "CAN%d hadn't been intialized!\r\n", ucPort );
		return;
	}

	NVIC_DisableIRQ( pxCanHandle->ucCanIntrNum );
	NVIC_ClearPendingIRQ( pxCanHandle->ucCanIntrNum );

	xRetval = xSemaphoreGiveFromISR( pxCanHandle->xIntrSemaphore, &xHigherPriorityTaskWoken );
	if ( xRetval != pdTRUE )
	{
		DebugMsg( "CAN%d xSemaphoreGiveFromISR FAILED, %s %d, ERR = %d\r\n", ucPort, __FILE__, __LINE__, (UINT32)xRetval );
		configASSERT( xRetval );
	}
	else if( xHigherPriorityTaskWoken != pdFALSE )
	{
		portEND_SWITCHING_ISR( xHigherPriorityTaskWoken );
	}
}

void INT_CBUS0_Handler( void )
{
	prvCanbusISR( CAN_PORT0 );
}

void INT_CBUS1_Handler( void )
{
	prvCanbusISR( CAN_PORT1 );
}

static UINT32 uxCanDataAlign(UINT32 value, UINT32 len, UINT32 uxLittleEnd )
{
	if( false == uxLittleEnd )
		return value >> 8 * ( 4 - len );
	else
		return value & ( 0xffffffff >> 8 * ( 4 - len ) );
}

extern int virtio_can_send_frame( u32 chn, void *data, bool wait );
static void prvCanRxHandle( PCAN_HANDLE pxCanHandle )
{
	UINT32 uxCanRxStatus;
	UINT8 ucNum;

	uxCanRxStatus = CANmod3_GetRxBufferStatus( &pxCanHandle->CanMod3Instance );
	DebugZone( ZONE_CAN_DEBUG, "CAN rx uxCanRxStatus is 0x%x!\r\n", uxCanRxStatus );

	for( ucNum = 0; ucNum < CANmod3_RX_MAILBOX; ucNum++ )
	{
		if( uxCanRxStatus & ( 0x1 << ucNum ) )
		{
			pxCanHandle->CanMod3Msg.l = 0;
			pxCanHandle->CanMod3Msg.id = 0;
			pxCanHandle->CanMod3Msg.dataHigh = 0;
			pxCanHandle->CanMod3Msg.dataLow = 0;
			if( CANmod3_VALID_MSG == CANmod3_GetMessageN( &pxCanHandle->CanMod3Instance, ucNum, &pxCanHandle->CanMod3Msg ) )
			{
				CAN_MSGOBJECT xMsg;

				xMsg.ide = pxCanHandle->CanMod3Msg.ide;
				xMsg.rtr = pxCanHandle->CanMod3Msg.rtr;
				xMsg.dlc = pxCanHandle->CanMod3Msg.dlc;
				xMsg.id  = CANmod3_GetID( &pxCanHandle->CanMod3Msg );
				xMsg.dataHigh = uxCanDataAlign( pxCanHandle->CanMod3Msg.dataHigh,
							xMsg.dlc >= 4 ? 4 : 4 - xMsg.dlc,
							pxCanHandle->CanMod3Instance.hw_reg->Config.endian );
				if( xMsg.dlc > 4 )
					xMsg.dataLow = uxCanDataAlign( pxCanHandle->CanMod3Msg.dataLow,
							xMsg.dlc == 8 ? 4 : 8 - xMsg.dlc,
							pxCanHandle->CanMod3Instance.hw_reg->Config.endian );
				else
					xMsg.dataLow  = 0;

				virtio_can_send_frame( ucNum, &xMsg, true );
				if( pxCanHandle->xRxChannels[ ucNum ] != NULL )
				{
					if( errQUEUE_FULL == xQueueSend( pxCanHandle->xRxChannels[ucNum], &xMsg, 0 ) )
						DebugZone( ZONE_CAN_ERROR, "ERR: rx queue is full in prvCanRxHandle!\r\n" );
				}
			}
			else
			{
				DebugZone( ZONE_CAN_ERROR, "ERR: CANmod3_GetMessageN failed in prvCanRxHandle!\r\n" );
				break;
			}

			uxCanRxStatus &= ~( 0x1 << ucNum );
		}

		if( 0 == uxCanRxStatus )
			break;
	}
}

static void prvCanTxHandle( PCAN_HANDLE pxCanHandle )
{
	/* if need set event to app tell the Tx have done? */
}

static UINT32 prvCanInterruptHandle( PCAN_HANDLE pxCanHandle )
{
	UINT32 uxCanIntStatus;

	uxCanIntStatus = CANmod3_GetIntStatus( &pxCanHandle->CanMod3Instance );
	CANmod3_ClearIntStatus( &pxCanHandle->CanMod3Instance, uxCanIntStatus );
	DebugZone( ZONE_CAN_IST, "CAN port %d uxCanIntStatus is 0x%x!\r\n",
				pxCanHandle->ucCanPortNum, uxCanIntStatus );

	if( uxCanIntStatus & CANMOD3_INT_RX_MSG )
	{
		prvCanRxHandle( pxCanHandle );
		DebugZone( ZONE_CAN_IST, "CAN(%d) rx interrupt!\r\n",
					pxCanHandle->ucCanPortNum );
	}

	if( uxCanIntStatus & CANMOD3_INT_TX_MSG )
	{
		prvCanTxHandle( pxCanHandle );
		DebugZone( ZONE_CAN_IST, "CAN(%d) tx interrupt!\r\n",
					pxCanHandle->ucCanPortNum );
	}

	if( uxCanIntStatus & CANMOD3_INT_RTR_MSG )
	{
		DebugZone( ZONE_CAN_IST, "CAN(%d) IST - rtr_msg interrupt!\r\n",
					pxCanHandle->ucCanPortNum );
	}

	if( uxCanIntStatus & CANMOD3_INT_ERROR_MASK )
	{
		if( uxCanIntStatus & CANMOD3_INT_ARB_LOSS )
		{
			DebugZone( ZONE_CAN_ERROR, "CAN(%d) IST - arb_loss intrerrupt!\r\n",
						pxCanHandle->ucCanPortNum );
		}

		if( uxCanIntStatus & CANMOD3_INT_OVR_LOAD )
		{
			DebugZone( ZONE_CAN_ERROR, "CAN(%d) IST - over_load interrupt!\r\n",
						pxCanHandle->ucCanPortNum );
		}

		if( uxCanIntStatus & CANMOD3_INT_BIT_ERR )
		{
			DebugZone( ZONE_CAN_ERROR, "CAN(%d) IST - bit error interrupt!\r\n",
						pxCanHandle->ucCanPortNum );
		}

		if( uxCanIntStatus & CANMOD3_INT_STUFF_ERR )
		{
			DebugZone( ZONE_CAN_ERROR, "CAN(%d) IST - bit stuffing error interrupt!\r\n",
						pxCanHandle->ucCanPortNum );
		}

		if( uxCanIntStatus & CANMOD3_INT_ACK_ERR )
		{
			DebugZone( ZONE_CAN_ERROR, "CAN(%d) IST - ack error interrupt!\r\n",
						pxCanHandle->ucCanPortNum );
		}

		if( uxCanIntStatus & CANMOD3_INT_FORM_ERR )
		{
			DebugZone( ZONE_CAN_ERROR, "CAN(%d) IST - format error interrupt!\r\n",
						pxCanHandle->ucCanPortNum );
		}

		if( uxCanIntStatus & CANMOD3_INT_CRC_ERR )
		{
			DebugZone( ZONE_CAN_ERROR, "CAN(%d) IST - CRC error interrupt!\r\n",
						pxCanHandle->ucCanPortNum );
		}

		if( uxCanIntStatus & CANMOD3_INT_BUS_OFF )
		{
			DebugZone( ZONE_CAN_ERROR, "CAN(%d) IST - bus_off interrupt!\r\n",
						pxCanHandle->ucCanPortNum );
		}

		if( uxCanIntStatus & CANMOD3_INT_RX_MSG_LOST )
		{
			DebugZone( ZONE_CAN_ERROR, "CAN(%d) IST - rx_message_lost interrupt!\r\n",
						pxCanHandle->ucCanPortNum );
		}

		if( uxCanIntStatus & CANMOD3_INT_STUCK_AT_0 )
		{
			DebugZone( ZONE_CAN_ERROR, "CAN(%d) IST - stuck_at_0 interrupt!\r\n",
						pxCanHandle->ucCanPortNum );
		}

		if( uxCanIntStatus & CANMOD3_INT_SST_FAILURE )
		{
			DebugZone( ZONE_CAN_ERROR, "CAN(%d) IST - sst_failure interrupt!\r\n",
						pxCanHandle->ucCanPortNum );
		}
	}

	return uxCanIntStatus;
}

static void prvCanHandlerTask( void *pvParameters )
{
	PCAN_HANDLE pxCanHandle = ( PCAN_HANDLE ) pvParameters;
	UINT32 uxStatus;

	for( ;; )
	{
		/* wait isr to release semaphore */
		xSemaphoreTake( pxCanHandle->xIntrSemaphore, portMAX_DELAY );

		do {
			uxStatus = prvCanInterruptHandle( pxCanHandle );
		} while ( uxStatus );

		NVIC_EnableIRQ( pxCanHandle->ucCanIntrNum );
	}
}

/**
*  xCanInit() initializes CAN device structure as well as the CAN controller itself.
*
*  @par Operation
*       - Initializes &pxCanHandle->CanMod3Instance  device structure
*       - Initializes all receive mailboxes and disables them (their settings are memory
*         based and are not affected by a system reset!)
*       - Configures the CAN controller
*
*  @param   ucPortNum   Which can controller is used.
*  @param   bitRate
Following default bitrate definitions might be used.\n
For 8MHz system clock:

For for 48Mhz system clock:
- CAN_SPEED_48M_5K
- CAN_SPEED_48M_10K
- CAN_SPEED_48M_20K
- CAN_SPEED_48M_50K
- CAN_SPEED_48M_100K
- CAN_SPEED_48M_125K
- CAN_SPEED_48M_250K
- CAN_SPEED_48M_500K
- CAN_SPEED_48M_800K
- CAN_SPEED_48M_1M
.
For custom settings, use
- CANmod3_SPEED_MANUAL
.
Additionally, the default configuration can be altered by using
- CAN_AUTO_RESTART
- CAN_ARB_FIXED_PRIO
- CAN_LITTLE_ENDIAN

*  @param   pcan_config      Pointer to configuration structure. This structure
is only used when bitRate == CANmod3_SPEED_MANUAL
*  @param   basic_can_rx_mb  Number of rx mailboxes used in basic CAN mode
*  @param   basic_can_tx_mb  Number of tx mailboxes used in basic CAN mode
*
*  @return  Returns the pointer to CAN_HANDLE.
*/
INT32 xCanInit( UINT8 ucPortNum, UINT32 uxBitRate, PCAN_CONFIG_REG pxCanConfig,
			UINT8 uxBasicCanRxMb, UINT8 uxBasicCanTxMb )
{
	PCAN_HANDLE pxCanHandle = NULL;
	portCHAR cTaskName[ configMAX_TASK_NAME_LEN ];

	if ( ucPortNum > CAN_PORT1 )
	{
		DebugZone( ZONE_CAN_ERROR, "ERR: Only support CAN0 and CAN1 ports!\r\n" );
		return CAN_ERR;
	}

	if( NULL != s_pxCanHandle[ ucPortNum ] )
	{
		DebugZone( ZONE_CAN_ERROR, "ERR: CAN port %d is be using!\r\n", ucPortNum );
		return CAN_ERR;
	}

	pxCanHandle =( PCAN_HANDLE )pvPortMalloc( sizeof( CAN_HANDLE ) );
	if( pxCanHandle == NULL )
	{
		DebugZone( ZONE_CAN_ERROR, "ERR: allocating memroy for pxCanHandle failed in xCanInit!\r\n" );
		return CAN_ERR;
	}
	memset( pxCanHandle, 0, sizeof( CAN_HANDLE ) );

	pxCanHandle->ucCanPortNum = ucPortNum;
	if( ucPortNum == CAN_PORT0 )
	{
		pxCanHandle->ucCanIntrNum = INT_CBUS0_IRQn;
		strcpy( cTaskName, "CAN0" );
	}
	else
	{
		pxCanHandle->ucCanIntrNum = INT_CBUS1_IRQn;
		strcpy( cTaskName, "CAN1" );
	}

	pxCanHandle->xIntrSemaphore = xSemaphoreCreateBinary();
	if( pxCanHandle->xIntrSemaphore == NULL )
	{
		DebugZone( ZONE_CAN_ERROR, "ERR: xSemaphoreCreateBinary failed in xCanInit!\r\n" );
		goto ERR_FREE_HANDLE;
	}

	pxCanHandle->xMutex = xSemaphoreCreateMutex();
	if( pxCanHandle->xMutex == NULL )
	{
		DebugZone( ZONE_CAN_ERROR, "ERR: xMutex failed in xCanInit!\r\n" );
		goto ERR_FREE_INTR_SEMA;
	}

	if( CANmod3_OK != CANmod3_Init( &pxCanHandle->CanMod3Instance,
					ucPortNum,
					uxBitRate,
					pxCanConfig,
					uxBasicCanRxMb,	/* Number of Basic CAN rx mailboxes */
					uxBasicCanTxMb	/* Number of Basid CAN tx mailboxes */
					) )
	{
		DebugZone( ZONE_CAN_ERROR, "ERR: CANmod3_Init failed in xCanInit!\r\n" );
		goto ERR_FREE_INST_MUTEX;
	}

	s_pxCanHandle[ ucPortNum ] = pxCanHandle;

	xTaskCreate( prvCanHandlerTask, cTaskName, ( configMINIMAL_STACK_SIZE * 2 ),
		( void* )pxCanHandle, tskIDLE_PRIORITY + 2, &pxCanHandle->xCanISTHandle );
	configASSERT( pxCanHandle->xCanISTHandle );

	/* The interrupt should be enable after interrupt handle is
	 * created*/
	NVIC_SetPriority( pxCanHandle->ucCanIntrNum, API_SAFE_INTR_PRIO_1 );
	NVIC_EnableIRQ( pxCanHandle->ucCanIntrNum );

	return CAN_OK;;

ERR_FREE_INST_MUTEX:
	vSemaphoreDelete( pxCanHandle->xMutex );

ERR_FREE_INTR_SEMA:
	vSemaphoreDelete( pxCanHandle->xIntrSemaphore );

ERR_FREE_HANDLE:
	vPortFree( pxCanHandle );

	return CAN_ERR;
}

INT32 xCanDeinit( UINT8 ucPort )
{
	UINT8 uxN;
	PCAN_HANDLE pxCanHandle = NULL;

	configASSERT( ucPort <= CAN_PORT1 );
	pxCanHandle = s_pxCanHandle[ ucPort ];

	if( !pxCanHandle )
	{
		/* Can't do much without this */
		DebugZone( ZONE_CAN_ERROR, "ERR: CAN_Deinit can't find xCanDeinit!\r\n" );
		return CAN_ERR;
	}

	/* Disable interrupt */
	NVIC_DisableIRQ( pxCanHandle->ucCanIntrNum );
	if ( pxCanHandle->xIntrSemaphore != NULL )
		vSemaphoreDelete( pxCanHandle->xIntrSemaphore );

	/* Delete IST*/
	if( pxCanHandle->xCanISTHandle != NULL )
		vTaskDelete( pxCanHandle->xCanISTHandle );

	if( pxCanHandle->xMutex != NULL )
		vSemaphoreDelete( pxCanHandle->xMutex );

	/* Delete receive queue */
	for( uxN = 0; uxN < CANmod3_RX_MAILBOX; uxN++ )
	{
		if( NULL != pxCanHandle->xRxChannels[ uxN ] )
		{
			vQueueDelete( pxCanHandle->xRxChannels[ uxN ] );
			pxCanHandle->xRxChannels[ uxN ] = NULL;
		}
	}

	vPortFree( pxCanHandle );

	s_pxCanHandle[ ucPort ] = NULL;

	return CAN_OK;
}

INT32 xCanStart( UINT8 ucPort, UINT32 uxWorkMode )
{
	PCAN_HANDLE pxCanHandle = NULL;

	configASSERT( ucPort <= CAN_PORT1 );
	pxCanHandle = s_pxCanHandle[ ucPort ];

	taskENTER_CRITICAL();

	CANmod3_Mode( &pxCanHandle->CanMod3Instance, uxWorkMode );

	CANmod3_ClearIntStatus( &pxCanHandle->CanMod3Instance, CANMOD3_INT_MASK );

	CANmod3_SetIntEbl( &pxCanHandle->CanMod3Instance, CANMOD3_INT_ARB_LOSS | CANMOD3_INT_OVR_LOAD | CANMOD3_INT_BIT_ERR
					| CANMOD3_INT_STUFF_ERR | CANMOD3_INT_ACK_ERR | CANMOD3_INT_FORM_ERR
					| CANMOD3_INT_CRC_ERR | CANMOD3_INT_BUS_OFF | CANMOD3_INT_RX_MSG_LOST
					| CANMOD3_INT_TX_MSG  | CANMOD3_INT_RX_MSG | CANMOD3_INT_RTR_MSG
					| CANMOD3_INT_STUCK_AT_0 | CANMOD3_INT_SST_FAILURE );

	CANmod3_Start( &pxCanHandle->CanMod3Instance );

	taskEXIT_CRITICAL();

	return CAN_OK;
}


INT32 xCanStop( UINT8 ucPort )
{
	PCAN_HANDLE pxCanHandle = NULL;

	configASSERT( ucPort <= CAN_PORT1 );
	pxCanHandle = s_pxCanHandle[ ucPort ];

	taskENTER_CRITICAL();

	CANmod3_SetIntEbl( &pxCanHandle->CanMod3Instance, 0 );
	CANmod3_ClearIntStatus( &pxCanHandle->CanMod3Instance, CANMOD3_INT_MASK );
	CANmod3_Stop( &pxCanHandle->CanMod3Instance );

	taskEXIT_CRITICAL();

	return CAN_OK;
}


INT32 xCanReConfigCoreInRunning( UINT8 ucPort, UINT32 uxCfg )
{
	PCAN_HANDLE pxCanHandle = NULL;

	configASSERT( ucPort <= CAN_PORT1 );
	pxCanHandle = s_pxCanHandle[ ucPort ];

	taskENTER_CRITICAL();

	CANmod3_SetConfigReg( &pxCanHandle->CanMod3Instance, uxCfg );

	taskEXIT_CRITICAL();

	return CAN_OK;
}

QueueHandle_t xCanReceiveQueueCreate( UINT8 ucPort, PCAN_FILTEROBJECT pxFilter,
			UINT8 ucN,	/* the index of message object buffers*/
			portBASE_TYPE uxQueueLength )
{
	QueueHandle_t xTheQ;
	UINT8 ucMob;
	PCAN_HANDLE pxCanHandle = NULL;

	configASSERT( ucPort <= CAN_PORT1 );
	pxCanHandle = s_pxCanHandle[ ucPort ];

	configASSERT(ucN < CANmod3_RX_MAILBOX);

	xSemaphoreTake(pxCanHandle->xMutex, portMAX_DELAY);

	if( pxCanHandle->xRxChannels[ ucN ] != NULL )
	{
		xSemaphoreGive( pxCanHandle->xMutex );
		DebugZone( ZONE_CAN_ERROR, "ERR: This buffer have been used!\r\n" );
		return NULL;
	}

	xTheQ = xQueueCreate( uxQueueLength, sizeof( CAN_MSGOBJECT ) );
	if( xTheQ == NULL )
	{
		xSemaphoreGive( pxCanHandle->xMutex );
		return NULL;
	}

	if( ucN < ( CANmod3_RX_MAILBOX -  pxCanHandle->CanMod3Instance.basic_can_rx_mb ) )
	{
		pxCanHandle->xRxChannels[ ucN ] = xTheQ;
	}
	else
	{
		for ( ucMob = CANmod3_RX_MAILBOX -  pxCanHandle->CanMod3Instance.basic_can_rx_mb; ucMob < CANmod3_RX_MAILBOX; ucMob++ )
		{
			pxCanHandle->xRxChannels[ ucMob ] = xTheQ;
		}
	}
	xSemaphoreGive( pxCanHandle->xMutex );

	taskENTER_CRITICAL();
	/* full can */
	if( ucN < CANmod3_RX_MAILBOX -  pxCanHandle->CanMod3Instance.basic_can_rx_mb )
	{

		CANmod3_RXMSGOBJECT xMod3RxMsg;
		xMod3RxMsg.id = 0;			/* Transfer the ID.*/
		xMod3RxMsg.dataLow = 0;			/* lower data */
		xMod3RxMsg.dataHigh = 0;			/* higher data */
		xMod3RxMsg.acr.l = pxFilter->acr.l;
		xMod3RxMsg.amr.l = pxFilter->amr.l;
		xMod3RxMsg.amr_d = pxFilter->amcr_d.mask;
		xMod3RxMsg.acr_d = pxFilter->amcr_d.code;
		xMod3RxMsg.rxb.l = CANMOD3_RX_BUFFER_EBL | CANMOD3_RX_INT_EBL;

		if( CANmod3_OK != CANmod3_ConfigBufferN( &pxCanHandle->CanMod3Instance, ucN, &xMod3RxMsg ) )
		{
			DebugZone( ZONE_CAN_ERROR, "ERR: CANmod3_ConfigBufferN() failed in xCanReceiveQueueCreate()!\r\n" );
			vQueueDelete( pxCanHandle->xRxChannels[ ucN ] );
			pxCanHandle->xRxChannels[ ucN ] = NULL;
			xTheQ = NULL;
		}
	}
	else
	{	/* basic can */
		if( CANmod3_OK != CANmod3_ConfigBuffer( &pxCanHandle->CanMod3Instance, pxFilter, CANMOD3_RX_BUFFER_EBL | CANMOD3_RX_INT_EBL ) )
		{
			DebugZone( ZONE_CAN_ERROR, "ERR: CANmod3_ConfigBuffer() failed in xCanReceiveQueueCreate()!\r\n" );

			for ( ucMob = CANmod3_RX_MAILBOX -  pxCanHandle->CanMod3Instance.basic_can_rx_mb; ucMob < CANmod3_RX_MAILBOX; ucMob++ )
			{
				pxCanHandle->xRxChannels[ ucMob ] = NULL;
			}

			xTheQ = NULL;
		}
	}

	taskEXIT_CRITICAL();

	return xTheQ;
}


INT32 xCanReceiveQueueReConfig( UINT8 ucPort, PCAN_FILTEROBJECT pxFilter, UINT8 ucN )
{
	CANmod3_RXMSGOBJECT xMod3RxMsg;
	UINT8 ucRetv = CANmod3_ERR;
	PCAN_HANDLE pxCanHandle = NULL;

	configASSERT( ucPort <= CAN_PORT1 );
	pxCanHandle = s_pxCanHandle[ ucPort ];

	configASSERT( ucN < CANmod3_RX_MAILBOX );

	if( pxCanHandle->xRxChannels[ ucN ] == NULL )
	{
		DebugZone( ZONE_CAN_ERROR, "ERR: This buffer have not beed used!\r\n" );
		return ucRetv;
	}

	taskENTER_CRITICAL();

	/* full can */
	if( ucN < CANmod3_RX_MAILBOX -  pxCanHandle->CanMod3Instance.basic_can_rx_mb )
	{
		xMod3RxMsg.id = 0;			/* Transfer the ID.*/
		xMod3RxMsg.dataLow = 0;     	 	/* lower data */
		xMod3RxMsg.dataHigh = 0;   		/* higher data */
		xMod3RxMsg.acr.l = pxFilter->acr.l;
		xMod3RxMsg.amr.l = pxFilter->amr.l;
		xMod3RxMsg.amr_d = pxFilter->amcr_d.mask;
		xMod3RxMsg.acr_d = pxFilter->amcr_d.code;
		xMod3RxMsg.rxb.l = CANMOD3_RX_BUFFER_EBL | CANMOD3_RX_INT_EBL;

		ucRetv = CANmod3_ConfigBufferN( &pxCanHandle->CanMod3Instance, ucN, &xMod3RxMsg);
	}
	else
	{
		ucRetv = CANmod3_ConfigBuffer( &pxCanHandle->CanMod3Instance ,
				pxFilter, CANMOD3_RX_BUFFER_EBL | CANMOD3_RX_INT_EBL );
	}

	taskEXIT_CRITICAL();

	return ucRetv;
}

INT32 xCanStopReceiveQueue( UINT8 ucPort, UINT8 ucN )
{
	CANmod3_RXMSGOBJECT xMod3RxMsg;
	CANmod3_FILTEROBJECT xMod3Filter;
	portCHAR cRetv = CANmod3_ERR;
	PCAN_HANDLE pxCanHandle = NULL;

	configASSERT( ucPort <= CAN_PORT1 );
	pxCanHandle = s_pxCanHandle[ ucPort ];

	configASSERT( ucN < CANmod3_RX_MAILBOX );

	if( pxCanHandle->xRxChannels[ ucN ] == NULL )
	{
		DebugZone( ZONE_CAN_ERROR, "ERR: This buffer have not beed used!\r\n" );
		return cRetv;
	}

	taskENTER_CRITICAL();

	/* full can */
	if( ucN < CANmod3_RX_MAILBOX - pxCanHandle->CanMod3Instance.basic_can_rx_mb )
	{
		xMod3RxMsg.rxb.l = 0;
		cRetv = CANmod3_ConfigBufferN( &pxCanHandle->CanMod3Instance, ucN, &xMod3RxMsg );
	}
	else
	{
		cRetv = CANmod3_ConfigBuffer( &pxCanHandle->CanMod3Instance, &xMod3Filter, 0 );
	}

	taskEXIT_CRITICAL();

	return cRetv;
}

INT32 xCanDeleteReceiveQueue( UINT8 ucPort, UINT8 ucN )
{
	UINT8 ucMob;
	PCAN_HANDLE pxCanHandle = NULL;

	configASSERT( ucPort <= CAN_PORT1 );
	pxCanHandle = s_pxCanHandle[ ucPort ];

	configASSERT( ucN < CANmod3_RX_MAILBOX );

	if( pxCanHandle->xRxChannels[ ucN ] == NULL )
	{
		return CAN_INVALID_MAILBOX;
	}

	taskENTER_CRITICAL();

	/* full can */
	if( ucN < CANmod3_RX_MAILBOX - pxCanHandle->CanMod3Instance.basic_can_rx_mb)
	{
		vQueueDelete( pxCanHandle->xRxChannels[ ucN ] );
		pxCanHandle->xRxChannels[ ucN ] = NULL;
	}
	else
	{
		vQueueDelete( pxCanHandle->xRxChannels[ ucN ] );
		for( ucMob = CANmod3_RX_MAILBOX - pxCanHandle->CanMod3Instance.basic_can_rx_mb;
			ucMob < CANmod3_RX_MAILBOX; ucMob++ )
		{
			pxCanHandle->xRxChannels[ ucMob ] = NULL;
		}
	}

	taskEXIT_CRITICAL();
	return CAN_OK;
}

INT32 xCanSend( UINT8 ucPort, PCAN_MSGOBJECT pxMsg, UINT8 ucN, UINT32 uxBsst ) /* Single Shot Transmission */
{
	portCHAR cRetv = CAN_OK;
	CANmod3_MSGOBJECT xMod3Msg;
	PCAN_HANDLE pxCanHandle = NULL;

	configASSERT( ucPort <= CAN_PORT1 );
	pxCanHandle = s_pxCanHandle[ ucPort ];


	configASSERT( ucN < CANmod3_RX_MAILBOX );

	/* id is left aligned */
	if ( pxMsg->ide )
		xMod3Msg.id = pxMsg->id;
	else
		xMod3Msg.id = pxMsg->id << 18;

	xMod3Msg.dataHigh = pxMsg->dataHigh;
	xMod3Msg.dataLow = pxMsg->dataLow;
	xMod3Msg.dlc = pxMsg->dlc;
	xMod3Msg.ide = pxMsg->ide;
	xMod3Msg.rtr = pxMsg->rtr;

	/* full can */
	if( ucN < CANmod3_TX_MAILBOX - pxCanHandle->CanMod3Instance.basic_can_tx_mb)
	{
		if( CANmod3_OK != ( cRetv = CANmod3_TxMaiboxNReady( &pxCanHandle->CanMod3Instance, ucN ) ) )
			return cRetv;

		if( CANmod3_OK != ( cRetv = CANmod3_SendMessageN( &pxCanHandle->CanMod3Instance, ucN, uxBsst, &xMod3Msg ) ) )
			return cRetv;
	}
	else	/* basic can */
	{
		if( CANmod3_OK != ( cRetv = CANmod3_SendMessageReady( &pxCanHandle->CanMod3Instance ) ) )
			return cRetv;

		if( CANmod3_OK != ( cRetv = CANmod3_SendMessage( &pxCanHandle->CanMod3Instance, &xMod3Msg ) ) )
			return cRetv;
	}

	return  cRetv;
}

INT32 xCanAbortTxBufferN( UINT8 ucPort, UINT8 ucN )
{
	PCAN_HANDLE pxCanHandle = NULL;

	configASSERT( ucPort <= CAN_PORT1 );
	pxCanHandle = s_pxCanHandle[ ucPort ];

	return CANmod3_SendMessageAbortN( &pxCanHandle->CanMod3Instance, ucN );
}


INT32 xCanRTRMessageNCreate( UINT8 ucPort, PCAN_MSGOBJECT pxMsg,
				PCAN_FILTEROBJECT pxFilter, UINT8 ucN )
{
	portCHAR cRetv = CANmod3_ERR;
	CANmod3_RXMSGOBJECT xMod3RxMsg;
	PCAN_HANDLE pxCanHandle = NULL;

	configASSERT( ucPort <= CAN_PORT1 );
	pxCanHandle = s_pxCanHandle[ ucPort ];


	if( ucN > CANmod3_RX_MAILBOX - pxCanHandle->CanMod3Instance.basic_can_rx_mb )
	{
		DebugZone( ZONE_CAN_ERROR, "ERR: This buffer is not full can buffer!\r\n" );
		return cRetv;
	}

	xSemaphoreTake( pxCanHandle->xMutex, portMAX_DELAY );
	if( pxCanHandle->xRxChannels[ ucN ] != NULL )
	{
		xSemaphoreGive( pxCanHandle->xMutex );
		DebugZone( ZONE_CAN_ERROR, "ERR: This buffer is being used!\r\n" );
		return cRetv;
	}

	pxCanHandle->xRxChannels[ ucN ] = (void *)0xffff;	/* this ucMob is in use now! */
	xSemaphoreGive( pxCanHandle->xMutex );

	/* id is left aligned*/
	if (pxMsg->ide)
		xMod3RxMsg.id = pxMsg->id;		/* Transfer the ID.*/
	else
		xMod3RxMsg.id = pxMsg->id << 18;

	xMod3RxMsg.dataLow = pxMsg->dataLow;
	xMod3RxMsg.dataHigh = pxMsg->dataHigh;
	xMod3RxMsg.rxb.l = 0;
	xMod3RxMsg.rxb.ide = pxMsg->ide;
	xMod3RxMsg.rxb.dlc = pxMsg->dlc;
	xMod3RxMsg.acr.l = pxFilter->acr.l;
	xMod3RxMsg.amr.l = pxFilter->amr.l;
	xMod3RxMsg.amr_d = pxFilter->amcr_d.mask;
	xMod3RxMsg.acr_d = pxFilter->amcr_d.code;

	xMod3RxMsg.rxb.l |= CANMOD3_RX_RTR_REPLY_EBL | CANMOD3_RX_BUFFER_EBL | CANMOD3_RX_INT_EBL;

	taskENTER_CRITICAL();

	if( CANmod3_OK != ( cRetv = CANmod3_ConfigBufferN( &pxCanHandle->CanMod3Instance, ucN, &xMod3RxMsg ) ) )
	{
		pxCanHandle->xRxChannels[ ucN ] = NULL; /* this ucMob is not use now!*/
	}

	taskEXIT_CRITICAL();

	return cRetv;
}

INT32 xCanSetRTRMessageN( UINT8 ucPort, PCAN_MSGOBJECT pxMsg, UINT8 ucN)
{
	portCHAR cRetv = CANmod3_ERR;
	CANmod3_MSGOBJECT xMod3Msg;
	PCAN_HANDLE pxCanHandle = NULL;

	configASSERT( ucPort <= CAN_PORT1 );
	pxCanHandle = s_pxCanHandle[ ucPort ];

	if( pxCanHandle->xRxChannels[ ucN ] == NULL )
	{
		DebugZone( ZONE_CAN_ERROR, "ERR: This buffer is not be used!\r\n" );
		return cRetv;
	}

	/* id is left aligned */
	if ( pxMsg->ide )
		xMod3Msg.id = pxMsg->id;
	else
		xMod3Msg.id = pxMsg->id << 18;

	xMod3Msg.dataHigh = pxMsg->dataHigh;
	xMod3Msg.dataLow = pxMsg->dataLow;

	taskENTER_CRITICAL();
	if( CANmod3_OK != ( cRetv = CANmod3_SetRTRMessageN( &pxCanHandle->CanMod3Instance, ucN, &xMod3Msg ) ) )
	{
		DebugZone( ZONE_CAN_ERROR, "ERR: Set RTR Message failed!\r\n" );
	}
	taskEXIT_CRITICAL();

	return cRetv;
}

INT32 xCanRTRMessageAbortN( UINT8 ucPort, UINT8 ucN )
{
	portCHAR cRetv = CANmod3_ERR;
	PCAN_HANDLE pxCanHandle = NULL;

	configASSERT( ucPort <= CAN_PORT1 );
	pxCanHandle = s_pxCanHandle[ ucPort ];

	if( pxCanHandle->xRxChannels[ ucN ] == NULL )
	{
		DebugZone( ZONE_CAN_ERROR, "ERR: This buffer is not be used!\r\n" );
		return cRetv;
	}

	taskENTER_CRITICAL();

	if(CANmod3_OK != ( cRetv = CANmod3_RTRMessageAbortN( &pxCanHandle->CanMod3Instance, ucN ) ) )
	{
		DebugZone( ZONE_CAN_ERROR, "ERR: RTR Message abort failed!\r\n" );
	}

	taskEXIT_CRITICAL();

	return cRetv;
}

INT32 xCanRTRMessageNDelete( UINT8 ucPort, UINT8 ucN )
{
	portCHAR cRetv = CANmod3_ERR;
	CANmod3_RXMSGOBJECT xMod3RxMsg;
	PCAN_HANDLE pxCanHandle = NULL;

	configASSERT( ucPort <= CAN_PORT1 );
	pxCanHandle = s_pxCanHandle[ ucPort ];

	if( pxCanHandle->xRxChannels[ ucN ] == NULL )
	{
		DebugZone( ZONE_CAN_ERROR, "ERR: This buffer is not be used!\r\n" );
		return cRetv;
	}

	xMod3RxMsg.rxb.l = 0;

	taskENTER_CRITICAL();

	if( CANmod3_OK == ( cRetv = CANmod3_ConfigBufferN( &pxCanHandle->CanMod3Instance, ucN, &xMod3RxMsg ) ) )
	{
		pxCanHandle->xRxChannels[ ucN ] = NULL; /* this ucMob is not use now!*/
	}

	taskEXIT_CRITICAL();

	return cRetv;
}

/*
* only for arbitration test
*/
INT32 xCanArbTestFunction( PCAN_MSGOBJECT pxMsg0, PCAN_MSGOBJECT pxMsg1,
				UINT32 ucN, UINT32 uxBsst )
{
	portCHAR cRetv = CANmod3_ERR;
	CANmod3_MSGOBJECT xMod3Msg0, xMod3Msg1;
	PCAN_HANDLE pxCanHandle0 = s_pxCanHandle[ CAN_PORT0 ];
	PCAN_HANDLE pxCanHandle1 = s_pxCanHandle[ CAN_PORT1 ];

	if (pxMsg0->ide)
		xMod3Msg0.id = pxMsg0->id;
	else
		xMod3Msg0.id = pxMsg0->id << 18;

	xMod3Msg0.dataHigh = pxMsg0->dataHigh;
	xMod3Msg0.dataLow = pxMsg0->dataLow;
	xMod3Msg0.l = 0;
	xMod3Msg0.dlc = pxMsg0->dlc;
	xMod3Msg0.ide = pxMsg0->ide;
	xMod3Msg0.rtr = pxMsg0->rtr;

	if ( pxMsg1->ide )
		xMod3Msg1.id = pxMsg1->id;
	else
		xMod3Msg1.id = pxMsg1->id << 18;

	xMod3Msg1.dataHigh = pxMsg1->dataHigh;
	xMod3Msg1.dataLow = pxMsg1->dataLow;
	xMod3Msg1.l = 0;
	xMod3Msg1.dlc = pxMsg1->dlc;
	xMod3Msg1.ide = pxMsg1->ide;
	xMod3Msg1.rtr = pxMsg1->rtr;

	if( CANmod3_OK != ( cRetv = CANmod3_TxMaiboxNReady( &pxCanHandle0->CanMod3Instance, ucN ) ) )
		return cRetv;
	pxCanHandle0->CanMod3Instance.hw_reg->TxMsg[ ucN ].id = xMod3Msg0.id;
	pxCanHandle0->CanMod3Instance.hw_reg->TxMsg[ ucN ].dataLow = xMod3Msg0.dataLow;
	pxCanHandle0->CanMod3Instance.hw_reg->TxMsg[ ucN ].dataHigh = xMod3Msg0.dataHigh;

	if( CANmod3_OK != ( cRetv = CANmod3_TxMaiboxNReady( &pxCanHandle1->CanMod3Instance, ucN ) ) )
		return cRetv;
	pxCanHandle1->CanMod3Instance.hw_reg->TxMsg[ ucN ].id = xMod3Msg1.id;
	pxCanHandle1->CanMod3Instance.hw_reg->TxMsg[ ucN ].dataLow = xMod3Msg1.dataLow;
	pxCanHandle1->CanMod3Instance.hw_reg->TxMsg[ ucN ].dataHigh = xMod3Msg1.dataHigh;
	if( CAN_SEND_SST == uxBsst )
	{
		pxCanHandle0->CanMod3Instance.hw_reg->TxMsg[ ucN ].txb.l =
			xMod3Msg0.l | CANMOD3_TX_WPNH_EBL | CANMOD3_TX_WPNL_EBL | CANMOD3_TX_REQ | CANMOD3_TX_ABORT_REQ;
		pxCanHandle1->CanMod3Instance.hw_reg->TxMsg[ ucN ].txb.l =
			xMod3Msg1.l | CANMOD3_TX_WPNH_EBL | CANMOD3_TX_WPNL_EBL | CANMOD3_TX_REQ | CANMOD3_TX_ABORT_REQ;
	}
	else
	{
		pxCanHandle0->CanMod3Instance.hw_reg->TxMsg[ ucN ].txb.l =
			xMod3Msg0.l | CANMOD3_TX_WPNH_EBL | CANMOD3_TX_WPNL_EBL | CANMOD3_TX_REQ;
		pxCanHandle1->CanMod3Instance.hw_reg->TxMsg[ ucN ].txb.l =
			xMod3Msg1.l | CANMOD3_TX_WPNH_EBL | CANMOD3_TX_WPNL_EBL | CANMOD3_TX_REQ;
	}
	return cRetv;
}

INT32 xCanSuspend( UINT8 ucPort, PCAN_FILTEROBJECT pxFilter, UINT8 ucN )
{
	CANmod3_RXMSGOBJECT xMod3RxMsg;
	PCAN_HANDLE pxCanHandle = NULL;

	configASSERT( ucPort <= CAN_PORT1 );
	pxCanHandle = s_pxCanHandle[ ucPort ];

	xMod3RxMsg.id = 0;
	xMod3RxMsg.dataLow = 0;
	xMod3RxMsg.dataHigh = 0;
	xMod3RxMsg.acr.l = pxFilter->acr.l;
	xMod3RxMsg.amr.l = pxFilter->amr.l;
	xMod3RxMsg.amr_d = pxFilter->amcr_d.mask;
	xMod3RxMsg.acr_d = pxFilter->amcr_d.code;
	xMod3RxMsg.rxb.l = CANMOD3_RX_BUFFER_EBL | CANMOD3_RX_INT_EBL;

	CANmod3_ConfigBufferN( &pxCanHandle->CanMod3Instance, ucN, &xMod3RxMsg );
	/*
	vGpioSetDirectionOutput( eGpioRtcm, GPIO_RTC_0, 0 );
	vGpioSetDirectionOutput( eGpioRtcm, GPIO_RTC_2, 0 );
	set_pwrc_register(PWRC_OFFSET_TRIGGER_EN_SET, (0x8<<6) | (0x1<<10) );
	set_pwrc_register(PWRC_OFFSET_RTC_CAN_CTRL, 0x1 | (0x1<<22) | (0x1<<26)| (0x1<<27));
	*/
	return CAN_OK;
}

/*
* only for sleep/wakeup test
*/
#define CAN_SLEEP_TEST_SEND_DATA_ID	(0x1<<21)
#define CAN_SLEEP_TEST_SEND_DATA_H	0x55555555
#define CAN_SLEEP_TEST_SEND_DATA_L	0x55555555
void __on_retain vCanRetainSend( UINT32 data )
{
	SOC_REG( A7DA_CANBUS0_TX_BUF0_IDE ) = CAN_SLEEP_TEST_SEND_DATA_ID;
	SOC_REG( A7DA_CANBUS0_TX_BUF0_DH ) = CAN_SLEEP_TEST_SEND_DATA_H;
	SOC_REG( A7DA_CANBUS0_TX_BUF0_DL ) = data;
	SOC_REG( A7DA_CANBUS0_TX_BUF0_CTRL ) = ( 8 << 16 ) | CANMOD3_TX_WPNH_EBL |
				CANMOD3_TX_WPNL_EBL | CANMOD3_TX_REQ;
}

UINT32 __on_retain xCanResume( void )
{
	UINT32 uxRxCtl;
	UINT32 uxRxId;
	UINT8  ucMode;
	UINT32 uxPwrcCanStatus;

	SOC_REG(A7DA_IOCRTC_FUNC_SEL_0_REG_CLR) = 0x7 << 8;

	vRetainGpioSetDirectionOutputUnsafe( eGpioRtcm, GPIO_RTC_0, 1 );
	vRetainGpioSetDirectionOutputUnsafe( eGpioRtcm, GPIO_RTC_2, 1 );

	uxPwrcCanStatus = iobridge_register_read( A7DA_PWRC_RTC_CAN_CTRL );
	if( PWRC_CAN_PRE_WAKEUP_MODE_M3PD & uxPwrcCanStatus )
		return PM_WAKEUP_CANBUS_MODE_WAKEUP_A7;

	/* Need clear the canbus interrupt status*/
	SOC_REG( A7DA_CANBUS0_INT_STATUS ) = CANMOD3_INT_MASK;

	uxRxCtl = SOC_REG( A7DA_CANBUS0_RX_BUF0_CTRL );
	if( uxRxCtl & A7DA_CANBUS_RX_CTRL_IDE )
		uxRxId = SOC_REG( A7DA_CANBUS0_RX_BUF0_IDE ) >> 3;
	else
		uxRxId = SOC_REG( A7DA_CANBUS0_RX_BUF0_IDE ) >> 21;

	SOC_REG( A7DA_CANBUS0_RX_BUF0_CTRL ) = A7DA_CANBUS_RX_CTRL_MSGAV;
	switch (uxRxId)
	{
	case CANBUS_ID_WAKEUP_M3:
		ucMode = PM_WAKEUP_CANBUS_MODE_WAKEUP_M3;
		break;
	case CANBUS_ID_WAKEUP_A7:
		ucMode = PM_WAKEUP_CANBUS_MODE_WAKEUP_A7;
		break;
	case CANBUS_ID_REARVIEW_START:
		ucMode = PM_WAKEUP_CANBUS_MODE_TRIGGER_REARVIEW;
		MEM( PM_ARG_CAN_TRIGGER_REARVIEW ) = CANBUS_TRIGGER_REARVIEW_MAGIC;
		break;
	default:
		ucMode = PM_WAKEUP_CANBUS_MODE_GOTO_SLEEP;
	}
	return ucMode;
}


static void prvCanbusConfigBuffers( UINT8 ucPort, UINT8 ucN )
{
	CAN_FILTEROBJECT xFilter;
	PCAN_HANDLE pxCanHandle = NULL;

	configASSERT( ucPort <= CAN_PORT1 );
	pxCanHandle = s_pxCanHandle[ ucPort ];

	xFilter.amr.l = 0xffffffff;
	xFilter.acr.l = 0;
	xFilter.amcr_d.mask = 0xffff;
	xFilter.amcr_d.code = 0;

	if( ucN < CANmod3_RX_MAILBOX - pxCanHandle->CanMod3Instance.basic_can_rx_mb )
	{

		CANmod3_RXMSGOBJECT xMod3RxMsg;
		xMod3RxMsg.id = 0;			/* Transfer the ID.*/
		xMod3RxMsg.dataLow = 0;			/* lower data */
		xMod3RxMsg.dataHigh = 0;		/* higher data */
		xMod3RxMsg.acr.l = xFilter.acr.l;
		xMod3RxMsg.amr.l = xFilter.amr.l;
		xMod3RxMsg.amr_d = xFilter.amcr_d.mask;
		xMod3RxMsg.acr_d = xFilter.amcr_d.code;
		xMod3RxMsg.rxb.l = CANMOD3_RX_BUFFER_EBL | CANMOD3_RX_INT_EBL;

		if( CANmod3_OK != CANmod3_ConfigBufferN( &pxCanHandle->CanMod3Instance, ucN, &xMod3RxMsg ) )
		{
			DebugMsg( "ERR: CANmod3_ConfigBufferN() failed in xCanReceiveQueueCreate()!\r\n" );
		}
	}
	else
	{	/* basic can */
		if( CANmod3_OK != CANmod3_ConfigBuffer( &pxCanHandle->CanMod3Instance,
					&xFilter, CANMOD3_RX_BUFFER_EBL | CANMOD3_RX_INT_EBL ) )
		{
			DebugMsg( "ERR: CANmod3_ConfigBuffer() failed in xCanReceiveQueueCreate()!\r\n" );
		}
	}
}

void vCanbusInitialize( UINT8 ucPort, UINT32 uxCanClk )
{
	configASSERT( ucPort <= CAN_PORT1 );

	if( CAN_OK != xCanInit( ucPort, uxCanClk | CAN_AUTO_RESTART | CAN_BIG_ENDIAN,
		( PCAN_CONFIG_REG )0, 0, 0 ) )
		return;

	xCanStart( ucPort, CANOP_MODE_NORMAL );

	prvCanbusConfigBuffers( ucPort, 31 );
}
