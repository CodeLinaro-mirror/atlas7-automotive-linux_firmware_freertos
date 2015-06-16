/******************************************************************************
#
# standalone.ld - Linker script for applications using startup.S and libs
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
	FLASH (rx) : ORIGIN = 0x0fe00000, LENGTH = 256K
	ICACHE(rx) : ORIGIN = 0x0fe40000, LENGTH = 16K
	DDRRAM (rwx) : ORIGIN = 0x0fe44000, LENGTH = 368K
	/* space(0x0fea0000 ~ 0x0fefffff) reserved for test running using. */
	TRACEM (rw) : ORIGIN = 0x0fec0000, LENGTH = 256K
	SPRAM (rwx) : ORIGIN = 0x17e00000, LENGTH = 32K
	RETAIN (rwx) : ORIGIN = 0x17e08000, LENGTH = 32K
}

REGION_ALIAS("REGION_TEXT", FLASH);
REGION_ALIAS("REGION_RODATA", FLASH);

REGION_ALIAS("REGION_ICACHE", ICACHE);

REGION_ALIAS("REGION_DATA", DDRRAM);
REGION_ALIAS("REGION_BSS", DDRRAM);

/*
 * REGION_TRACEM can store the trace data.
 */
REGION_ALIAS("REGION_TRACE", TRACEM);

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

_m3_icache_start_addr = ORIGIN(ICACHE);
_m3_icache_size = LENGTH(ICACHE);

_m3_rom_start_addr = ORIGIN(FLASH);
_m3_rom_size = LENGTH(FLASH);

_m3_ddr_start_addr = ORIGIN(DDRRAM);
_m3_ddr_size = LENGTH(DDRRAM);

_m3_spram_start_addr = ORIGIN(SPRAM);
_m3_spram_size = LENGTH(SPRAM);

_m3_retain_start_addr = ORIGIN(RETAIN);
_m3_retain_size = LENGTH(RETAIN);

_m3_stack_size = 0x1000;	/* 4K for stack size */
_m3_databss_max_size = 0x20000;	/* 128K for data and bss area */

/* Place data & bss on DRAM */
_m3_databss_start_addr = _m3_ddr_start_addr;

/* Hibernation code & stack are placed on SPRAM */
_m3_spram_section_addr = _m3_spram_start_addr + _m3_stack_size;

/* Wake up code & recovery data are placed on RETAIN */
_m3_retain_section_addr = _m3_retain_start_addr;

SECTIONS
{
	.startup _m3_rom_start_addr :
	{
		KEEP(*(.text.Startup))
		. = ALIGN (1024);
		KEEP(*(.Vector))
	} > FLASH

	.text :
	{
		*(.text)
		*(.rodata*)
		*(.constdata*)
		_etext = .;
	} > FLASH

	.icache _m3_icache_start_addr :
	{
		*(.text.icache1)
		*(.text.icache2)
		*(.text.icache3)
		*(.text.icache4)
		*(.text.icache5)
		*(.text.icache6)
		*(.text.icache7)
		*(.text.icache8)
		*(.text.icache9)
		*(.text.icache10)
		*(.text.icache11)
		*(.text.icache12)
		*(.text.icache13)
		*(.text.icache14)
		*(.text.icache15)
		*(.text.icache16)
	} > ICACHE AT>FLASH

	/* data and bss will be placed at SRAM */
	.data _m3_databss_start_addr :
	{
		_data = .;
		*(vtable)
		*(.data)
		_edata = .;
	} > DDRRAM AT>FLASH

	_data_size = SIZEOF(.data);
	_data_load_start = LOADADDR(.data);

	.bss :
	{
		_bss = .;
		*(.bss)
		_ebss = .;
		. = ALIGN (8);
		_end = .;
	} > DDRRAM AT>FLASH

	_data_bss_size = SIZEOF(.data) + SIZEOF(.bss);

	.spram _m3_spram_section_addr :
	{
		_spram = .;
		*(.spram)
		. = ALIGN (8);
		_espram = .;

	} > SPRAM AT>FLASH

	_spram_size = SIZEOF(.spram);
	_spram_load_start = LOADADDR(.spram);
	_stack_top_addr = _m3_spram_section_addr;

	.retain _m3_retain_section_addr :
	{
		_retain = .;
		*(.retain)
		. = ALIGN (8);
		_eretain = .;

	} > RETAIN AT>FLASH

	_retain_size = SIZEOF(.retain);
	_retain_load_start = LOADADDR(.retain);

	_kas_firmware_header = _retain_load_start + _retain_size;
}
