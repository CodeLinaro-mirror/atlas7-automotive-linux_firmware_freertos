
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
	FLASH (rx) : ORIGIN = 0xfc000000, LENGTH = 512K
	SPRAM (rwx) : ORIGIN = 0x17e00000, LENGTH = 32K
	RETAIN (rwx) : ORIGIN = 0x17e08000, LENGTH = 32K
	TRACEM (rw) : ORIGIN = 0x0fec0000, LENGTH = 256K
}

REGION_ALIAS("REGION_TEXT", FLASH);
REGION_ALIAS("REGION_RODATA", FLASH);
REGION_ALIAS("REGION_DATA", SPRAM);
REGION_ALIAS("REGION_BSS", SPRAM);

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
_m3_stack_size = 0x800;	/* 2K for stack size */

/* Set stack top and bottom */
_stack_bottom_addr = _m3_spram_start_addr;
_stack_top_addr = _stack_bottom_addr + _m3_stack_size;
_stack_top_addr_temp = _stack_top_addr + 0x20;

/* Place vector table on spram */
_m3_vector_table_addr = _stack_top_addr;
_m3_vector_table_size = 0x300; /* This size depends on IRQ lines of CM3 */

/* Place data, bss on SPRAM */
_m3_databss_start_addr = _m3_vector_table_addr + _m3_vector_table_size;
_m3_databss_max_size = 0x7000; /* 28K for data and bss area */

/* Place global offset table on retain memory */
_m3_got_table_addr = _m3_retain_start_addr;
_m3_got_table_size = 0x1000;

/* Wake up code & recovery data are placed on RETAIN */
_m3_retain_section_addr = _m3_got_table_addr + _m3_got_table_size;

SECTIONS
{
	.startup :
	{
		KEEP(*(.text.Startup))
	} > FLASH

	.text :
	{
		*(.text)
		*(.rodata*)
		*(.constdata*)
		_etext = .;
	} > FLASH

	/* place vector table on SRAM */
	.vtbl _m3_vector_table_addr :
	{
		KEEP(*(.Vector))
	} > SPRAM AT>FLASH
	_vtbl_size = SIZEOF(.vtbl);
	_vtbl_load_offset = LOADADDR(.vtbl) - _m3_rom_start_addr;

	/* data and bss will be placed at SRAM */
	.data _m3_databss_start_addr :
	{
		_data = .;
		*(vtable)
		*(.data)
		_edata = .;
	} > SPRAM AT>FLASH
	_data_size = SIZEOF(.data);
	_data_load_offset = LOADADDR(.data) - _m3_rom_start_addr;

	/* data relocated */
	.data.rel :
	{
		_data_rel = .;
		*(.data.rel.ro.local)
		*(.data.rel.local)
	} > SPRAM AT>FLASH
	_data_rel_size = SIZEOF(.data.rel);
	_data_rel_load_offset = LOADADDR(.data.rel) - _m3_rom_start_addr;

	.bss :
	{
		_bss = .;
		*(.bss)
		_ebss = .;
	} > SPRAM AT>FLASH
	_data_bss_size = SIZEOF(.data) +  SIZEOF(.data.rel) + SIZEOF(.bss);

	/* place global offset table on SRAM */
	.gotbl _m3_got_table_addr :
	{
		*(.got)
		*(.got.plt)
	} > RETAIN AT>FLASH
	_gotbl_size = SIZEOF(.gotbl);
	_gotbl_load_offset = LOADADDR(.gotbl) - _m3_rom_start_addr;

	.retain _m3_retain_section_addr :
	{
		_retain = .;
		*(.retain)
		. = ALIGN (8);
		_eretain = .;

	} > RETAIN AT>FLASH
	_retain_size = SIZEOF(.retain);
	_retain_load_offset = LOADADDR(.retain) - _m3_rom_start_addr;
	_kas_firmware_offset = _retain_load_offset + _retain_size;
}

ASSERT((_m3_got_table_size >=_gotbl_size), "The .gotbl section is too large!");
