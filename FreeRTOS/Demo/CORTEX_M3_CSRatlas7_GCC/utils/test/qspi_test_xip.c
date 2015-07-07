/******************************************************************************
 * qspi_test_xip.c - Library for QSPI XIP test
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
#include "misclib.h"
#include "soc_mem.h"
#include "qspi.h"

#include "qspi_test_xip.h"

/* Function definitions. */

static int compare_regions_by_dword(ulv *bufa, ulv *bufb, size_t count)
{
	int r = 0;
	size_t i;
	ulv *p1 = bufa;
	ulv *p2 = bufb;

	for (i = 0; i < count; i++, p1++, p2++) {
		if (*p1 != *p2) {
			printf("dowrd FAILURE: addrss, 0x%08x, 0x%08x;value, 0x%x != 0x%x\r\n",
						(UINT32)p1, (UINT32)p2, (UINT32)( *p1 ), (UINT32)( *p2 ) );
			r = -1;
		}
	}
	return r;
}

static int compare_regions_by_word(ulv *bufa, ulv *bufb, size_t count)
{
	int r = 0;
	int i;
	u16v *p1 = (u16v*)bufa;
	u16v *p2 = (u16v*)bufb;

	for (i = 0; i < count * 2; i++) {
		if (*p1 != *p2) {
			printf( "Word FAILURE: addrss, 0x%08x, 0x%08x;value, 0x%x != 0x%x\r\n", (UINT32)p1, (UINT32)p2, *p1, *p2 );
			r = -1;
		}
		p1 += 1;
		p2 += 1;
	}
	return r;
}

static int compare_regions_by_byte(ulv *bufa, ulv *bufb, size_t count)
{
	int r = 0;
	int i;
	u8v *p1 = (u8v*)bufa;
	u8v *p2 = (u8v*)bufb;

	for (i = 0; i < count * 4; i++) {
		if (*p1 != *p2) {
			printf( "Byte FAILURE: addrss, 0x%08x, 0x%08x;value, 0x%x != 0x%x\r\n", (UINT32)p1, (UINT32)p2, *p1, *p2 );
			/* printf("Skipping to next test..."); */
			r = -1;
		}
		p1 += 1;
		p2 += 1;
	}
	return r;
}

static int random_compare_regions_by_dword(ulv *bufa, ulv *bufb, size_t count)
{
	int r = 0;
	int i, j;
	ulv *p1 = bufa;
	ulv *p2 = bufb;

	j = 0;
	do {
		i = rand_ul() % count;
		p1 = bufa + i;
		p2 = bufb + i;
		if (*p1 != *p2) {
			printf("Radom Dowrd FAILURE: addrss, 0x%08x, 0x%08x;value, 0x%x != 0x%x\r\n", (UINT32)p1, (UINT32)p2, (UINT32)( *p1 ), (UINT32)( *p2 ) );
			r = -1;
		}
	}while(j++ < count);
	return r;
}

static int random_compare_regions_by_word(ulv *bufa, ulv *bufb, size_t count)
{
	int r = 0;
	size_t i, j;
	u16v *p1 = (u16v*)bufa;
	u16v *p2 = (u16v*)bufb;

	j = 0;
	do {
		i = rand_ul();
		i = i % (count * 2);
		p1 = (u16v*)bufa + i;
		p2 = (u16v*)bufb + i;
		if (*p1 != *p2) {
			printf("Random word FAILURE: addrss, 0x%08x, 0x%08x;value, 0x%x != 0x%x\r\n", (UINT32)p1, (UINT32)p2, *p1, *p2);
			r = -1;
		}
	}while(j++ < count * 2);
	return r;
}

static int random_compare_regions_by_byte(ulv *bufa, ulv *bufb, size_t count)
{
	int r = 0;
	size_t i, j;
	u8v *p1 = (u8v*)bufa;
	u8v *p2 = (u8v*)bufb;

	j = 0;
	do {
		i = rand_ul();
		i = i % (count * 4);
		p1 = (u8v*)bufa + i;
		p2 = (u8v*)bufb + i;
		if (*p1 != *p2) {
			printf("Random Byte FAILURE: addrss, 0x%08x, 0x%08x;value, 0x%x != 0x%x\r\n", (UINT32)p1, (UINT32)p2, *p1, *p2);
			r = -1;
		}
	}while(j++ < count * 4);
	return r;
}

