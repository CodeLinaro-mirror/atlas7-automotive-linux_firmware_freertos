/******************************************************************************
 * canbus.h - Driver for Atlas7 CANBUS
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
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

#include "misclib.h"

#include "core_cm3.h"
#include "CANmod3.h"
#include "canbus.h"

static SemaphoreHandle_t g_SemaphoreIntrHandle0;
static SemaphoreHandle_t g_SemaphoreIntrHandle1;

void INT_CBUS0_Handler(void)
{
	static portBASE_TYPE xHigherPriorityTaskWoken;
	xHigherPriorityTaskWoken = pdFALSE;

	NVIC_DisableIRQ(INT_CBUS0_IRQn);

	xSemaphoreGiveFromISR( g_SemaphoreIntrHandle0, &xHigherPriorityTaskWoken );
}

void INT_CBUS1_Handler(void)
{
	static portBASE_TYPE xHigherPriorityTaskWoken;
	xHigherPriorityTaskWoken = pdFALSE;

	NVIC_DisableIRQ(INT_CBUS1_IRQn);

	xSemaphoreGiveFromISR( g_SemaphoreIntrHandle1, &xHigherPriorityTaskWoken );
}

extern int virtio_can_send_frame(u32 chn, void *data, bool wait);
static void CAN_RxHandle(CAN_HANDLE* pCanHandle)
{
	UINT32 uCanRxStatus;
	UINT8 uNum;
	CANmod3_MSGOBJECT Mod3Msg;
	CAN_MSGOBJECT Msg;


	uCanRxStatus = CANmod3_GetRxBufferStatus(pCanHandle->pmod3_can);
	DebugZone( ZONE_CAN_DEBUG, ("CAN rx uCanRxStatus is 0x%x!\r\n", uCanRxStatus) );

	taskENTER_CRITICAL();
	for(uNum = 0; uNum < CANmod3_RX_MAILBOX; uNum++)
	{
		if(uCanRxStatus & (0x1 << uNum))
		{
			Mod3Msg.l = 0;
			Mod3Msg.id = 0;
			Mod3Msg.dataHigh = 0;
			Mod3Msg.dataLow = 0;
			if(CANmod3_VALID_MSG == CANmod3_GetMessageN(pCanHandle->pmod3_can, uNum, &Mod3Msg))
			{
				Msg.ide = Mod3Msg.ide;
				Msg.rtr = Mod3Msg.rtr;
				Msg.dlc = Mod3Msg.dlc;
				Msg.id  = CANmod3_GetID(&Mod3Msg);
				Msg.dataHigh = Mod3Msg.dataHigh;
				Msg.dataLow  = Mod3Msg.dataLow;

				virtio_can_send_frame(uNum, &Msg, true);

				ASSERT( pCanHandle->RxChannels[uNum] !=0);
				if( errQUEUE_FULL == xQueueSend( pCanHandle->RxChannels[uNum], &Msg, 0 ) )
					DebugZone( ZONE_CAN_ERROR, ("ERR: rx queue is full in CAN_RxHandle!\r\n") );
			}
			else
			{
				DebugZone( ZONE_CAN_ERROR, ("ERR: CANmod3_GetMessageN failed in CAN_RxHandle!\r\n") );
				break;
			}
			uCanRxStatus &= ~(0x1 << uNum);
		}

		if(0 == uCanRxStatus)
			break;
	}
	taskEXIT_CRITICAL();
}

static void CAN_TxHandle(CAN_HANDLE* pCanHandle)
{
	/* if need set event to app tell the Tx have done? */
}

