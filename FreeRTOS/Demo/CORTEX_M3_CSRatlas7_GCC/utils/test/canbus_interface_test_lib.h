/******************************************************************************
 * canbus_interface_test_lib.h - Header for CANBUS interface validation test
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef CAN_BUS_INTERFACE_TEST_LIB_H
#define CAN_BUS_INTERFACE_TEST_LIB_H

#define CAN_TASK_INDEX_ROBUS		1
#define CAN_TASK_INDEX_ROTRANS    	2
#define CAN_TASK_INDEX_ARB    		3


#define CAN_ROBUS_TEST_BUF_NUM		1
#define CAN_SEND_TEST_BUF_NUM		2
#define CAN_ARB_TEST_BUF_NUM		3
#define CAN_RETRANS_TEST_TX_BUF_NUM	4
#define CAN_RETRANS_TEST_RX_BUF_NUM	5

#define CAN_DEMO_BUF_NUM		10

#define CAN_ID_FOR_ROBUS_TEST		0x1
#define CAN_ID_FOR_ROTRANS_TEST		0x2

bool can_arb_start( int cycle, int ext_id);
void can_robus_start( int port, int cycle );
bool can_retrans_start( int port );
void can_test_end( int index, int port);
bool canbus_hf_test_start();
void canbus_hf_test_stop();

#endif