static int qspi_compare_regions(ulv *bufa, ulv *bufb, size_t count)
{
	if (compare_regions_by_dword(bufa, bufb, count))
		return -1;
	printf("dword test success.\n");
	if (compare_regions_by_word(bufa, bufb, count))
		return -1;
	printf("word test success.\n");
	if (compare_regions_by_byte(bufa, bufb, count))
		return -1;
	printf("byte test success.\n");
	if (random_compare_regions_by_dword(bufa, bufb, count))
		return -1;
	printf("random dword test success.\n");
	if (random_compare_regions_by_word(bufa, bufb, count))
		return -1;
	printf("random word test success.\n");
	if (random_compare_regions_by_byte(bufa, bufb, count))
		return -1;
	printf("random byte test success.\n");
	return 0;

}

int qspi_test_stuck_address(ulv *bufa, size_t count, size_t xip_base)
{
	ulv *p1 = bufa;
	unsigned int j;
	size_t i;
	ul data;
	ul off = (ul)bufa - L2_MEMORY_QSPI + xip_base;

	for (j = 0; j < 2; j++) {
		off = (ul)bufa - L2_MEMORY_QSPI + xip_base;
		p1 = (ulv *) (bufa);
		vQspiSwitchHost();
		vQspiEraseFlash(off,count*4);
		for (i = 0; i < count; i++) {
			data = ((j + i) % 2) == 0 ? (ul) p1 : ~((ul) p1);
			vQspiIoWrite(off, (const u32 *)&data, 4);
			off += 4;
			p1++;
		}

		vQspiSwitchXotf();
		p1 = (ulv *) (bufa);
		for (i = 0; i < count; i++, p1++) {
			if (*p1 != (((j + i) % 2) == 0 ?
				(ul) p1 : ~((ul) p1))) {
				printf("xip address(0x%08x) data(0x%x) -- (0x%x).\n", (UINT32)p1, (UINT32)( *p1 ),
					((j + i) % 2) == 0 ? (UINT32)p1 : ~((UINT32)p1));
				printf("FAILURE: possible bad address line at physical address 0x%08x.\n", (UINT32)p1);
				return -1;
			}
		}
	}
	return 0;
}

int qspi_test_random_value(ulv *bufa, ulv *bufb, size_t count, size_t xip_base)
{
	ul offa = (ul)bufa - L2_MEMORY_QSPI + xip_base;
	ul offb = (ul)bufb - L2_MEMORY_QSPI + xip_base;
	size_t i;
	ul data;

	vQspiSwitchHost();
	vQspiEraseFlash(offa,count*4);
	vQspiEraseFlash(offb,count*4);
	for (i = 0; i < count; i++) {
		data = rand_ul();
		vQspiIoWrite(offa, (const u32 *)&data, 4);
		vQspiIoWrite(offb, (const u32 *)&data, 4);
		offa += 4;
		offb += 4;
	}
	vQspiSwitchXotf();
	if (0 != qspi_compare_regions(bufa, bufb, count))
		return -1;
	return 0;
}

#if 0
int qspi_test_seqinc_comparison(ulv *bufa, ulv *bufb, size_t count)
{
	ul offa = (ul)bufa - L2_MEMORY_QSPI;
	ul offb = (ul)bufb - L2_MEMORY_QSPI;
	size_t i;
	ul q = rand_ul();
	ul data;

	vQspiSwitchHost();
	vQspiEraseFlash(offa,count*4);
	vQspiEraseFlash(offb,count*4);
	for (i = 0; i < count; i++) {

		data = i + q;
		vQspiIoWrite(offa, (const u32 *)&data, 4);
		vQspiIoWrite(offb, (const u32 *)&data, 4);
	}
	vQspiSwitchXotf();
	if (0 != qspi_compare_regions(bufa, bufb, count))
		return -1;
	return 0;
}

int qspi_test_solidbits_comparison(ulv *bufa, ulv *bufb, size_t count)
{
	ul offa = (ul)bufa - L2_MEMORY_QSPI;
	ul offb = (ul)bufb - L2_MEMORY_QSPI;
	unsigned int j;
	ul q;
	size_t i;
	ul data;

	for (j = 0; j < 64; j++) {
		q = (j % 2) == 0 ? UL_ONEBITS : 0;
		vQspiSwitchHost();
		vQspiEraseFlash(offa,count*4);
		vQspiEraseFlash(offb,count*4);
		for (i = 0; i < count; i++) {
			data = (i % 2) == 0 ? q : ~q;
			vQspiIoWrite(offa, (const u32 *)&data, 4);
			vQspiIoWrite(offb, (const u32 *)&data, 4);
		}
		vQspiSwitchXotf();
		printf("testing %d success\n", j);

		if (0 != qspi_compare_regions(bufa, bufb, count))
			return -1;
	}
	return 0;
}

