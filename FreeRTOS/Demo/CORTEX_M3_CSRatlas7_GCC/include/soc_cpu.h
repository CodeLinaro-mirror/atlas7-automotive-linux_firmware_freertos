/******************************************************************************
 * soc_cpu.h - Register and bit definitions for the SoC CPU
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef __SOC_CPU_H__
#define __SOC_CPU_H__

#define _CPU_REG_BASE 0x10230000

#define A7DA_CPU0_SRAM_CONFIG0		(_CPU_REG_BASE + 0x0000)
#define A7DA_CPU0_SRAM_CONFIG1		(_CPU_REG_BASE + 0x0004)
#define A7DA_CPU1_SRAM_CONFIG0		(_CPU_REG_BASE + 0x0008)
#define A7DA_CPU1_SRAM_CONFIG1		(_CPU_REG_BASE + 0x000C)
#define A7DA_L2_SRAM_CONFIG		(_CPU_REG_BASE + 0x0010)
#define A7DA_CPU_CONFIG			(_CPU_REG_BASE + 0x0018)
#define A7DA_CPU_BOOT_CFG		(_CPU_REG_BASE + 0x001C)
#define A7DA_CPU_STANDBY_STATUS		(_CPU_REG_BASE + 0x0020)
#define A7DA_CPU_CSSI_LPI_CTRL		(_CPU_REG_BASE + 0x0100)
#define A7DA_VERSION			(_CPU_REG_BASE + 0xFFFC)

#define M3_RESET_LATCH_REGISTER		A7DA_CPU_BOOT_CFG

#endif /* __SOC_CPU_H__ */
