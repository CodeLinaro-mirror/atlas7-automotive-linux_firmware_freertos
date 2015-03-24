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

void __on_spram goto_power_saving_mode(int pm_level);
void __on_spram canbus_goto_power_saving_mode(int pm_level);

#endif /* __PM_H__ */



