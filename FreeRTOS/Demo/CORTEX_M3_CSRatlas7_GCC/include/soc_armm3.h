/*
 *
 * File:	soc_armm3.h
 * Purpose:	Register and bit definitions for the ARM M3
 *
 * Notes:
 *
 */

#ifndef __ATLAS7_ARMM3_H__
#define __ATLAS7_ARMM3_H__

#define _ARMM3_REG_BASE	0x18830000

/* ARMM3 CPU registers */
#define ARMM3_ISP	(_ARMM3_REG_BASE + 0x4800)
#define ARMM3_IPC	(_ARMM3_REG_BASE + 0x4804)
#define ARMM3_ICC	(_ARMM3_REG_BASE + 0xA000)
#define ARMM3_ICM	(_ARMM3_REG_BASE + 0xA004)
#define ARMM3_IRES	(_ARMM3_REG_BASE + 0xA008)
#define ARMM3_ISTATUS	(_ARMM3_REG_BASE + 0xA00C)
#define ARMM3_DCC	(_ARMM3_REG_BASE + 0xA010)
#define ARMM3_DCM	(_ARMM3_REG_BASE + 0xA014)
#define ARMM3_DRES	(_ARMM3_REG_BASE + 0xA018)
#define ARMM3_DSTATUS	(_ARMM3_REG_BASE + 0xA01C)

#endif /* __ATLAS7_ARMM3_H__ */
