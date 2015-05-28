/******************************************************************************
 * canbus_sw_test_lib.c - Util for Software team (core validation) CANBUS test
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
#include "soc_irq.h"
#include "core_cm3.h"

#include "canbus.h"
#include "canbus_sw_test_lib.h"


#define CAN_BUS_TEST_NORMAL_ID_MAX	0x800
#define CAN_BUS_TEST_EXT_ID_MAX		0x20000000
/*-----------------------------------------------------------*/

static int
can_data_check(PCAN_MSGOBJECT prxmsg, PCAN_MSGOBJECT ptxmsg, int rtr, int little_end)
{
	int i = 0;

	if( (prxmsg->id != ptxmsg->id) || (prxmsg->dlc != ptxmsg->dlc) || (prxmsg->rtr != ptxmsg->rtr) )
		goto err;
	if( 0 != rtr )
		return true;
	if(1 == little_end)
	{
		for( i = 0; i < ptxmsg->dlc; i++ )
		{
			if( prxmsg->data[i] != ptxmsg->data[i])
				goto err;
		}
	}
	else
	{
		if(ptxmsg->dlc < 5)
			for( i = 0; i < ptxmsg->dlc; i++ )
			{
				if( prxmsg->data[3-i] != ptxmsg->data[3-i])
					goto err;
			}
		else
		{
			if( prxmsg->dataHigh != ptxmsg->dataHigh)
				goto err;
			for( i = 0; i < ptxmsg->dlc - 4; i++ )
			{
				if( prxmsg->data[7-i] != ptxmsg->data[7-i])
					goto err;
			}
		}
	}
	return true;
err:
	DebugMsg( "tx msg: rtr(0x%x), id(0x%x), data_len(0x%x), datahigh(0x%x), datalow(0x%x)\r\n",
		ptxmsg->rtr, ptxmsg->id, ptxmsg->dlc, ptxmsg->dataHigh, ptxmsg->dataLow );
	DebugMsg( "rx msg: rtr(0x%x), id(0x%x), data_len(0x%x), datahigh(0x%x), datalow(0x%x)\r\n",
		prxmsg->rtr, prxmsg->id, prxmsg->dlc, prxmsg->dataHigh, prxmsg->dataLow );
	return false;
}

int
canbus_basic_rtr_test( CAN_HANDLE*  pRxHandle,
			xQueueHandle queue,
			CAN_HANDLE*  pTxHandle,
			int buf_num )
{
	int i;
	CAN_MSGOBJECT rx_packet, tx_packet;
	CAN_FILTEROBJECT Filter;

	Filter.amr.l = 0xffffffff;
	Filter.acr.l = 0;
	Filter.amcr_d.mask = 0xffff;
	Filter.amcr_d.code = 0;

	CAN_ReceiveQueueReConfig( pRxHandle, &Filter, buf_num );

	DebugMsg( "start rtr test>>>>>>>>\r\n" );
	for( i = 0; i < CAN_BASIC_TEST_NUM; i++ )
	{
		for(tx_packet.ide = 0; tx_packet.ide < 2; tx_packet.ide++)
		{
			if(0 == tx_packet.ide)
				tx_packet.id = rand_ul()%CAN_BUS_TEST_NORMAL_ID_MAX ;
			else
				tx_packet.id = rand_ul()%CAN_BUS_TEST_EXT_ID_MAX;

			tx_packet.rtr = 1;
			tx_packet.dlc = rand_ul()%9;
			tx_packet.dataHigh = tx_packet.dataLow = 0;
			CAN_Send(pTxHandle, &tx_packet, buf_num, CAN_SEND_NORMAL);

			rx_packet.dlc = 0;
			rx_packet.rtr = 0;
			rx_packet.id = 0;
			rx_packet.dataHigh = rx_packet.dataLow = 0;
			xQueueReceive( queue, &rx_packet, CAN_BASIC_RECEIVE_TIMEOUT );
			if( false == can_data_check( &rx_packet, &tx_packet, 1, 0 ) )
			{
				DebugMsg( "buffer (%d) , test (%d) data check error:\r\n", buf_num, i );
				return false;
			}
		}
		DebugMsg( "test(%d) success.\r\n", i );
	}
	return true;
}

