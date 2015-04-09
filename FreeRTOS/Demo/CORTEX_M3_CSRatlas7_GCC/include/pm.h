/******************************************************************************
 * pm.h - Header file for pm
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef __PM_H__
#define __PM_H__

enum {
	PM_HIBERNATION = 0,
	PM_DEEP_SLEEP,
	PM_RESET,
	PM_FORCE_SHUTDOWN,
};

#define PM_PARAM_ADDR			0x17E0FFC0
#define PM_ARG_BOOT_ENTRY 		(PM_PARAM_ADDR)
#define PM_ARG_QSPI_REG_CTRL		(PM_PARAM_ADDR + 0x4)
#define PM_ARG_QSPI_REG_RDC		(PM_PARAM_ADDR + 0x8)
#define PM_ARG_QSPI_REG_DEFMEM		(PM_PARAM_ADDR + 0xC)
#define PM_ARG_QSPI_REG_DELAY_LINE	(PM_PARAM_ADDR + 0x10)
#define PM_ARG_LAST_OFFSET		0x3C /* Could not exceed */

void goto_power_saving_mode(int pm_level);

#endif /* __PM_H__ */
