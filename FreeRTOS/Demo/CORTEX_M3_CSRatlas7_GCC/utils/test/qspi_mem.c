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

/* Library include files. */
#include "ctypes.h"
#include "debug.h"
#include "soc_mem.h"

#include "qspi_mem.h"

#define M3_BANK0_ACT 0
#define M3_BANK1_ACT 4
#define M3_BANK2_ACT 8
#define M3_BANK3_ACT 12
#define M3_BANK0_HIB 2
#define M3_BANK1_HIB 6
#define M3_BANK2_HIB 10
#define M3_BANK3_HIB 14

#define BANK_SIZE		(1024 * 8)
#define BANK0_ADDR_BASE		L2_MEMORY_RETAIN
#define BANK1_ADDR_BASE		(BANK0_ADDR_BASE + BANK_SIZE)
#define BANK2_ADDR_BASE		(BANK1_ADDR_BASE + BANK_SIZE)
#define BANK3_ADDR_BASE		(BANK2_ADDR_BASE + BANK_SIZE)


#if 1

struct test tests[] = {
	{"Random Value", qspi_test_random_value},
	//{"Sequential Increment", test_seqinc_comparison},
	//{"Solid Bits", test_solidbits_comparison},
//	{"Block Sequential", test_blockseq_comparison},
//	{"Checkerboard", test_checkerboard_comparison},
//	{"Bit Spread", test_bitspread_comparison},
//	{"Bit Flip", test_bitflip_comparison},
//	{"Walking Ones", test_walkbits1_comparison},
//	{"Walking Zeroes", test_walkbits0_comparison},
#ifdef TEST_NARROW_WRITES
//	{"8-bit Writes", test_8bit_wide_random},
//	{"16-bit Writes", test_16bit_wide_random},
#endif
	{NULL, NULL}
};
#endif

static long my_do_rand(unsigned long *value)
{
	long quotient, remainder, t;
	quotient = *value / 127773L;
	remainder = *value % 127773L;
	t = 16807L * remainder - 2836L * quotient;
	if (t <= 0)
		t += 0x7FFFFFFFL;

	return ((*value = t) % ((unsigned long)32767 + 1));
}

static unsigned long next = 1;

int my_rand(void)
{
	return my_do_rand(&next);
}
#if 0
void my_srand(unsigned int seed)
{
	next = seed;
}
#endif
int Mtest(int addr, int size, int xip_base, int ext_addr)
{
	ul i;
	int  bufsize, halflen, count;
	ulv *bufa, *bufb;
	int exit_code = 0;
	void volatile *buf, *aligned;
	int clk, mod, rd_op, wr_op;

	aligned = (void *)addr;
	bufsize = size;
	halflen = bufsize / 2;
	count = halflen / sizeof(ul);
	bufa = (ulv *) aligned;
	bufb = (ulv *) ((int) aligned + halflen);

	if (ext_addr == 0)
		qspi_leave_32addr();
	else
		qspi_enter_32addr();

	qspi_set_xip_base(xip_base);

	for (clk = 0; clk < 16; clk++) {
		for (mod = 0; mod < 2; mod++) {
			for (rd_op = 0; rd_op < 5; rd_op++) {
				for (wr_op = 0; wr_op < 4; wr_op++) {
					qspi_set_clock(clk);
					qspi_set_mode(mod);
					qspi_set_work_mode(rd_op, wr_op, ext_addr);
					printf("count is 0x%x\r\n", count);
					printf("%s: ", "Stuck Address");
					//qspi_erase_flash(0, size);
					if (!qspi_test_stuck_address(aligned, bufsize / sizeof(ul), xip_base))
						printf("ok\r\n");
					else
						exit_code |= EXIT_FAIL_ADDRESSLINES;

					for (i = 0;; i++) {
						if (!tests[i].name)
							break;
						/* If using a custom testmask, only run this test if the
						   bit corresponding to this test was set by the user.
						 */
						if (!tests[i].fp(bufa, bufb, count, xip_base))
							printf("=======%s: OK======\r\n", tests[i].name);
						else
							exit_code |= EXIT_FAIL_OTHERTEST;
					}
				}
			}
		}
	}
	return exit_code;
}


void qspi_mem_test(void)
{
	int i, r;
	unsigned char tmp;
	unsigned char *addr;
	unsigned long value;

	/* RETAIN_SRAM */
	DebugMsg("begin Retain mem test!\r\n");
	DebugMsg("24 bit address test\r\n");
	Mtest(L2_MEMORY_QSPI, 0x1000000, 0, 0);
	DebugMsg("32 bit address test\r\n");
	Mtest(L2_MEMORY_QSPI, 0x2000000, 0, 1);
	DebugMsg("24 bit address xip base test\r\n");
	Mtest(L2_MEMORY_QSPI, 0x1000000, 0x1000000, 0);
	DebugMsg("32 bit address xip base test\r\n");
	Mtest(L2_MEMORY_QSPI, 0x1000000, 0x1000000, 1);
	//Mtest(L2_MEMORY_QSPI, ARMM3_XIP_LEN);
	DebugMsg("Retain linux mem-test passed!\r\n");
}
