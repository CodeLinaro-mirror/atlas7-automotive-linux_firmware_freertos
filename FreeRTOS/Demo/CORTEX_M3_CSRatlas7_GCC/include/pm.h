/******************************************************************************
 * pm.h - Header file for pm
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef __PM_H__
#define __PM_H__

enum {
	PM_BOOT_DEPENDENT = 0xE000,
	PM_BOOT_INDEPENDENT = 0xE001,
};

enum {
	PM_WAKE_COLD_BOOT,
	PM_WAKE_WARM_BOOT,
	PM_WAKE_ON_KEY,
	PM_WAKE_EXT_ON,
	PM_WAKE_RTC_ALARM0,
	PM_WAKE_RTC_ALARM1,
	PM_WAKE_XGPIO0,
	PM_WAKE_XGPIO1,
	PM_WAKE_XGPIO2,
	PM_WAKE_XGPIO3,
	PM_WAKE_RTC_RST,
	PM_WAKE_GNSS,
	PM_WAKE_CAN,
	PM_WAKE_A7_WDOG_SW,
	PM_WAKE_A7_WDOG_HW,
	PM_WAKE_M3_WDOG,
	PM_WAKE_A7_WARM_RST,
};

enum {
	PM_HIBERNATION = 0,
	PM_DEEP_SLEEP,
	PM_RESET,
	PM_FORCE_SHUTDOWN,
};

/* The DDRM valid flag for M3 dependent wakeup */
#define M3_WAKEUP_FLAG_VALID		0x5F8C6D3E

#define PM_PARAM_ADDR			0x17E0FFC0
#define PM_ARG_BOOT_ENTRY 		(PM_PARAM_ADDR)
#define PM_ARG_QSPI_REG_CTRL		(PM_PARAM_ADDR + 0x4)
#define PM_ARG_QSPI_REG_RDC		(PM_PARAM_ADDR + 0x8)
#define PM_ARG_QSPI_REG_DEFMEM		(PM_PARAM_ADDR + 0xC)
#define PM_ARG_QSPI_REG_DELAY_LINE	(PM_PARAM_ADDR + 0x10)
#define PM_ARG_LAST_OFFSET		0x3C /* Could not exceed */

/* The canbus wake up mode for pm*/
#define PM_WAKEUP_CANBUS_MODE_GOTO_SLEEP	(0x0)
#define PM_WAKEUP_CANBUS_MODE_WAKEUP_M3		(0x1)
#define PM_WAKEUP_CANBUS_MODE_WAKEUP_A7		(0x2)

int pm_check_boot_mode(void);
int pm_check_wakeup_source(void);
void pm_clear_wakeup_source(u32 val);
void goto_power_saving_mode(int pm_level);

#endif /* __PM_H__ */
