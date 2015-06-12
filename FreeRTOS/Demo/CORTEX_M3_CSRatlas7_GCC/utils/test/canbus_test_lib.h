/******************************************************************************
 * canbus_test_lib.h - Header for CANBUS Test Library
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef CAN_BUS_TEST_LIB_H
#define CAN_BUS_TEST_LIB_H

void receive_function( void* pvPort );
void canbus_test_init( int can0_clk, int can1_clk );

#endif
