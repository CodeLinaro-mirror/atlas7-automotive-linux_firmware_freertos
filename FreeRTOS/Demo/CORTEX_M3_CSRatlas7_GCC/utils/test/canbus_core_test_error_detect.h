/******************************************************************************
 * canbus_core_test_error_detect.h - Header or CANBUS core validation test
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef CAN_BUS_CORE_ERROR_DETECT_TEST_H
#define CAN_BUS_CORE_ERROR_DETECT_TEST_H

bool canbus_core_test_error_detect_arb_start(void);
bool canbus_core_test_error_detect_sst_start(void);
bool canbus_core_test_overload_detect_start(void);
bool canbus_core_test_error_detect_start(void);
void canbus_core_test_error_detect_stop(void);

#endif
