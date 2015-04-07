/******************************************************************************
 * canbus_sw_test_debug_mode.h - Header for Software team (core validation)
			CANBUS test
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef CAN_BUS_SW_DEBUG_MODE_TEST_H
#define CAN_BUS_SW_DEBUG_MODE_TEST_H

bool canbus_debug_mode_test_init(int can0_clk, int can1_clk);
void can_debug_mode(int port_num, int mode);
int can_debug_send_msg( int port, PCAN_MSGOBJECT pMsg, int buf);

#endif
