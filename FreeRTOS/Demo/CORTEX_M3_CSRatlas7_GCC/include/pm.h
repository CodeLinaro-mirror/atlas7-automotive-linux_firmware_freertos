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
	PM_WAKE_CAN,
	PM_WAKE_WDOG,
};

#define PM_IPC_CODE_MASK	0xFF
enum {
	PM_HIBERNATION = 0,
	PM_DEEP_SLEEP,
	PM_RESET,
	PM_FORCE_SHUTDOWN,
	PM_HIBERNATION_M3,
	PM_DEEP_SLEEP_M3,
	PM_RTC_WAKEUP,
};

enum {
	PM_CAN_PARTIAL = 0,
	PM_CAN_WAKEUP_LISTENER0,
	PM_CAN_WAKEUP_LISTENER1,
	PM_CAN_WAKEUP_CONTROLLER0,
	PM_CAN_WAKEUP_CONTROLLER1,
	PM_CAN_WAKEUP_CONTROLLER0_OR_1,
	PM_CAN_WAKEUP_TRANSCEIVER0,
	PM_CAN_WAKEUP_TRANSCEIVER1,
};

/* The DDRM valid flag for M3 dependent wakeup */
#define M3_WAKEUP_FLAG_VALID		0x5F8C6D3E

#define PM_PARAM_ADDR			0x17E0FFC0
#define PM_ARG_BOOT_ENTRY 		(PM_PARAM_ADDR)
#define PM_ARG_QSPI_REG_CTRL		(PM_PARAM_ADDR + 0x4)
#define PM_ARG_QSPI_REG_RDC		(PM_PARAM_ADDR + 0x8)
#define PM_ARG_QSPI_REG_DEFMEM		(PM_PARAM_ADDR + 0xC)
#define PM_ARG_QSPI_REG_DELAY_LINE	(PM_PARAM_ADDR + 0x10)
#define PM_ARG_CAN_TRIGGER_REARVIEW	(PM_PARAM_ADDR + 0x14)
#define PM_ARG_PIC_GOT_ADDR		(PM_PARAM_ADDR + 0x18)
#define PM_ARG_LAST_OFFSET		0x3C /* Could not exceed */

/* The canbus wake up mode for pm*/
#define PM_WAKEUP_CANBUS_MODE_GOTO_SLEEP	(0x0)
#define PM_WAKEUP_CANBUS_MODE_WAKEUP_M3		(0x1)
#define PM_WAKEUP_CANBUS_MODE_WAKEUP_A7		(0x2)
#define PM_WAKEUP_CANBUS_MODE_TRIGGER_REARVIEW	(0x3)

int pm_check_boot_mode(void);
int pm_check_wakeup_source(void);
void pm_clear_wakeup_source(u32 val);
void goto_power_saving_mode(int pm_level);
void pm_enable_can_wakup( u32 type );
#endif /* __PM_H__ */
