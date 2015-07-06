/******************************************************************************
 * canbus_test_lib.h - Header for CANBUS Test Library
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef CAN_BUS_TEST_LIB_H
#define CAN_BUS_TEST_LIB_H

enum {
	eCanTestStop = 0,
	eCanTestStart
};

enum {
	CAN_CLK_125k = 0,
	CAN_CLK_1M,
};


void vCanbusTriggerRearview( UINT8 ucEn );
void vCanbusReceiveFunction( void* pvPort );
void vCanbusTestInit( UINT32 uxCan0Clk, UINT32 uxCan1Clk );

#endif