int
canbus_basic_filter_ide_test( CAN_HANDLE*  pRxHandle,
			xQueueHandle queue,
			CAN_HANDLE*  pTxHandle,
			int buf_num, int little_end )
{
	CAN_MSGOBJECT rx_packet, tx_packet;
	CAN_FILTEROBJECT Filter;
	int ret = 0;
	int i;
	int f_ide, tx_ide;

	DebugMsg( "start filter ide test>>>>>>>>.\r\n" );
	Filter.amr.l = 0xfffffffe;
	Filter.amr.ide = 0;
	Filter.acr.l = 0;
	Filter.amcr_d.mask = 0xffff;
	Filter.amcr_d.code = 0;

	for( f_ide = 0; f_ide < 2; f_ide++ )
	{
		Filter.acr.ide = f_ide;
		CAN_ReceiveQueueReConfig( pRxHandle, &Filter, buf_num );

		for( tx_ide = 0; tx_ide < 2; tx_ide++ )
		{
			tx_packet.ide = tx_ide;
			DebugMsg( "filter ide is (%d), tx ide is (%d)\r\n", Filter.acr.ide, tx_packet.ide);
			for( i = 0; i < CAN_BASIC_FILTER_TEST_NUM; i++)
			{
				if(0 == tx_packet.ide)
					tx_packet.id = rand_ul()%CAN_BUS_TEST_NORMAL_ID_MAX ;
				else
					tx_packet.id = rand_ul()%CAN_BUS_TEST_EXT_ID_MAX;

				tx_packet.dlc = rand_ul()%9;
				tx_packet.rtr = 0;
				tx_packet.dataHigh = rand_ul();
				tx_packet.dataLow = rand_ul();
				CAN_Send(pTxHandle, &tx_packet, buf_num, CAN_SEND_SST);

				rx_packet.dlc = 0;
				rx_packet.rtr = 0;
				rx_packet.id = 0;
				rx_packet.dataHigh = rx_packet.dataLow = 0;
				ret = xQueueReceive( queue, &rx_packet, CAN_BASIC_RECEIVE_TIMEOUT );

				if( ((0 == Filter.acr.ide) && (1 == tx_packet.ide)) ||
					((1 == Filter.acr.ide) && (0 == tx_packet.ide)) )
				{
					if( errQUEUE_EMPTY != ret )
					{
						DebugMsg( "buffer(%d) filter ide test failed\r\n", buf_num );
						return false;
					}
				}
				else
				{
					if( false == can_data_check( &rx_packet, &tx_packet, 0, little_end ) )
					{
						DebugMsg( "buffer(%d), test(%d) data check error:\r\n", buf_num, i );
						return false;
					}
				}
				DebugMsg( "test(%d) success.\r\n", i );
			}
		}
	}
	return true;
}

