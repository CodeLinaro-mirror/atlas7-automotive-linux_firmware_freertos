/******************************************************************************
 * canbus_sw_test_error_detect.h - Header for Software team (core validation)
			CANBUS test
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef CAN_BUS_SW_ERROR_DETECT_TEST_H
#define CAN_BUS_SW_ERROR_DETECT_TEST_H

bool canbus_sw_test_error_detect_arb_start(void);
bool canbus_sw_test_error_detect_sst_start(void);
bool canbus_sw_test_overload_detect_start(void);
bool canbus_sw_test_error_detect_start(void);
void canbus_sw_test_error_detect_stop(void);

#endif
