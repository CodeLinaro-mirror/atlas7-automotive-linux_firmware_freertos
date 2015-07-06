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

void vCanbusInterfaceArbStart( UINT32 uxCycle, UINT32 uxExtId );
void vCanbusInterfaceRobusStart( UINT32 uxPort, UINT32 uxCycle );
void vCanbusInterfaceRetransStart( UINT32 uxPort );
void vCanbusInterfaceTestEnd( UINT32 uxIndex, UINT32 uxPort );
void vCanbusInterfaceTestStart( void );
void vCanbusInterfaceTestStop( void );

#endif