int
canbus_basic_filter_rtr_test( CAN_HANDLE*  pRxHandle,
			xQueueHandle queue,
			CAN_HANDLE*  pTxHandle,
			int buf_num, int little_end  )
{
	CAN_MSGOBJECT rx_packet, tx_packet;
	CAN_FILTEROBJECT Filter;
	int ret = 0;
	int i;
	int f_rtr, tx_rtr;

	DebugMsg( "start filter rtr test>>>>>>>>\r\n" );
	Filter.amr.l = 0xfffffffe;
	Filter.amr.rtr = 0;
	Filter.acr.l = 0;
	Filter.amcr_d.mask = 0xffff;
	Filter.amcr_d.code = 0;

	for( f_rtr = 0; f_rtr < 2; f_rtr++ )
	{
		Filter.acr.rtr = f_rtr;
		CAN_ReceiveQueueReConfig( pRxHandle, &Filter, buf_num );

		for( tx_rtr = 0; tx_rtr < 2; tx_rtr++ )
		{
			tx_packet.rtr = tx_rtr;
			DebugMsg( "filter rtr is (%d), tx rtr is (%d)\r\n", Filter.acr.rtr, tx_packet.rtr );
			for( i = 0; i < CAN_BASIC_FILTER_TEST_NUM; i++)
			{
				tx_packet.ide = 0;
				tx_packet.dlc = rand_ul()%9;
				tx_packet.dataHigh = rand_ul();
				tx_packet.dataLow = rand_ul();
				tx_packet.id = rand_ul()%CAN_BUS_TEST_EXT_ID_MAX;
				if( tx_packet.id > CAN_BUS_TEST_NORMAL_ID_MAX )
					tx_packet.ide = 1;

				CAN_Send(pTxHandle, &tx_packet, buf_num, CAN_SEND_SST);

				rx_packet.dlc = 0;
				rx_packet.rtr = 0;
				rx_packet.id = 0;
				rx_packet.dataHigh = rx_packet.dataLow = 0;
				ret = xQueueReceive( queue, &rx_packet, CAN_BASIC_RECEIVE_TIMEOUT );
				if( ((0 == Filter.acr.rtr) && (1 == tx_packet.rtr)) ||
					((1 == Filter.acr.rtr) && (0 == tx_packet.rtr)) )
				{
					if( errQUEUE_EMPTY != ret )
					{
						DebugMsg( "buffer(%d) filter rtr test failed\r\n", buf_num );
						return false;
					}
				}
				else if((0 == Filter.acr.rtr) && (0 == tx_packet.rtr))
				{
					if( false == can_data_check( &rx_packet, &tx_packet, 0, little_end ) )
					{
						DebugMsg( "buffer (%d) , test (%d) data check error:\r\n", buf_num, i );
						return false;
					}
				}
				else
				{
					if( false == can_data_check( &rx_packet, &tx_packet, 1, 0 ) )
					{
						DebugMsg( "buffer (%d) , test (%d) data check error:\r\n", buf_num, i );
						return false;
					}
				}
				DebugMsg( "test(%d) success.\r\n", i );
			}
		}
	}
	return true;
}

int
canbus_basic_filter_id_test( CAN_HANDLE*  pRxHandle,
			xQueueHandle queue,
			CAN_HANDLE*  pTxHandle,
			int buf_num, int little_end )
{
	CAN_MSGOBJECT rx_packet, tx_packet;
	CAN_FILTEROBJECT Filter;
	int ret = 0;
	int id, i, j;

	DebugMsg( "start filter id test>>>>>>>>\r\n" );

	Filter.amr.l = 0;
	Filter.amr.ide = 1;
	Filter.amr.rtr = 1;
	Filter.acr.l = 0;
	Filter.amcr_d.mask = 0xffff;
	Filter.amcr_d.code = 0;

	for( i = 0; i < CAN_BASIC_FILTER_TEST_NUM; i++)
	{
		id = rand_ul()%CAN_BUS_TEST_EXT_ID_MAX;
		if( id > 0x7ff )
		{
			Filter.acr.normal_id = id >> 18;
			Filter.acr.ext_id = id & 0x3ffff;
		}
		else
			Filter.acr.normal_id = id;

		CAN_ReceiveQueueReConfig( pRxHandle, &Filter, buf_num );

		for( j = 0; j < 10; j++)
		{
			tx_packet.dlc = rand_ul()%9;
			tx_packet.rtr = 0;
			tx_packet.ide = 0;
			tx_packet.dataHigh = rand_ul();
			tx_packet.dataLow = rand_ul();
			tx_packet.id = Filter.acr.l >> 3;
			if( 0 != j % 2)
				tx_packet.id++;

			if( tx_packet.id > 0x7ff )
				tx_packet.ide = 1;
			CAN_Send(pTxHandle, &tx_packet, buf_num, CAN_SEND_SST);

			rx_packet.dlc = 0;
			rx_packet.rtr = 0;
			rx_packet.id = 0;
			rx_packet.dataHigh = rx_packet.dataLow = 0;
			ret = xQueueReceive( queue, &rx_packet, CAN_BASIC_RECEIVE_TIMEOUT );
			if( j%2 != 0 )
			{
				if( errQUEUE_EMPTY != ret )
				{
					DebugMsg( "buffer(%d) filter id test failed\r\n", buf_num );
					return false;
				}
			}
			else
			{
				if( false == can_data_check( &rx_packet, &tx_packet, 0, little_end ) )
				{
					DebugMsg( "buffer (%d) , test (%d) data check error:\r\n", buf_num, j );
					return false;
				}
			}
		}
		DebugMsg( "test(%d) success.\r\n", i );
	}
	return true;
}

