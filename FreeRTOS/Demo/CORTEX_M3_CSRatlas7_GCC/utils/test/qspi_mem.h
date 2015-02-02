/******************************************************************************
 * qspi_mem.h - Header for QSPI memory test
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/

#ifndef __QSPI_MEM_H__
#define __QSPI_MEM_H__

#define PROGRESSLEN 4
#define PROGRESSOFTEN 2500
#define ONE 0x00000001L

#define EXIT_FAIL_NONSTARTER    0x01
#define EXIT_FAIL_ADDRESSLINES  0x02
#define EXIT_FAIL_OTHERTEST     0x04

#define BOOT_TEST_M3_READY  0x55AA66BB
#define BOOT_TEST_A7_READY  0x44CC77DD

#define FLAG_DATA 0x55
#define RAND_DATA 0xAA

#define ARMM3_XIP_LEN (ARMM3_XIP_CODE_END + 2 - ARMM3_XIP_BASE)


#define ARMM3_SRAM_LEN (ARMM3_SRAM_ENDADDR - ARMM3_SRAM_BASEADDR)
#define ARMM3_RETAIN_LEN (ARMM3_RETAIN_SRAM_CODE_END + 2 - ARMM3_RETAIN_SRAM_BASE)
#define ARMM3_DRAM_LEN (ARMM3_DRAM_CODE_END + 2 - ARMM3_DRAM_BASE)

#define ARMM3_SDR_BASEADDR	0x44000000  /* A7 SPRAM */
#define ARMM3_SDR_ENDADDR	0x44030000
#define ARMM3_SDR_LEN		(ARMM3_SDR_ENDADDR - ARMM3_SDR_BASEADDR)

#define RANDOM_MAX 0x7FFFFFFF

#define rand32() ((unsigned int) my_rand() | ( (unsigned int) my_rand() << 16))

#define rand_ul() rand32()
#define UL_ONEBITS 0xffffffff
#define UL_LEN 32
#define CHECKERBOARD1 0x55555555
#define CHECKERBOARD2 0xaaaaaaaa
#define UL_BYTE(x) ((x | x << 8 | x << 16 | x << 24))

extern int _m3_image_dram_end;
extern int _m3_image_dram_start;

struct test {
	char *name;
	int (*fp) ();
};

#if 0
union {
	unsigned char bytes[UL_LEN / 8];
	ul val;
} mword8;

union {
	unsigned short u16s[UL_LEN / 16];
	ul val;
} mword16;
#endif

/* Function declaration. */

int qspi_test_stuck_address(unsigned long volatile *bufa, size_t count, size_t xip_base);
int qspi_test_random_value(unsigned long volatile *bufa,
		      unsigned long volatile *bufb, size_t count, size_t xip_base);

#endif /* __QSPI_MEM_H__ */
