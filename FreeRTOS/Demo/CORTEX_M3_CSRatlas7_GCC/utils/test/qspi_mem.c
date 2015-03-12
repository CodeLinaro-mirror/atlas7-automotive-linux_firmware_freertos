/******************************************************************************
 * qspi_mem.c - util for QSPI memory test
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
/* Scheduler include files. */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

/* FreeRTOS+CLI includes. */
#include "FreeRTOS-Plus-CLI/FreeRTOS_CLI.h"

/* Library include files. */
#include "ctypes.h"
#include "debug.h"
#include "soc_mem.h"
#include "qspi.h"

#include "qspi_mem_lib.h"

struct test tests[] = {
	{"Random Value", qspi_test_random_value},
	{NULL, NULL}
};

static int Mtest(int addr, int size, int xip_base, int ext_addr)
{
	ul i;
	int  bufsize, halflen, count;
	ulv *bufa, *bufb;
	int exit_code = 0;
	void volatile  *aligned;
	int clk, mod, rd_op, wr_op;

	aligned = (void *)addr;
	bufsize = size;
	halflen = bufsize / 2;
	count = halflen / sizeof(ul);
	bufa = (ulv *) aligned;
	bufb = (ulv *) ((int) aligned + halflen);

	qspi_switch_host();
	if (ext_addr == 0)
		qspi_leave_32addr();
	else
		qspi_enter_32addr();

	qspi_set_xip_base(xip_base);

	for (clk = 0; clk < 16; clk++) {
		for (mod = 0; mod < 2; mod++) {
			for (rd_op = 0; rd_op < 5; rd_op++) {
				wr_op = 3;
				printf("clock div is 0x%x\r\n", clk);
				qspi_switch_host();
				qspi_set_dummy(4, 6);
				qspi_set_clock(clk);
				if( 0 == clk )
					qspi_set_rx_delay(1);
				else if( 7 < clk )
					qspi_set_rx_delay(7);
				else
					qspi_set_rx_delay(clk);
				printf("spi mode is 0x%x\r\n", mod);
				qspi_set_mode(mod);
				if(wr_op == 1)
					wr_op = 3;
				printf("read op is (0x%x), write op is (0x%x)\r\n", rd_op, wr_op);
				qspi_set_work_mode(rd_op, wr_op, ext_addr);
				printf("count is 0x%x\r\n", count);
				printf("%s: ", "Stuck Address");
				if (!qspi_test_stuck_address(aligned, bufsize / sizeof(ul), xip_base))
					printf("ok\r\n");
				else
					exit_code |= QSPI_EXIT_FAIL;

				for (i = 0;; i++) {
					if (!tests[i].name)
						break;
					/* If using a custom testmask, only run this test if the
					   bit corresponding to this test was set by the user.
					 */
					if (!tests[i].fp(bufa, bufb, count, xip_base))
						printf("=======%s: OK======\r\n", tests[i].name);
					else
						exit_code |= QSPI_EXIT_FAIL;
				}
			}
		}
	}
	return exit_code;
}

#define QSPI_TEST_SIZE		0x1000
void qspi_mem_test(void *pvParameters)
{
	int result = 0;

	qspi_init();
	/* RETAIN_SRAM */
	DebugMsg("begin Retain mem test!\r\n");
	DebugMsg("24 bit address test\r\n");
	if(QSPI_EXIT_FAIL == Mtest(L2_MEMORY_QSPI, QSPI_TEST_SIZE, 0, 0))
	{
		result |= QSPI_EXIT_FAIL;
		DebugMsg("24 bit address test failed.\r\n");
	}

	DebugMsg("32 bit address test\r\n");
	if(QSPI_EXIT_FAIL == Mtest(L2_MEMORY_QSPI, 2*QSPI_TEST_SIZE, 0, 1))
	{
		result |= QSPI_EXIT_FAIL;
		DebugMsg("32 bit address test failed.\r\n");
	}

	DebugMsg("24 bit address xip base test\r\n");
	if(QSPI_EXIT_FAIL == Mtest(L2_MEMORY_QSPI, QSPI_TEST_SIZE, 0x1000000, 0))
	{
		result |= QSPI_EXIT_FAIL;
		DebugMsg("24 bit address xip base test failed.\r\n");
	}

	DebugMsg("32 bit address xip base test\r\n");
	if(QSPI_EXIT_FAIL == Mtest(L2_MEMORY_QSPI, QSPI_TEST_SIZE, 0x1000000, 1))
	{
		result |= QSPI_EXIT_FAIL;
		DebugMsg("32 bit address xip base test failed.\r\n");
	}

	if(QSPI_EXIT_FAIL & result)
		DebugMsg("QSPI XIP test failed!\r\n");
	else
		DebugMsg("QSPI XIP test passed!\r\n");
	while(1);
}

static portBASE_TYPE prvQspiXipTestCommand( char *pcWriteBuffer,
		size_t xWriteBufferLen, const char *pcCommandString )
{
	xTaskCreate( qspi_mem_test, 0, configMINIMAL_STACK_SIZE + 100,
		NULL, tskIDLE_PRIORITY + 1 , NULL );
	return 0;
}

CLI_Command_Definition_t xQspiXipTestParameter =
{
	"qspi_xip",
	"\r\nqspi_xip\r\n",
	prvQspiXipTestCommand,
	-1
};
const CLI_Command_Definition_t *P_QSPI_XIPTest_CLI_Parameter = &xQspiXipTestParameter;
