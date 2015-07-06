/******************************************************************************
 * canbus_core_test_error_detect.h - Header or CANBUS core validation test
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef CAN_BUS_CORE_ERROR_DETECT_TEST_H
#define CAN_BUS_CORE_ERROR_DETECT_TEST_H

void vCanbusCoreTestErrorDetectArbStart( void );
void vCanbusCoreTestErrordetectSstStart( void );
void vCanbusCoreTestOverloadDetectStart( void );
void vCanbusCoreTestErrorDetectStart( void );
void vCanbusCoreTestErrorDetectStop( void );

#endif