int
canbus_basic_filter_data_test( CAN_HANDLE*  pRxHandle,
			xQueueHandle queue,
			CAN_HANDLE*  pTxHandle,
			int buf_num, int little_end )
{
	CAN_MSGOBJECT rx_packet, tx_packet;
	CAN_FILTEROBJECT Filter;
	int ret = 0;
	int i, j;

	DebugMsg( "start filter data test >>>>>>>>\r\n" );
	Filter.amr.l = 0xffffffff;
	Filter.acr.l = 0;
	Filter.amcr_d.mask = 0;

	for( i = 0; i < CAN_BASIC_FILTER_TEST_NUM; i++)
	{
		Filter.amcr_d.code = rand_ul()%0x10000;

		CAN_ReceiveQueueReConfig( pRxHandle, &Filter, buf_num );

		for( j = 0; j < 10; j++)
		{
			tx_packet.dlc = rand_ul()%9;
			if( tx_packet.dlc < 2 )
				tx_packet.dlc = 2;
			tx_packet.rtr = 0;
			tx_packet.ide = 0;
			tx_packet.id = rand_ul()%CAN_BUS_TEST_EXT_ID_MAX;
			if( tx_packet.id > CAN_BUS_TEST_NORMAL_ID_MAX )
				tx_packet.ide = 1;
			tx_packet.dataLow = rand_ul();
			if( 1 == little_end )
				tx_packet.dataHigh = ((Filter.amcr_d.code >> 8)&0xff) |
						((Filter.amcr_d.code<<8)&0xff00) | (rand_ul() << 16);
			else
				tx_packet.dataHigh = (Filter.amcr_d.code<<16) | (rand_ul() & 0x0000ffff);
			if( 0 != j % 2)
				tx_packet.dataHigh = ~tx_packet.dataHigh;
			CAN_Send(pTxHandle, &tx_packet, buf_num, CAN_SEND_SST);

			rx_packet.dlc = 0;
			rx_packet.rtr = 0;
			rx_packet.id = 0;
			rx_packet.dataHigh = rx_packet.dataLow = 0;
			ret = xQueueReceive( queue, &rx_packet, CAN_BASIC_RECEIVE_TIMEOUT );
			if( j%2 != 0 )
			{
				if( errQUEUE_EMPTY != ret )
				{
					DebugMsg( "buffer(%d) test (%d) filter data test failed\r\n", buf_num, j );
					return false;
				}
			}
			else
			{
				if( false == can_data_check( &rx_packet, &tx_packet, 0, little_end ) )
				{
					DebugMsg( "buffer (%d) , test (%d) data check error:\r\n", buf_num, j );
					return false;
				}
			}
		}
		DebugMsg( "test(%d) success.\r\n", i );
	}
	return true;
}

int
canbus_basic_filter_test( CAN_HANDLE*  pRxHandle,
			xQueueHandle queue,
			CAN_HANDLE*  pTxHandle,
			int buf_num, int little_end )
{
	DebugMsg( "start filter test\r\n");
	if( false == canbus_basic_filter_ide_test( pRxHandle, queue, pTxHandle, buf_num, little_end ))
	{
		DebugMsg( "filter ide failed\r\n");
		return false;
	}
	if( false == canbus_basic_filter_rtr_test( pRxHandle, queue, pTxHandle, buf_num, little_end ))
	{
		DebugMsg( "filter rtr failed\r\n");
		return false;
	}
	if( false == canbus_basic_filter_id_test( pRxHandle, queue, pTxHandle, buf_num, little_end ))
	{
		DebugMsg( "filter id test failed\r\n");
		return false;
	}
	if( false == canbus_basic_filter_data_test( pRxHandle, queue, pTxHandle, buf_num, little_end ))
	{
		DebugMsg( "filter data test failed\r\n");
		return false;
	}
	return true;
}

