/******************************************************************************
 * soc_iobridge.h - Register and bit definitions for the IO Bridge
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef __ATLAS7_IOBRIDGE_H__
#define __ATLAS7_IOBRIDGE_H__

#define _IOBG_REG_BASE 0x18840000

#define A7DA_CPURTCIOBG_CTRL	(_IOBG_REG_BASE + 0x0000)
#define A7DA_CPURTCIOBG_WRBE	(_IOBG_REG_BASE + 0x0004)
#define A7DA_CPURTCIOBG_ADDR	(_IOBG_REG_BASE + 0x0008)
#define A7DA_CPURTCIOBG_DATA	(_IOBG_REG_BASE + 0x000C)

u32 iobridge_register_read(u32 offset);
void iobridge_register_write(u32 adrs, u32 value);

#endif /* __ATLAS7_IOBRIDGE_H__ */
