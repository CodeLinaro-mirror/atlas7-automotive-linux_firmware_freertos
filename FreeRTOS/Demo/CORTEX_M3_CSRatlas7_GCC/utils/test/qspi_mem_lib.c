/******************************************************************************
 * qspi_mem_lib.c - Library for QSPI memory test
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

#include "qspi_mem.h"

/* Function definitions. */

int compare_regions_by_dword(ulv *bufa, ulv *bufb, size_t count)
{
	int r = 0;
	size_t i;
	ulv *p1 = bufa;
	ulv *p2 = bufb;
	off_t physaddr;

	for (i = 0; i < count; i++, p1++, p2++) {
		if (*p1 != *p2) {
			fprintf("dowrd FAILURE: addrss, 0x%x, 0x%x;value, 0x%x != 0x%x\r\n", p1, p2, *p1, *p2);
			r = -1;
		}
	}
	return r;
}

int compare_regions_by_byte(ulv *bufa, ulv *bufb, size_t count)
{
	int r = 0;
	int i;
	u8v *p1 = (u8v*)bufa;
	u8v *p2 = (u8v*)bufb;

	for (i = 0; i < count * 4; i++) {
		if (*p1 != *p2) {
			fprintf("Byte FAILURE: addrss, 0x%x, 0x%x;value, 0x%x != 0x%x\r\n", p1, p2, *p1, *p2);
			/* printf("Skipping to next test..."); */
			r = -1;
		}
		p1 += 1;
		p2 += 1;
	}
	return r;
}

int random_compare_regions_by_dword(ulv *bufa, ulv *bufb, size_t count)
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
			fprintf("Radom Dowrd FAILURE: addrss, 0x%x, 0x%x;value, 0x%x != 0x%x\r\n", p1, p2, *p1, *p2);
			r = -1;
		}
	}while(j++ < count * 4);
	return r;
}

int random_compare_regions_by_byte(ulv *bufa, ulv *bufb, size_t count)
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
		//fprintf("addrss, 0x%x, 0x%x\r\n", p1, p2);
		if (*p1 != *p2) {
			fprintf("Random Byte FAILURE: addrss, 0x%x, 0x%x;value, 0x%x != 0x%x\r\n", p1, p2, *p1, *p2);
			r = -1;
		}
	}while(j++ < count * 4);
	return r;
}

