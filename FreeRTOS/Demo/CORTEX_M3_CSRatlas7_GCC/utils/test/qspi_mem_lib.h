/******************************************************************************
 * qspi_mem_lib.h - Header for QSPI memory test
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/

#ifndef __QSPI_MEM_LIB_H__
#define __QSPI_MEM_LIB_H__

#define QSPI_EXIT_FAIL	    0x01

struct test {
	char *name;
	int (*fp) ();
};


/* Function declaration. */

int qspi_test_stuck_address(unsigned long volatile *bufa, size_t count, size_t xip_base);
int qspi_test_random_value(unsigned long volatile *bufa,
		      unsigned long volatile *bufb, size_t count, size_t xip_base);

#endif /* __QSPI_MEM_LIB_H__ */