static void CAN_InterruptHandle(CAN_HANDLE* pCanHandle)
{
	UINT32 uCanIntStatus;

	uCanIntStatus = CANmod3_GetIntStatus(pCanHandle->pmod3_can);

	CANmod3_ClearIntStatus(pCanHandle->pmod3_can, uCanIntStatus);
	DebugZone( ZONE_CAN_IST, ("CAN port %d uCanIntStatus is 0x%x!\r\n",
				pCanHandle->can_port_num, uCanIntStatus) );
	if( uCanIntStatus & CANMOD3_INT_RX_MSG )
	{
		CAN_RxHandle( pCanHandle );
		DebugZone( ZONE_CAN_IST, ("CAN(%d) rx interrupt!\r\n",
					pCanHandle->can_port_num) );
	}

	if( uCanIntStatus & CANMOD3_INT_TX_MSG )
	{
		CAN_TxHandle(pCanHandle);
		DebugZone( ZONE_CAN_IST, ("CAN(%d) tx interrupt!\r\n",
					pCanHandle->can_port_num) );
	}

	if( uCanIntStatus & CANMOD3_INT_RTR_MSG )
	{
		DebugZone( ZONE_CAN_IST, ("CAN(%d) IST - rtr_msg interrupt!\r\n",
					pCanHandle->can_port_num) );
	}

	if( uCanIntStatus & CANMOD3_INT_ERROR_MASK )
	{

		if( uCanIntStatus & CANMOD3_INT_ARB_LOSS )
		{
			DebugZone( ZONE_CAN_ERROR, ("CAN(%d) IST - arb_loss intrerrupt!\r\n",
						pCanHandle->can_port_num) );
		}

		if( uCanIntStatus & CANMOD3_INT_OVR_LOAD )
		{
			DebugZone( ZONE_CAN_ERROR, ("CAN(%d) IST - over_load interrupt!\r\n",
						pCanHandle->can_port_num) );
		}

		if( uCanIntStatus & CANMOD3_INT_BIT_ERR )
		{
			DebugZone( ZONE_CAN_ERROR, ("CAN(%d) IST - bit error interrupt!\r\n",
						pCanHandle->can_port_num) );
		}

		if( uCanIntStatus & CANMOD3_INT_STUFF_ERR )
		{
			DebugZone( ZONE_CAN_ERROR, ("CAN(%d) IST - bit stuffing error interrupt!\r\n",
						pCanHandle->can_port_num) );
		}

		if( uCanIntStatus & CANMOD3_INT_ACK_ERR )
		{
			DebugZone( ZONE_CAN_ERROR, ("CAN(%d) IST - ack error interrupt!\r\n",
						pCanHandle->can_port_num) );
		}

		if( uCanIntStatus & CANMOD3_INT_FORM_ERR )
		{
			DebugZone( ZONE_CAN_ERROR, ("CAN(%d) IST - format error interrupt!\r\n",
						pCanHandle->can_port_num) );
		}

		if( uCanIntStatus & CANMOD3_INT_CRC_ERR )
		{
			DebugZone( ZONE_CAN_ERROR, ("CAN(%d) IST - CRC error interrupt!\r\n",
						pCanHandle->can_port_num) );
		}

		if( uCanIntStatus & CANMOD3_INT_BUS_OFF )
		{
			DebugZone( ZONE_CAN_ERROR, ("CAN(%d) IST - bus_off interrupt!\r\n",
						pCanHandle->can_port_num) );
		}

		if( uCanIntStatus & CANMOD3_INT_RX_MSG_LOST )
		{
			DebugZone( ZONE_CAN_ERROR, ("CAN(%d) IST - rx_message_lost interrupt!\r\n",
						pCanHandle->can_port_num) );
		}

		if( uCanIntStatus & CANMOD3_INT_STUCK_AT_0 )
		{
			DebugZone( ZONE_CAN_ERROR, ("CAN(%d) IST - stuck_at_0 interrupt!\r\n",
						pCanHandle->can_port_num) );
		}

		if( uCanIntStatus & CANMOD3_INT_SST_FAILURE )
		{
			DebugZone( ZONE_CAN_ERROR, ("CAN(%d) IST - sst_failure interrupt!\r\n",
						pCanHandle->can_port_num) );
		}
	}
}

static void CAN0_vHandlerTask(void * pvParameters)
{
	CAN_HANDLE* pCanHandle = (CAN_HANDLE *) pvParameters;

	for( ;; )
	{
		xSemaphoreTake( g_SemaphoreIntrHandle0, portMAX_DELAY );

		CAN_InterruptHandle(pCanHandle);

		NVIC_EnableIRQ(INT_CBUS0_IRQn);
	}
}