int qspi_test_checkerboard_comparison(ulv *bufa, ulv *bufb, size_t count)
{
	ul offa = (ul)bufa - L2_MEMORY_QSPI;
	ul offb = (ul)bufb - L2_MEMORY_QSPI;
	unsigned int j;
	ul q;
	size_t i;
	ul data;

	for (j = 0; j < 64; j++) {
		q = (j % 2) == 0 ? CHECKERBOARD1 : CHECKERBOARD2;
		vQspiSwitchHost();
		vQspiEraseFlash(offa,count*4);
		vQspiEraseFlash(offb,count*4);
		for (i = 0; i < count; i++) {
			data = (i % 2) == 0 ? q : ~q;
			vQspiIoWrite(offa, (const u32 *)&data, 4);
			vQspiIoWrite(offb, (const u32 *)&data, 4);
		}
		vQspiSwitchXotf();
		if (0 != qspi_compare_regions(bufa, bufb, count))
			return -1;
	}
	return 0;
}

int qspi_test_blockseq_comparison(ulv *bufa, ulv *bufb, size_t count)
{
	ul offa = (ul)bufa - L2_MEMORY_QSPI;
	ul offb = (ul)bufb - L2_MEMORY_QSPI;
	unsigned int j;
	size_t i;
	ul data;

	for (j = 0; j < 256; j++) {
		vQspiSwitchHost();
		vQspiEraseFlash(offa,count*4);
		vQspiEraseFlash(offb,count*4);
		for (i = 0; i < count; i++) {
			data = (ul) UL_BYTE(j);
			vQspiIoWrite(offa, (const u32 *)&data, 4);
			vQspiIoWrite(offb, (const u32 *)&data, 4);
		}
		vQspiSwitchXotf();
		if (0 != qspi_compare_regions(bufa, bufb, count))
			return -1;
	}
	return 0;
}

int qspi_test_walkbits0_comparison(ulv *bufa, ulv *bufb, size_t count)
{
	ul offa = (ul)bufa - L2_MEMORY_QSPI;
	ul offb = (ul)bufb - L2_MEMORY_QSPI;
	unsigned int j;
	size_t i;
	ul data;

	for (j = 0; j < UL_LEN * 2; j++) {
		vQspiSwitchHost();
		vQspiEraseFlash(offa,count*4);
		vQspiEraseFlash(offb,count*4);
		for (i = 0; i < count; i++) {
			if (j < UL_LEN)	{/* Walk it up. */
				data = ONE << j;
			} else {	/* Walk it back down. */
				data = ONE << (UL_LEN * 2 - j - 1);
			}
			vQspiIoWrite(offa, (const u32 *)&data, 4);
			vQspiIoWrite(offb, (const u32 *)&data, 4);
		}
		vQspiSwitchXotf();
		if (0 != qspi_compare_regions(bufa, bufb, count))
			return -1;
	}
	return 0;
}

int qspi_test_walkbits1_comparison(ulv *bufa, ulv *bufb, size_t count)
{
	ul offa = (ul)bufa - L2_MEMORY_QSPI;
	ul offb = (ul)bufb - L2_MEMORY_QSPI;
	unsigned int j;
	size_t i;
	ul data;

	for (j = 0; j < UL_LEN * 2; j++) {
		vQspiSwitchHost();
		vQspiEraseFlash(offa,count*4);
		vQspiEraseFlash(offb,count*4);
		for (i = 0; i < count; i++) {
			if (j < UL_LEN) {	/* Walk it up. */
				data = UL_ONEBITS ^ (ONE << j);
			} else	/* Walk it back down. */
				data = UL_ONEBITS ^
					(ONE << (UL_LEN * 2 - j - 1));

			vQspiIoWrite(offa, (const u32 *)&data, 4);
			vQspiIoWrite(offb, (const u32 *)&data, 4);
		}
		vQspiSwitchXotf();
		if (0 != qspi_compare_regions(bufa, bufb, count))
			return -1;
	}
	return 0;
}

