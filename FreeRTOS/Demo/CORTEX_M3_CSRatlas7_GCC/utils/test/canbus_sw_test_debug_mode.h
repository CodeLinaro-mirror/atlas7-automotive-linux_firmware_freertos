/******************************************************************************
 * canbus_sw_test_debug_mode.h - Header for Software team (core validation)
			CANBUS test
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef CAN_BUS_SW_DEBUG_MODE_TEST_H
#define CAN_BUS_SW_DEBUG_MODE_TEST_H

bool canbus_debug_mode_test_start( int can0_clk, int can1_clk );
void canbus_debug_mode_test_stop( void );

#endif
