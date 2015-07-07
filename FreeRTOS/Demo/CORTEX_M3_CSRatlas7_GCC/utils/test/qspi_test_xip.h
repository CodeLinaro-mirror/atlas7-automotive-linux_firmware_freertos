/******************************************************************************
 * qspi_test_xip.h - Header for QSPI XIP test
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/

#ifndef __QSPI_TEST_XIP_H__
#define __QSPI_TEST_XIP_H__

#define QSPI_EXIT_FAIL	    0x01

struct qspi_test {
	char *name;
	int (*fp) ();
};


/* Function declaration. */
void vQspiXipTestStart( void *pvParameters );
#endif /* __QSPI_MEM_LIB_H__ */