static void CAN1_vHandlerTask(void * pvParameters)
{
	CAN_HANDLE* pCanHandle = (CAN_HANDLE *) pvParameters;

	for( ;; )
	{
		xSemaphoreTake( g_SemaphoreIntrHandle1, portMAX_DELAY );

		CAN_InterruptHandle(pCanHandle);

		NVIC_EnableIRQ(INT_CBUS1_IRQn);
	}
}
/**
*  CAN_Init() initializes CAN device structure as well as the CAN controller itself.
*
*  @par Operation
*       - Initializes pCanHandle->pmod3_can device structure
*       - Initializes all receive mailboxes and disables them (their settings are memory
*         based and are not affected by a system reset!)
*       - Configures the CAN controller
*
*  @param   uPortNum   Which can controller is used.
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
CAN_HANDLE* CAN_Init( unsigned uPortNum,
			UINT32 bitRate,
			PCAN_CONFIG_REG pcan_config,
			UINT8 basic_can_rx_mb,
			UINT8 basic_can_tx_mb )
{
	UINT32 n;
	CAN_HANDLE* pCanHandle =( CAN_HANDLE* )pvPortMalloc( sizeof( CAN_HANDLE ) );

	if( !pCanHandle )
	{
		DebugZone( ZONE_CAN_ERROR,
			( "ERR: allocating memroy for pCanHandle failed in CAN_Init!\r\n" ) );
		return 0;
	}

	memset( pCanHandle, 0, sizeof( CAN_HANDLE ) );

	pCanHandle->can_port_num = uPortNum;

	for( n = 0; n < CANmod3_RX_MAILBOX; n++ )
		pCanHandle->RxChannels[n] = ( void* )0;

	pCanHandle->RxChannelSemaphore = NULL;
	pCanHandle->RxChannelSemaphore = xSemaphoreCreateMutex();
	if( !pCanHandle->RxChannelSemaphore )
	{
		DebugZone( ZONE_CAN_ERROR,
			( "ERR: xSemaphoreCreateMutex failed in CAN_Init!\r\n" ) );
		return 0;
	}

	pCanHandle->pmod3_can = ( canmod3_instance_t* )pvPortMalloc( sizeof( canmod3_instance_t ) );
	if( !pCanHandle->pmod3_can )
	{
		DebugZone( ZONE_CAN_ERROR,
			( "ERR: allocating memroy for pmod3_can failed in CAN_Init!\r\n" ) );
		return 0;
	}
	memset( pCanHandle->pmod3_can, 0, sizeof( canmod3_instance_t ) );

	if( CANmod3_OK != CANmod3_Init( pCanHandle->pmod3_can,
					uPortNum,
					bitRate,
					pcan_config,
					basic_can_rx_mb,	/* Number of Basic CAN rx mailboxes */
					basic_can_tx_mb		/* Number of Basid CAN tx mailboxes */
					))
	{
		DebugZone( ZONE_CAN_ERROR,
				( "ERR: CANmod3_Init failed in CAN_Init!\r\n" ) );
		return 0;
	}

	pCanHandle->xCanISTHandle = NULL;
	if( uPortNum == CAN_PORT0 )
	{
		g_SemaphoreIntrHandle0 = NULL;
		g_SemaphoreIntrHandle0 = xSemaphoreCreateBinary();
		if( !g_SemaphoreIntrHandle0 )
		{
			DebugZone( ZONE_CAN_ERROR,
					("ERR: xSemaphoreCreateBinary failed in CAN_Init!\r\n" ) );
			return 0;
		}
		xTaskCreate( CAN0_vHandlerTask, 0, configMINIMAL_STACK_SIZE,
				pCanHandle, tskIDLE_PRIORITY + 2, &pCanHandle->xCanISTHandle );
		/* The interrupt should be enable after interrupt handle is
		 * created*/
		NVIC_EnableIRQ(INT_CBUS0_IRQn);
	}

	if( uPortNum == CAN_PORT1 )
	{
		g_SemaphoreIntrHandle1 = NULL;
		g_SemaphoreIntrHandle1 = xSemaphoreCreateBinary();
		if ( !g_SemaphoreIntrHandle1 )
		{
			DebugZone( ZONE_CAN_ERROR,
					( "ERR: xSemaphoreCreateBinary failed in CAN_Init!\r\n" ) );
			return 0;
		}
		xTaskCreate( CAN1_vHandlerTask, 0, configMINIMAL_STACK_SIZE,
				pCanHandle, tskIDLE_PRIORITY + 2, &pCanHandle->xCanISTHandle );
		/* The interrupt should be enable after interrupt handle is
		 * created*/
		NVIC_EnableIRQ(INT_CBUS1_IRQn);
	}
	return pCanHandle;
}

portCHAR CAN_Deinit( CAN_HANDLE* pCanHandle )
{
	UINT32 n;

	if( !pCanHandle )
	{
		/* Can't do much without this */
		DebugZone( ZONE_CAN_ERROR,
			( "ERR: CAN_Deinit can't find pCanHandle!\r\n" ) );
		return CAN_ERR;
	}

	/* Disable interrupt */
	if( CAN_PORT0 == pCanHandle->can_port_num )
	{
		NVIC_DisableIRQ( INT_CBUS0_IRQn );
		if( g_SemaphoreIntrHandle0 )
			vSemaphoreDelete( g_SemaphoreIntrHandle0 );
	}

	if( CAN_PORT1 == pCanHandle->can_port_num )
	{
		NVIC_DisableIRQ( INT_CBUS1_IRQn );
		if( g_SemaphoreIntrHandle1 )
			vSemaphoreDelete( g_SemaphoreIntrHandle1 );
	}

	/* Delete IST*/
	if( pCanHandle->xCanISTHandle )
		vTaskDelete( pCanHandle->xCanISTHandle );

	/* Free resources */
	if( pCanHandle->pmod3_can )
		vPortFree( pCanHandle->pmod3_can );

	if( pCanHandle->RxChannelSemaphore )
		vSemaphoreDelete( pCanHandle->RxChannelSemaphore );

	/* Delete receive queue */
	for( n = 0; n < CANmod3_RX_MAILBOX; n++ )
	{
		if( ( void* )0 != pCanHandle->RxChannels[n] )
		{
			vQueueDelete( pCanHandle->RxChannels[n] );
			pCanHandle->RxChannels[n] = ( void* )0;
		}
	}

	if( pCanHandle )
		vPortFree( pCanHandle );

	return CAN_OK;
}