int qspi_test_bitspread_comparison(ulv *bufa, ulv *bufb, size_t count)
{
	ul offa = (ul)bufa - L2_MEMORY_QSPI;
	ul offb = (ul)bufb - L2_MEMORY_QSPI;
	unsigned int j;
	size_t i;
	ul data;

	for (j = 0; j < UL_LEN * 2; j++) {
		vQspiSwitchHost();
		vQspiEraseFlash(offa,count*4);
		vQspiEraseFlash(offb,count*4);
		for (i = 0; i < count; i++) {
			if (j < UL_LEN) {	/* Walk it up. */
				data = (i % 2 == 0)
				    ? (ONE << j) | (ONE << (j + 2))
				    : UL_ONEBITS ^ ((ONE << j)
						    | (ONE << (j + 2)));
			} else {	/* Walk it back down. */
				data = (i % 2 == 0)
				    ? (ONE << (UL_LEN * 2 - 1 - j)) | (ONE <<
								       (UL_LEN *
									2 + 1 -
									j))
				    : UL_ONEBITS ^ (ONE << (UL_LEN * 2 - 1 - j)
						    | (ONE <<
						       (UL_LEN * 2 + 1 - j)));
			}
			vQspiIoWrite(offa, (const u32 *)&data, 4);
			vQspiIoWrite(offb, (const u32 *)&data, 4);
		}
		vQspiSwitchXotf();
		if (0 != qspi_compare_regions(bufa, bufb, count))
			return -1;
	}
	return 0;
}

int qspi_test_bitflip_comparison(ulv *bufa, ulv *bufb, size_t count)
{
	ul offa = (ul)bufa - L2_MEMORY_QSPI;
	ul offb = (ul)bufb - L2_MEMORY_QSPI;
	unsigned int j, k;
	ul q;
	size_t i;
	ul data;

	for (k = 0; k < UL_LEN; k++) {
		q = ONE << k;
		for (j = 0; j < 8; j++) {
			q = ~q;
			vQspiSwitchHost();
			vQspiEraseFlash(offa,count*4);
			vQspiEraseFlash(offb,count*4);
			for (i = 0; i < count; i++) {
				data = (i % 2) == 0 ? q : ~q;
				vQspiIoWrite(offa, (const u32 *)&data, 4);
				vQspiIoWrite(offb, (const u32 *)&data, 4);
			}
			vQspiSwitchXotf();
			if (0 != qspi_compare_regions(bufa, bufb, count))
				return -1;
		}
		printf("testing %d success\n", j);
	}
	return 0;
}
#endif

struct qspi_test tests[] = {
	{"Random Value", qspi_test_random_value},
	{NULL, NULL}
};

static int qspi_xip_mem(int addr, int size, int xip_base, int ext_addr)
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

	vQspiSwitchHost();
	if (ext_addr == 0)
		vQspiLeave32addr();
	else
		vQspiEnter32addr();

	vQspiSetXipBase(xip_base);

	for (clk = 0; clk < 16; clk++) {
		for (mod = 0; mod < 2; mod++) {
			for (rd_op = 0; rd_op < 5; rd_op++) {
				wr_op = 3;
				printf("clock div is 0x%x\r\n", clk);
				vQspiSwitchHost();
				vQspiSetDummy(4, 6);
				vQspiSetClock( clk );
				if( 0 == clk )
					vQspiSetRxDelay(1);
				else if( 7 < clk )
					vQspiSetRxDelay(7);
				else
					vQspiSetRxDelay(clk);
				printf("spi mode is 0x%x\r\n", mod);
				vQspiSetMode(mod);
				if(wr_op == 1)
					wr_op = 3;
				printf("read op is (0x%x), write op is (0x%x)\r\n", rd_op, wr_op);
				vQspiSetWorkMode(rd_op, wr_op, ext_addr);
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
void qspi_xip_test(void *pvParameters)
{
	int result = 0;

	vQspiInit();
	/* RETAIN_SRAM */
	DebugMsg("begin Retain mem test!\r\n");
	DebugMsg("24 bit address test\r\n");
	if(QSPI_EXIT_FAIL == qspi_xip_mem(L2_MEMORY_QSPI, QSPI_TEST_SIZE, 0, 0))
	{
		result |= QSPI_EXIT_FAIL;
		DebugMsg("24 bit address test failed.\r\n");
	}

	DebugMsg("32 bit address test\r\n");
	if(QSPI_EXIT_FAIL == qspi_xip_mem(L2_MEMORY_QSPI, 2*QSPI_TEST_SIZE, 0, 1))
	{
		result |= QSPI_EXIT_FAIL;
		DebugMsg("32 bit address test failed.\r\n");
	}

	DebugMsg("24 bit address xip base test\r\n");
	if(QSPI_EXIT_FAIL == qspi_xip_mem(L2_MEMORY_QSPI, QSPI_TEST_SIZE, 0x1000000, 0))
	{
		result |= QSPI_EXIT_FAIL;
		DebugMsg("24 bit address xip base test failed.\r\n");
	}

	DebugMsg("32 bit address xip base test\r\n");
	if(QSPI_EXIT_FAIL == qspi_xip_mem(L2_MEMORY_QSPI, QSPI_TEST_SIZE, 0x1000000, 1))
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