int qspi_test_stuck_address(ulv *bufa, size_t count, size_t xip_base)
{
	ulv *p1 = bufa;
	unsigned int j;
	size_t i;
	off_t physaddr;
	ul data;
	ul off = (ul)bufa - L2_MEMORY_QSPI + xip_base;

	for (j = 0; j < 2; j++) {
		off = (ul)bufa - L2_MEMORY_QSPI + xip_base;
		p1 = (ulv *) (bufa);
		qspi_switch_host();
		qspi_erase_flash(off,count*4);
		for (i = 0; i < count; i++) {
			data = ((j + i) % 2) == 0 ? (ul) p1 : ~((ul) p1);
			qspi_io_write(off, &data, 4);
			off += 4;
			p1++;
		}

		printf("testing %d\n", j);
		qspi_switch_xotf();
		p1 = (ulv *) (bufa);
		for (i = 0; i < count; i++, p1++) {
			if (*p1 != (((j + i) % 2) == 0 ?
				(ul) p1 : ~((ul) p1))) {
				fprintf("FAILURE: possible bad address line at physical address 0x%x.\n", p1);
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
	ul j = 0;
	size_t i;
	ul data;

	qspi_switch_host();
	qspi_erase_flash(offa,count*4);
	qspi_erase_flash(offb,count*4);
	for (i = 0; i < count; i++) {
		data = rand_ul();
		qspi_io_write(offa, &data, 4);
		qspi_io_write(offb, &data, 4);
		offa += 4;
		offb += 4;
	}
	qspi_switch_xotf();
	if (compare_regions_by_dword(bufa, bufb, count))
		return -1;
	fprintf("dword test success.\n");
	if (compare_regions_by_byte(bufa, bufb, count))
		return -1;
	fprintf("byte test success.\n");
	if (random_compare_regions_by_dword(bufa, bufb, count))
		return -1;
	fprintf("random dword test success.\n");
	if (random_compare_regions_by_byte(bufa, bufb, count))
		return -1;
	fprintf("random byte test success.\n");
	return 0;
}

int qspi_test_seqinc_comparison(ulv *bufa, ulv *bufb, size_t count)
{
	ul offa = (ul)bufa - L2_MEMORY_QSPI;
	ul offb = (ul)bufb - L2_MEMORY_QSPI;
	size_t i;
	ul q = rand_ul();
	ul data;

	qspi_switch_host();
	qspi_erase_flash(offa,count*4);
	qspi_erase_flash(offb,count*4);
	for (i = 0; i < count; i++) {

		data = i + q;
		qspi_io_write(offa, &data, 4);
		qspi_io_write(offb, &data, 4);
	}
	qspi_switch_xotf();
	if (compare_regions_by_dword(bufa, bufb, count))
		return -1;
	fprintf("dword test success.\n");
	if (compare_regions_by_byte(bufa, bufb, count))
		return -1;
	fprintf("byte test success.\n");
	if (random_compare_regions_by_dword(bufa, bufb, count))
		return -1;
	fprintf("random dword test success.\n");
	if (random_compare_regions_by_byte(bufa, bufb, count))
		return -1;
	fprintf("random byte test success.\n");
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
		qspi_switch_host();
		qspi_erase_flash(offa,count*4);
		qspi_erase_flash(offb,count*4);
		for (i = 0; i < count; i++) {
			data = (i % 2) == 0 ? q : ~q;
			qspi_io_write(offa, &data, 4);
			qspi_io_write(offb, &data, 4);
		}
		qspi_switch_xotf();
		if (compare_regions_by_dword(bufa, bufb, count))
			return -1;
		if (compare_regions_by_byte(bufa, bufb, count))
			return -1;
		if (random_compare_regions_by_dword(bufa, bufb, count))
			return -1;
		if (random_compare_regions_by_byte(bufa, bufb, count))
			return -1;
		printf("testing %d success\n", j);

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
		qspi_switch_host();
		qspi_erase_flash(offa,count*4);
		qspi_erase_flash(offb,count*4);
		for (i = 0; i < count; i++) {
			data = (i % 2) == 0 ? q : ~q;
			qspi_io_write(offa, &data, 4);
			qspi_io_write(offb, &data, 4);
		}
		qspi_switch_xotf();
			return -1;
		if (compare_regions_by_byte(bufa, bufb, count))
			return -1;
		if (random_compare_regions_by_dword(bufa, bufb, count))
			return -1;
		if (random_compare_regions_by_byte(bufa, bufb, count))
			return -1;
		printf("testing %d success\n", j);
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
		qspi_switch_host();
		qspi_erase_flash(offa,count*4);
		qspi_erase_flash(offb,count*4);
		for (i = 0; i < count; i++) {
			data = (ul) UL_BYTE(j);
			qspi_io_write(offa, &data, 4);
			qspi_io_write(offb, &data, 4);
		}
		qspi_switch_xotf();
		if (compare_regions_by_dword(bufa, bufb, count))
			return -1;
		if (compare_regions_by_byte(bufa, bufb, count))
			return -1;
		if (random_compare_regions_by_dword(bufa, bufb, count))
			return -1;
		if (random_compare_regions_by_byte(bufa, bufb, count))
			return -1;
		printf("testing %d success\n", j);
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
		qspi_switch_host();
		qspi_erase_flash(offa,count*4);
		qspi_erase_flash(offb,count*4);
		for (i = 0; i < count; i++) {
			if (j < UL_LEN)	{/* Walk it up. */
				data = ONE << j;
			} else {	/* Walk it back down. */
				data = ONE << (UL_LEN * 2 - j - 1);
			}
			qspi_io_write(offa, &data, 4);
			qspi_io_write(offb, &data, 4);
		}
		qspi_switch_xotf();
		if (compare_regions_by_dword(bufa, bufb, count))
			return -1;
		if (compare_regions_by_byte(bufa, bufb, count))
			return -1;
		if (random_compare_regions_by_dword(bufa, bufb, count))
			return -1;
		if (random_compare_regions_by_byte(bufa, bufb, count))
			return -1;
		printf("testing %d success\n", j);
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
		qspi_switch_host();
		qspi_erase_flash(offa,count*4);
		qspi_erase_flash(offb,count*4);
		for (i = 0; i < count; i++) {
			if (j < UL_LEN) {	/* Walk it up. */
				data = UL_ONEBITS ^ (ONE << j);
			} else	/* Walk it back down. */
				data = UL_ONEBITS ^
					(ONE << (UL_LEN * 2 - j - 1));

			qspi_io_write(offa, &data, 4);
			qspi_io_write(offb, &data, 4);
		}
		qspi_switch_xotf();
		if (compare_regions_by_dword(bufa, bufb, count))
			return -1;
		if (compare_regions_by_byte(bufa, bufb, count))
			return -1;
		if (random_compare_regions_by_dword(bufa, bufb, count))
			return -1;
		if (random_compare_regions_by_byte(bufa, bufb, count))
			return -1;
		printf("testing %d success\n", j);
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
		qspi_switch_host();
		qspi_erase_flash(offa,count*4);
		qspi_erase_flash(offb,count*4);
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
			qspi_io_write(offa, &data, 4);
			qspi_io_write(offb, &data, 4);
		}
		qspi_switch_xotf();
		if (compare_regions_by_dword(bufa, bufb, count))
			return -1;
		if (compare_regions_by_byte(bufa, bufb, count))
			return -1;
		if (random_compare_regions_by_dword(bufa, bufb, count))
			return -1;
		if (random_compare_regions_by_byte(bufa, bufb, count))
			return -1;
		printf("testing %d success\n", j);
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
			qspi_switch_host();
			qspi_erase_flash(offa,count*4);
			qspi_erase_flash(offb,count*4);
			for (i = 0; i < count; i++) {
				data = (i % 2) == 0 ? q : ~q;
				qspi_io_write(offa, &data, 4);
				qspi_io_write(offb, &data, 4);
			}
			qspi_switch_xotf();
			if (compare_regions_by_dword(bufa, bufb, count))
				return -1;
			if (compare_regions_by_byte(bufa, bufb, count))
				return -1;
			if (random_compare_regions_by_dword(bufa, bufb, count))
				return -1;
			if (random_compare_regions_by_byte(bufa, bufb, count))
				return -1;
			}
			printf("testing %d success\n", j);
	}
	return 0;
}
