/******************************************************************************
#
# CM3_CSRatlas7.lds - Linker script for applications using startup.S and libs
#
# Copyright (c) 2014 Cambridge Silicon Radio Limited, a CSR plc group company
#
# Software License Agreement
#
# THIS SOFTWARE IS PROVIDED "AS IS".  NO WARRANTIES, WHETHER EXPRESS, IMPLIED
# OR STATUTORY, INCLUDING, BUT NOT LIMITED TO, IMPLIED WARRANTIES OF
# MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE APPLY TO THIS SOFTWARE.
# CSR SHALL NOT, IN ANY CIRCUMSTANCES, BE LIABLE FOR SPECIAL, INCIDENTAL, OR
# CONSEQUENTIAL DAMAGES, FOR ANY REASON WHATSOEVER.
#
#
#*****************************************************************************/

MEMORY
{
	FLASH (rx) : ORIGIN = $FLASH_ADDR, LENGTH = 512K
	SPRAM (rwx) : ORIGIN = 0x17e00000, LENGTH = 32K
	RETAIN (rwx) : ORIGIN = 0x17e08000, LENGTH = 32K
}

REGION_ALIAS("REGION_TEXT", FLASH);
REGION_ALIAS("REGION_RODATA", FLASH);
REGION_ALIAS("REGION_DATA", SPRAM);
REGION_ALIAS("REGION_BSS", SPRAM);

/*
 * REGION_SPRAM can store the data & code after DRAM power off.
 * For example, hiberation operating code.
 */
REGION_ALIAS("REGION_SPRAM", SPRAM);

/*
 * REGION_RETAIN can store the data & code after SPRAM power off.
 * For example, wake up code.
 */
REGION_ALIAS("REGION_RETAIN", RETAIN);

_m3_trace_mem_addr = ORIGIN(TRACEM);
_m3_trace_mem_size = LENGTH(TRACEM);

_m3_rom_start_addr = ORIGIN(FLASH);
_m3_rom_size = LENGTH(FLASH);

_m3_spram_start_addr = ORIGIN(SPRAM);
_m3_spram_size = LENGTH(SPRAM);

_m3_retain_start_addr = ORIGIN(RETAIN);
_m3_retain_size = LENGTH(RETAIN);

/* Use spam as default memory */
_m3_memory_start_addr = _m3_spram_start_addr;
_m3_memory_size = _m3_spram_size;

/* Place stack on spram */
_m3_stack_size = $STACK_SZ;

/* Set stack top and bottom */
_stack_bottom_addr = _m3_spram_start_addr;
_stack_top_addr = _stack_bottom_addr + _m3_stack_size;
_stack_top_addr_temp = _stack_top_addr + 0x20;