portCHAR CAN_Start(CAN_HANDLE* pCanHandle, UINT32 WorkMode)
{

	taskENTER_CRITICAL();
	CANmod3_Mode(pCanHandle->pmod3_can, WorkMode);

	CANmod3_ClearIntStatus(pCanHandle->pmod3_can, CANMOD3_INT_MASK);

	CANmod3_SetIntEbl( pCanHandle->pmod3_can, CANMOD3_INT_ARB_LOSS | CANMOD3_INT_OVR_LOAD | CANMOD3_INT_BIT_ERR
					| CANMOD3_INT_STUFF_ERR | CANMOD3_INT_ACK_ERR | CANMOD3_INT_FORM_ERR
					| CANMOD3_INT_CRC_ERR | CANMOD3_INT_BUS_OFF | CANMOD3_INT_RX_MSG_LOST
					| CANMOD3_INT_TX_MSG  | CANMOD3_INT_RX_MSG | CANMOD3_INT_RTR_MSG
					| CANMOD3_INT_STUCK_AT_0 | CANMOD3_INT_SST_FAILURE );

	CANmod3_Start(pCanHandle->pmod3_can);
	taskEXIT_CRITICAL();

	return CAN_OK;
}


portCHAR CAN_Stop(CAN_HANDLE* pCanHandle)
{
	taskENTER_CRITICAL();
	CANmod3_SetIntEbl(pCanHandle->pmod3_can, 0);
	CANmod3_ClearIntStatus(pCanHandle->pmod3_can, CANMOD3_INT_MASK);
	CANmod3_Stop(pCanHandle->pmod3_can);
	taskEXIT_CRITICAL();

	return CAN_OK;
}


portCHAR  CAN_ReConfigCoreInRunning(CAN_HANDLE* pCanHandle, UINT32 cfg)
{
	taskENTER_CRITICAL();
	CANmod3_SetConfigReg(pCanHandle->pmod3_can, cfg);
	taskEXIT_CRITICAL();

	return CAN_OK;
}

xQueueHandle CAN_ReceiveQueueCreate( CAN_HANDLE* pCanHandle,
			PCAN_FILTEROBJECT pFilter,
			UINT8 n,	/* the index of message object buffers*/
			portBASE_TYPE uxQueueLength)
{
	CANmod3_RXMSGOBJECT Mod3RxMsg;
	xQueueHandle theQ;
	UINT8 mob;

	ASSERT(n < CANmod3_RX_MAILBOX);

	xSemaphoreTake(pCanHandle->RxChannelSemaphore, portMAX_DELAY);
	if(pCanHandle->RxChannels[n] != (void *)0)
	{
		xSemaphoreGive(pCanHandle->RxChannelSemaphore);
		DebugZone( ZONE_CAN_ERROR, ("ERR: This buffer have been used!\r\n") );
		return 0;
	}

	theQ = xQueueCreate(uxQueueLength, sizeof(CAN_MSGOBJECT));
	if( theQ == 0)
	{
		xSemaphoreGive(pCanHandle->RxChannelSemaphore);
		return theQ;
	}

	if(n < CANmod3_RX_MAILBOX - pCanHandle->pmod3_can->basic_can_rx_mb)
	{
		pCanHandle->RxChannels[n] = theQ;
	}
	else
	{
		for (mob = CANmod3_RX_MAILBOX - pCanHandle->pmod3_can->basic_can_rx_mb; mob < CANmod3_RX_MAILBOX; mob++)
		{
			pCanHandle->RxChannels[mob] = theQ;
		}
	}
	xSemaphoreGive(pCanHandle->RxChannelSemaphore);

	taskENTER_CRITICAL();
	/* full can */
	if(n < CANmod3_RX_MAILBOX - pCanHandle->pmod3_can->basic_can_rx_mb)
	{
		Mod3RxMsg.id = 0;			/* Transfer the ID.*/
		Mod3RxMsg.dataLow = 0;			/* lower data */
		Mod3RxMsg.dataHigh = 0;			/* higher data */
		Mod3RxMsg.acr.l = pFilter->acr.l;
		Mod3RxMsg.amr.l = pFilter->amr.l;
		Mod3RxMsg.amr_d = pFilter->amcr_d.mask;
		Mod3RxMsg.acr_d = pFilter->amcr_d.code;
		Mod3RxMsg.rxb.l = CANMOD3_RX_BUFFER_EBL | CANMOD3_RX_INT_EBL;

		if(CANmod3_OK != CANmod3_ConfigBufferN(pCanHandle->pmod3_can, n, &Mod3RxMsg))
		{
			DebugZone( ZONE_CAN_ERROR, ("ERR: CANmod3_ConfigBufferN() failed in CAN_ReceiveQueueCreate()!\r\n") );
			pCanHandle->RxChannels[n] = (void *)0;
			theQ = 0;
		}
	}
	else
	{	/* basic can */
		if(CANmod3_OK != CANmod3_ConfigBuffer(pCanHandle->pmod3_can, pFilter, CANMOD3_RX_BUFFER_EBL | CANMOD3_RX_INT_EBL))
		{
			DebugZone( ZONE_CAN_ERROR, ("ERR: CANmod3_ConfigBuffer() failed in CAN_ReceiveQueueCreate()!\r\n") );

			for (mob = CANmod3_RX_MAILBOX - pCanHandle->pmod3_can->basic_can_rx_mb; mob < CANmod3_RX_MAILBOX; mob++)
			{
				pCanHandle->RxChannels[mob] = (void *)0;
			}

			theQ = 0;
		}
	}
	taskEXIT_CRITICAL();

	return theQ;
}


