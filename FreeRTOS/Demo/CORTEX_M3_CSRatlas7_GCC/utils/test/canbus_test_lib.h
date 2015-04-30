/******************************************************************************
 * canbus_test_lib.h - Header for CANBUS Test Library
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef CAN_BUS_TEST_LIB_H
#define CAN_BUS_TEST_LIB_H

void canbus_test_sleep();
void canbus_work_mode( int port_num, int mode );
int canbus_send_msg( int port, PCAN_MSGOBJECT pMsg, int buf );
bool canbus_test_init( int can0_clk, int can1_clk, int rx_full_num, int tx_full_num );
void canbus_test_deinit();

#endif
