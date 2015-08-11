/* Place vector table on spram */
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
		*(.retain)
		. = ALIGN (8);
		_eretain = .;

	} > RETAIN AT>FLASH
	_retain_size = SIZEOF(.retain);
	_retain_load_offset = LOADADDR(.retain) - _m3_rom_start_addr;
	_kas_firmware_offset = _retain_load_offset + _retain_size;
}

ASSERT((_m3_got_table_size >=_gotbl_size), "The .gotbl section is too large!");