portCHAR CAN_ReceiveQueueReConfig(CAN_HANDLE* pCanHandle,
				PCAN_FILTEROBJECT pFilter,
				UINT8 n)
{
	CANmod3_RXMSGOBJECT Mod3RxMsg;
	char retv = CANmod3_ERR;

	ASSERT(n < CANmod3_RX_MAILBOX);

	if(pCanHandle->RxChannels[n] == (void*)0)
	{
		DebugZone( ZONE_CAN_ERROR, ("ERR: This buffer have not beed used!\r\n") );
		return retv;
	}

	taskENTER_CRITICAL();
	/* full can */
	if(n < CANmod3_RX_MAILBOX - pCanHandle->pmod3_can->basic_can_rx_mb)
	{
		Mod3RxMsg.id = 0;			/* Transfer the ID.*/
		Mod3RxMsg.dataLow = 0;     	 	/* lower data */
		Mod3RxMsg.dataHigh = 0;   		/* higher data */
		Mod3RxMsg.acr.l = pFilter->acr.l;
		Mod3RxMsg.amr.l = pFilter->amr.l;
		Mod3RxMsg.amr_d = pFilter->amcr_d.mask;
		Mod3RxMsg.acr_d = pFilter->amcr_d.code;
		Mod3RxMsg.rxb.l = CANMOD3_RX_BUFFER_EBL | CANMOD3_RX_INT_EBL;

		retv = CANmod3_ConfigBufferN(pCanHandle->pmod3_can, n, &Mod3RxMsg);
	}
	else
	{
		retv = CANmod3_ConfigBuffer(pCanHandle->pmod3_can,
				pFilter, CANMOD3_RX_BUFFER_EBL | CANMOD3_RX_INT_EBL );
	}
	taskEXIT_CRITICAL();

	return retv;
}

portCHAR CAN_StopReceiveQueue(CAN_HANDLE* pCanHandle, UINT8 n)
{
	CANmod3_RXMSGOBJECT Mod3RxMsg;
	CANmod3_FILTEROBJECT Mod3Filter;
	char retv = CANmod3_ERR;

	ASSERT(n < CANmod3_RX_MAILBOX);

	if(pCanHandle->RxChannels[n] == (void*)0)
	{
		DebugZone( ZONE_CAN_ERROR, ("ERR: This buffer have not beed used!\r\n") );
		return retv;
	}

	taskENTER_CRITICAL();
	/* full can */
	if(n < CANmod3_RX_MAILBOX - pCanHandle->pmod3_can->basic_can_rx_mb)
	{
		Mod3RxMsg.rxb.l = 0;

		retv = CANmod3_ConfigBufferN(pCanHandle->pmod3_can, n, &Mod3RxMsg);
	}
	else
	{
		retv = CANmod3_ConfigBuffer(pCanHandle->pmod3_can, &Mod3Filter, 0);
	}

	taskEXIT_CRITICAL();
	return retv;
}

portCHAR CAN_DeleteReceiveQueue(CAN_HANDLE* pCanHandle, UINT8 n)
{
	UINT8 mob;

	ASSERT(n < CANmod3_RX_MAILBOX);

	if(pCanHandle->RxChannels[n] == (void*)0)
	{
		return CAN_INVALID_MAILBOX;
	}

	taskENTER_CRITICAL();
	/* full can */
	if(n < CANmod3_RX_MAILBOX - pCanHandle->pmod3_can->basic_can_rx_mb)
	{
		vQueueDelete( pCanHandle->RxChannels[n] );
		pCanHandle->RxChannels[n] = ( void* )0;
	}
	else
	{
		vQueueDelete( pCanHandle->RxChannels[n] );
		for(mob = CANmod3_RX_MAILBOX - pCanHandle->pmod3_can->basic_can_rx_mb;
			mob < CANmod3_RX_MAILBOX;
			mob++)
		{
			pCanHandle->RxChannels[mob] = (void *)0;
		}
	}

	taskEXIT_CRITICAL();
	return CAN_OK;
}

