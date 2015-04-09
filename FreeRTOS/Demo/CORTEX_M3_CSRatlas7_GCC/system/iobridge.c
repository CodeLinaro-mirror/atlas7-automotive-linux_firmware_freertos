/******************************************************************************
 * iobridge.c - Driver for Atlas7 IOBRIDGE
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#include "ctypes.h"
#include "io.h"
#include "soc_iobridge.h"

u32 __on_retain iobridge_register_read(u32 offset)
{
	volatile u32 data;

	SOC_REG(A7DA_CPURTCIOBG_ADDR) = offset;
	SOC_REG(A7DA_CPURTCIOBG_WRBE) = 0;
	SOC_REG(A7DA_CPURTCIOBG_CTRL) = 1;
	while(SOC_REG(A7DA_CPURTCIOBG_CTRL));
	data = SOC_REG(A7DA_CPURTCIOBG_DATA);

	return data;
}

void __on_retain iobridge_register_write(u32 adrs, u32 value)
{
	SOC_REG(A7DA_CPURTCIOBG_WRBE) = 0xF1;
	SOC_REG(A7DA_CPURTCIOBG_ADDR) = adrs;
	SOC_REG(A7DA_CPURTCIOBG_DATA) = value;
	SOC_REG(A7DA_CPURTCIOBG_CTRL) = 1;

	while(SOC_REG(A7DA_CPURTCIOBG_CTRL));
}