int
canbus_basic_data_test( CAN_HANDLE*  pRxHandle,
			xQueueHandle queue,
			CAN_HANDLE*  pTxHandle,
			int buf_num, int little_end )
{
	int i, j;
	CAN_MSGOBJECT rx_packet[32], tx_packet[32];
	CAN_FILTEROBJECT Filter;
	int ide, dlc;

	Filter.amr.l = 0xffffffff;
	Filter.acr.l = 0;
	Filter.amcr_d.mask = 0xffff;
	Filter.amcr_d.code = 0;

	CAN_ReceiveQueueReConfig( pRxHandle, &Filter, buf_num );

	DebugMsg( "start data test >>>>>>>\r\n");
	for( i = 0; i < CAN_BASIC_TEST_NUM; i++)
	{
		for( ide = 0; ide < 2; ide++)
		{
			for( dlc = 0; dlc < 9; dlc++ )
			{
				DebugMsg( "ide is  %d\r\n", ide );
				DebugMsg( "data length is  %d\r\n", dlc );
				if( buf_num < 32 - pRxHandle->CanMod3Instance.basic_can_rx_mb )
				{
					tx_packet[buf_num].ide = ide;
					tx_packet[buf_num].dlc = dlc;
					if(0 == tx_packet[buf_num].ide)
						tx_packet[buf_num].id = rand_ul()%CAN_BUS_TEST_NORMAL_ID_MAX;
					else
						tx_packet[buf_num].id = rand_ul()%CAN_BUS_TEST_EXT_ID_MAX;
					tx_packet[buf_num].dataHigh = rand_ul();
					tx_packet[buf_num].dataLow = rand_ul();
					tx_packet[buf_num].rtr = 0;
					CAN_Send(pTxHandle, &tx_packet[buf_num], buf_num, CAN_SEND_NORMAL);

					rx_packet[buf_num].dlc = 0;
					rx_packet[buf_num].rtr = 0;
					rx_packet[buf_num].id = 0;
					rx_packet[buf_num].dataHigh = rx_packet[buf_num].dataLow = 0;
					xQueueReceive( queue, &rx_packet[buf_num], CAN_BASIC_RECEIVE_TIMEOUT );
					if( false == can_data_check( &rx_packet[buf_num], &tx_packet[buf_num], 0, little_end ) )
					{
						DebugMsg( "buffer (%d) , test (%d) data check error:\r\n", buf_num, i );
						return false;
					}
				}
				else
				{
					CAN_Stop( pTxHandle );
					for( j = 0; j < pRxHandle->CanMod3Instance.basic_can_rx_mb; j++ )
					{
						if(0 == ide)
							tx_packet[j].id = rand_ul()%CAN_BUS_TEST_NORMAL_ID_MAX;
						else
							tx_packet[j].id = rand_ul()%CAN_BUS_TEST_EXT_ID_MAX;
						tx_packet[j].ide = ide;
						//tx_packet[j].id = id++;
						tx_packet[j].dlc = dlc;
						tx_packet[j].dataHigh = rand_ul();
						tx_packet[j].dataLow = rand_ul();
						tx_packet[j].rtr = 0;
						CAN_Send(pTxHandle, &tx_packet[j], buf_num, CAN_SEND_NORMAL);
						//DebugMsg( "send data %d\r\n", j );
					}
					CAN_Start( pTxHandle, CANOP_MODE_NORMAL );
					if( CAN_PORT0 == pRxHandle->ucCanPortNum)
					{
						NVIC_DisableIRQ(INT_CBUS0_IRQn);
						vTaskDelay(5);
						NVIC_EnableIRQ(INT_CBUS0_IRQn);
					}
					else
					{
						NVIC_DisableIRQ(INT_CBUS1_IRQn);
						vTaskDelay(5);
						NVIC_EnableIRQ(INT_CBUS1_IRQn);
					}

					for( j = 0; j < pRxHandle->CanMod3Instance.basic_can_rx_mb; j++ )
					{
						rx_packet[j].dlc = 0;
						rx_packet[j].rtr = 0;
						rx_packet[j].id = 0;
						rx_packet[j].dataHigh = rx_packet[j].dataLow = 0;
						xQueueReceive( queue, &rx_packet[j], CAN_BASIC_RECEIVE_TIMEOUT );
						//DebugMsg( "receiver data %d\r\n", j );
					}
					for( j = 0; j < pRxHandle->CanMod3Instance.basic_can_rx_mb; j++ )
					{
						if( false == can_data_check( &rx_packet[j], &tx_packet[j], 0, little_end ) )
						{
							DebugMsg( "buffer (%d) , test (%d) data check error.\r\n", buf_num, j );
							return false;
						}
					}
				}
			}
		}
		DebugMsg( "test(%d) success.\r\n", i );
	}
	return true;
}