portCHAR CAN_Send(CAN_HANDLE* pCanHandle,
			PCAN_MSGOBJECT pMsg,
			UINT8 n,
			UINT32 bSst)	/* Single Shot Transmission */
{
	char retv = CAN_OK;
	CANmod3_MSGOBJECT Mod3Msg;

	ASSERT(n < CANmod3_RX_MAILBOX);

	/* id is left aligned */
	if (pMsg->ide)
		Mod3Msg.id = pMsg->id;
	else
		Mod3Msg.id = pMsg->id << 18;

	Mod3Msg.dataHigh = pMsg->dataHigh;
	Mod3Msg.dataLow = pMsg->dataLow;
	Mod3Msg.dlc = pMsg->dlc;
	Mod3Msg.ide= pMsg->ide;
	Mod3Msg.rtr = pMsg->rtr;

	/* basic can */
	if(n < CANmod3_TX_MAILBOX - pCanHandle->pmod3_can->basic_can_tx_mb)
	{
		if( CANmod3_OK != (retv = CANmod3_TxMaiboxNReady(pCanHandle->pmod3_can, n)))
			return retv;

		if(CANmod3_OK != (retv = CANmod3_SendMessageN(pCanHandle->pmod3_can, n, bSst, &Mod3Msg)))
			return retv;
	}
	else	/* full can */
	{
		if( CANmod3_OK != (retv = CANmod3_SendMessageReady(pCanHandle->pmod3_can)))
			return retv;

		if(CANmod3_OK != (retv = CANmod3_SendMessage(pCanHandle->pmod3_can,&Mod3Msg)))
			return retv;
	}

	return  retv;
}

portCHAR CAN_AbortTxBufferN(CAN_HANDLE* pCanHandle, UINT8 n)
{
	return CANmod3_SendMessageAbortN(pCanHandle->pmod3_can, n);
}


portCHAR CAN_RTRMessageNCreate(CAN_HANDLE* pCanHandle,
				PCAN_MSGOBJECT pMsg,
				PCAN_FILTEROBJECT pFilter,
				UINT8 n)
{
	char retv = CANmod3_ERR;
	CANmod3_RXMSGOBJECT Mod3RxMsg;

	if(n > CANmod3_RX_MAILBOX - pCanHandle->pmod3_can->basic_can_rx_mb)
	{
		DebugZone( ZONE_CAN_ERROR, ("ERR: This buffer is not full can buffer!\r\n") );
		return retv;
	}

	xSemaphoreTake(pCanHandle->RxChannelSemaphore, portMAX_DELAY);
	if(pCanHandle->RxChannels[n] != (void *)0)
	{
		xSemaphoreGive(pCanHandle->RxChannelSemaphore);
		DebugZone( ZONE_CAN_ERROR, ("ERR: This buffer is being used!\r\n") );
		return retv;
	}

	pCanHandle->RxChannels[n] = (void *)0xffff;	/* this mob is in use now! */
	xSemaphoreGive(pCanHandle->RxChannelSemaphore);

	/* id is left aligned*/
	if (pMsg->ide)
		Mod3RxMsg.id = pMsg->id;		/* Transfer the ID.*/
	else
		Mod3RxMsg.id = pMsg->id << 18;

	Mod3RxMsg.dataLow	= pMsg->dataLow;
	Mod3RxMsg.dataHigh	= pMsg->dataHigh;
	Mod3RxMsg.rxb.l		= 0;
	Mod3RxMsg.rxb.ide	= pMsg->ide;
	Mod3RxMsg.rxb.dlc	= pMsg->dlc;
	Mod3RxMsg.acr.l		= pFilter->acr.l;
	Mod3RxMsg.amr.l 	= pFilter->amr.l;
	Mod3RxMsg.amr_d 	= pFilter->amcr_d.mask;
	Mod3RxMsg.acr_d 	= pFilter->amcr_d.code;

	Mod3RxMsg.rxb.l |= CANMOD3_RX_RTR_REPLY_EBL | CANMOD3_RX_BUFFER_EBL | CANMOD3_RX_INT_EBL;

	taskENTER_CRITICAL();
	if(CANmod3_OK != (retv = CANmod3_ConfigBufferN(pCanHandle->pmod3_can, n, &Mod3RxMsg)))
	{
		pCanHandle->RxChannels[n] = (void *)0;		/* this mob is not use now!*/
	}
	taskEXIT_CRITICAL();

	return retv;
}

