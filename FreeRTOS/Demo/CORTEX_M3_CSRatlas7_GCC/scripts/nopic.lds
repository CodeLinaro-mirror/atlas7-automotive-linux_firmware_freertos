/* Place data, bss on SPRAM */
_m3_databss_start_addr = _stack_top_addr;
_m3_databss_max_size = $DATA_BSS_SZ;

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

	.bss :
	{
		_bss = .;
		*(.bss)
		_ebss = .;
	} > SPRAM AT>FLASH
	_data_bss_size = _data_size + SIZEOF(.bss);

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
