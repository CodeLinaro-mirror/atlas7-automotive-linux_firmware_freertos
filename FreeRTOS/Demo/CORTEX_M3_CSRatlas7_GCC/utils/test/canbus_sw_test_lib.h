/******************************************************************************
 * canbus_sw_test_lib.h - Header for Software team (core validation) CANBUS test
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef CAN_BUS_SW_LIB_TEST_H
#define CAN_BUS_SW_LIB_TEST_H
#include "canbus.h"

/* can basic test */
#define CAN_BASIC_TEST_NUM		10
#define CAN_BASIC_RECEIVE_TIMEOUT	10

#define CAN_BASIC_FILTER_TEST_NUM	10

/* can sst test */
#define CAN_SST_TEST_NUM		1000

/* can error detect test */
#define CAN_ERROR_DETECT_TEST_NUM	10
#define CAN_ERROR_TEST_TIMEOUT		10


#define CAN_ERROR_TEST_ARB_BUF_NUM	1
#define CAN_ERROR_TEST_SST_BUF_NUM	2
#define CAN_ERROR_TEST_OVER_LOAD_BUF_NUM	3

#define CAN_ERROR_TEST_REC_BUF_NUM	10


#define CAN_ID_FOR_OVER_LOAD		0x5


#define CAN_BUS_TEST_NORMAL_ID_MAX      0x800
#define CAN_BUS_TEST_EXT_ID_MAX         0x20000000


int canbus_basic_rtr_test( CAN_HANDLE*  pRxHandle,
			xQueueHandle queue,
			CAN_HANDLE*  pTxHandle,
			int buf_num );
int canbus_basic_filter_ide_test( CAN_HANDLE*  pRxHandle,
			xQueueHandle queue,
			CAN_HANDLE*  pTxHandle,
			int buf_num, int little_end );
int canbus_basic_filter_rtr_test( CAN_HANDLE*  pRxHandle,
			xQueueHandle queue,
			CAN_HANDLE*  pTxHandle,
			int buf_num, int little_end );
int canbus_basic_filter_id_test( CAN_HANDLE*  pRxHandle,
			xQueueHandle queue,
			CAN_HANDLE*  pTxHandle,
			int buf_num, int little_end );
int canbus_basic_filter_data_test( CAN_HANDLE*  pRxHandle,
			xQueueHandle queue,
			CAN_HANDLE*  pTxHandle,
			int buf_num, int little_end );
int canbus_basic_filter_test( CAN_HANDLE*  pRxHandle,
			xQueueHandle queue,
			CAN_HANDLE*  pTxHandle,
			int buf_num, int little_end );
int canbus_basic_data_test( CAN_HANDLE*  pRxHandle,
			xQueueHandle queue,
			CAN_HANDLE*  pTxHandle,
			int buf_num, int little_end );

#endif