portCHAR CAN_SetRTRMessageN(CAN_HANDLE* pCanHandle,
				PCAN_MSGOBJECT pMsg,
				UINT8 n)
{
	char retv = CANmod3_ERR;
	CANmod3_MSGOBJECT Mod3Msg;

	if(pCanHandle->RxChannels[n] == (void *)0)
	{
		DebugZone( ZONE_CAN_ERROR, ("ERR: This buffer is not be used!\r\n") );
		return retv;
	}

	/* id is left aligned */
	if (pMsg->ide)
		Mod3Msg.id = pMsg->id;
	else
		Mod3Msg.id = pMsg->id << 18;

	Mod3Msg.dataHigh = pMsg->dataHigh;
	Mod3Msg.dataLow = pMsg->dataLow;

	taskENTER_CRITICAL();
	if(CANmod3_OK != (retv = CANmod3_SetRTRMessageN(pCanHandle->pmod3_can, n, &Mod3Msg)))
	{
		DebugZone( ZONE_CAN_ERROR, ("ERR: Set RTR Message failed!\r\n") );
	}
	taskEXIT_CRITICAL();

	return retv;
}


portCHAR CAN_RTRMessageAbortN(CAN_HANDLE* pCanHandle, UINT8 n)
{
	char retv = CANmod3_ERR;

	if(pCanHandle->RxChannels[n] == (void *)0)
	{
		DebugZone( ZONE_CAN_ERROR, ("ERR: This buffer is not be used!\r\n") );
		return retv;
	}

	taskENTER_CRITICAL();
	if(CANmod3_OK != (retv = CANmod3_RTRMessageAbortN(pCanHandle->pmod3_can, n)))
	{
		DebugZone( ZONE_CAN_ERROR, ("ERR: RTR Message abort failed!\r\n") );
	}
	taskEXIT_CRITICAL();

	return retv;
}

portCHAR CAN_RTRMessageNDelete(CAN_HANDLE* pCanHandle, UINT8 n)
{
	char retv = CANmod3_ERR;
	CANmod3_RXMSGOBJECT Mod3RxMsg;

	if(pCanHandle->RxChannels[n] == (void *)0)
	{
		DebugZone( ZONE_CAN_ERROR, ("ERR: This buffer is not be used!\r\n") );
		return retv;
	}

	Mod3RxMsg.rxb.l = 0;

	taskENTER_CRITICAL();
	if(CANmod3_OK == (retv = CANmod3_ConfigBufferN(pCanHandle->pmod3_can, n, &Mod3RxMsg)))
	{
		pCanHandle->RxChannels[n] = (void *)0;		/* this mob is not use now!*/
	}
	taskEXIT_CRITICAL();

	return retv;
}

/*
* only for arbitration test
*/
portCHAR CAN_ArbTestFunction(CAN_HANDLE* pCanHandle0, PCAN_MSGOBJECT pMsg0,
			CAN_HANDLE* pCanHandle1, PCAN_MSGOBJECT pMsg1, UINT32 n, UINT32 bSst)
{
	char retv = CANmod3_ERR;
	CANmod3_MSGOBJECT Mod3Msg0, Mod3Msg1;

	if (pMsg0->ide)
		Mod3Msg0.id = pMsg0->id;
	else
		Mod3Msg0.id = pMsg0->id << 18;

	Mod3Msg0.dataHigh = pMsg0->dataHigh;
	Mod3Msg0.dataLow = pMsg0->dataLow;
	Mod3Msg0.l = 0;
	Mod3Msg0.dlc = pMsg0->dlc;
	Mod3Msg0.ide= pMsg0->ide;
	Mod3Msg0.rtr = pMsg0->rtr;

	if (pMsg1->ide)
		Mod3Msg1.id = pMsg1->id;
	else
		Mod3Msg1.id = pMsg1->id << 18;

	Mod3Msg1.dataHigh = pMsg1->dataHigh;
	Mod3Msg1.dataLow = pMsg1->dataLow;
	Mod3Msg1.l = 0;
	Mod3Msg1.dlc = pMsg1->dlc;
	Mod3Msg1.ide= pMsg1->ide;
	Mod3Msg1.rtr = pMsg1->rtr;

	if( CANmod3_OK != (retv = CANmod3_TxMaiboxNReady(pCanHandle0->pmod3_can, n)))
		return retv;
	pCanHandle0->pmod3_can->hw_reg->TxMsg[n].id = Mod3Msg0.id;
	pCanHandle0->pmod3_can->hw_reg->TxMsg[n].dataLow = Mod3Msg0.dataLow;
	pCanHandle0->pmod3_can->hw_reg->TxMsg[n].dataHigh = Mod3Msg0.dataHigh;

	if( CANmod3_OK != (retv = CANmod3_TxMaiboxNReady(pCanHandle1->pmod3_can, n)))
		return retv;
	pCanHandle1->pmod3_can->hw_reg->TxMsg[n].id = Mod3Msg1.id;
	pCanHandle1->pmod3_can->hw_reg->TxMsg[n].dataLow = Mod3Msg1.dataLow;
	pCanHandle1->pmod3_can->hw_reg->TxMsg[n].dataHigh = Mod3Msg1.dataHigh;
	if(CAN_SEND_SST == bSst)
	{
		pCanHandle0->pmod3_can->hw_reg->TxMsg[n].txb.l =
			Mod3Msg0.l | CANMOD3_TX_WPNH_EBL | CANMOD3_TX_WPNL_EBL | CANMOD3_TX_REQ | CANMOD3_TX_ABORT_REQ;
		pCanHandle1->pmod3_can->hw_reg->TxMsg[n].txb.l =
			Mod3Msg1.l | CANMOD3_TX_WPNH_EBL | CANMOD3_TX_WPNL_EBL | CANMOD3_TX_REQ | CANMOD3_TX_ABORT_REQ;
	}
	else
	{
		pCanHandle0->pmod3_can->hw_reg->TxMsg[n].txb.l =
			Mod3Msg0.l | CANMOD3_TX_WPNH_EBL | CANMOD3_TX_WPNL_EBL | CANMOD3_TX_REQ;
		pCanHandle1->pmod3_can->hw_reg->TxMsg[n].txb.l =
			Mod3Msg1.l | CANMOD3_TX_WPNH_EBL | CANMOD3_TX_WPNL_EBL | CANMOD3_TX_REQ;
	}
	return retv;
}

