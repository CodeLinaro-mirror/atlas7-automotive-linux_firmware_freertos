/*
 * Copyright (c) 2015-2016, The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *    * Redistributions of source code must retain the above copyright
 *      notice, this list of conditions and the following disclaimer.
 *
 *    * Redistributions in binary form must reproduce the above
 *      copyright notice, this list of conditions and the following
 *      disclaimer in the documentation and/or other materials provided
 *      with the distribution.
 *
 *    * Neither the name of The Linux Foundation nor the names of its
 *      contributors may be used to endorse or promote products derived
 *      from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 * IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

_m3_vector_table_addr = _stack_top_addr;
_m3_vector_table_size = $VECTOR_TBL_SZ;

/* Place data, bss on SPRAM */
_m3_databss_start_addr = _m3_vector_table_addr + _m3_vector_table_size;
_m3_databss_max_size = $DATA_BSS_SZ;

/* Place global offset table on retain memory */
_m3_got_table_addr = _m3_retain_start_addr;
_m3_got_table_size = $GOT_TBL_SZ;

/* Wake up code & recovery data are placed on RETAIN */
_m3_retain_section_addr = _m3_got_table_addr + _m3_got_table_size;

_m3_dram_section_addr = ORIGIN(DRAM);

SECTIONS
{
	.startup :
	{
		KEEP(*(.text.Startup))
	} > FLASH

	.text :
	{
		*(.text*)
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
		*(.bss*)
		_ebss = .;
	} > SPRAM AT>FLASH
	_data_bss_size = SIZEOF(.data) + SIZEOF(.data.rel) + SIZEOF(.bss);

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
		*(.retain*)
		. = ALIGN (8);
		_eretain = .;

	} > RETAIN AT>FLASH
	_retain_size = SIZEOF(.retain);
	_retain_load_offset = LOADADDR(.retain) - _m3_rom_start_addr;

	.dram _m3_dram_section_addr :
	{
		_dram = .;
		*(.dram*)
		. = ALIGN (8);
		_edram = .;

	} > DRAM AT>FLASH
	_dram_size = SIZEOF(.dram);
	_dram_load_offset = LOADADDR(.dram) - _m3_rom_start_addr;

	_kas_firmware_offset = _dram_load_offset + _dram_size;
}

ASSERT((_m3_got_table_size >=_gotbl_size), "The .gotbl section is too large!");