portCHAR CAN_Suspend( CAN_HANDLE* pCanHandle, PCAN_FILTEROBJECT pFilter, UINT8 n )
{
	CANmod3_RXMSGOBJECT Mod3RxMsg;

	Mod3RxMsg.id = 0;
	Mod3RxMsg.dataLow = 0;
	Mod3RxMsg.dataHigh = 0;
	Mod3RxMsg.acr.l = pFilter->acr.l;
	Mod3RxMsg.amr.l = pFilter->amr.l;
	Mod3RxMsg.amr_d = pFilter->amcr_d.mask;
	Mod3RxMsg.acr_d = pFilter->amcr_d.code;
	Mod3RxMsg.rxb.l = CANMOD3_RX_BUFFER_EBL | CANMOD3_RX_INT_EBL;

	CANmod3_ConfigBufferN( pCanHandle->pmod3_can, n, &Mod3RxMsg );
	/*
	gpio_set_direction_output(GPIO_RTC_0, 0);
	gpio_set_direction_output(GPIO_RTC_2, 0);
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
void __on_retain retain_can_send(int data)
{
	SOC_REG(A7DA_CANBUS0_TX_BUF0_IDE) = CAN_SLEEP_TEST_SEND_DATA_ID;
	SOC_REG(A7DA_CANBUS0_TX_BUF0_DH) = CAN_SLEEP_TEST_SEND_DATA_H;
	SOC_REG(A7DA_CANBUS0_TX_BUF0_DL) = data;
	SOC_REG(A7DA_CANBUS0_TX_BUF0_CTRL) = (8 << 16) | CANMOD3_TX_WPNH_EBL |
				CANMOD3_TX_WPNL_EBL | CANMOD3_TX_REQ;
}

portCHAR __on_retain CAN_Resume(void)
{
	UINT32 rx_ctl;
	UINT32 rx_id;
	UINT8 mode;
	UINT32 pwrc_can_status;

	/*
	gpio_set_direction_output(GPIO_RTC_0, 1);
	gpio_set_direction_output(GPIO_RTC_2, 1);
	retain_can_send();
	*/
	pwrc_can_status = iobridge_register_read(A7DA_PWRC_RTC_CAN_CTRL);
	if(PWRC_CAN_PRE_WAKEUP_MODE_M3PD & pwrc_can_status)
		return PM_WAKEUP_CANBUS_MODE_WAKEUP_A7;

	/* Need clear the canbus interrupt status*/
	SOC_REG(A7DA_CANBUS0_INT_STATUS) = CANMOD3_INT_MASK;

	rx_ctl = SOC_REG(A7DA_CANBUS0_RX_BUF0_CTRL);
	if(rx_ctl & A7DA_CANBUS_RX_CTRL_IDE)
		rx_id = SOC_REG(A7DA_CANBUS0_RX_BUF0_IDE) >> 3;
	else
		rx_id = SOC_REG(A7DA_CANBUS0_RX_BUF0_IDE) >> 21;

	SOC_REG(A7DA_CANBUS0_RX_BUF0_CTRL) = A7DA_CANBUS_RX_CTRL_MSGAV;
	switch (rx_id)
	{
	case CANBUS_ID_WAKEUP_M3:
		mode = PM_WAKEUP_CANBUS_MODE_WAKEUP_M3;
		break;
	case CANBUS_ID_WAKEUP_A7:
		mode = PM_WAKEUP_CANBUS_MODE_WAKEUP_A7;
		break;
	case CANBUS_ID_REARVIEW_START:
		mode = PM_WAKEUP_CANBUS_MODE_TRIGGER_REARVIEW;
		MEM(PM_ARG_CAN_TRIGGER_REARVIEW) = CANBUS_TRIGGER_REARVIEW_MAGIC;
		break;
	default :
		mode = PM_WAKEUP_CANBUS_MODE_GOTO_SLEEP;
	}
	return mode;
}
