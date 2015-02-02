/******************************************************************************
 * soc_sysrtc.h - Register and bit definitions for the SYSRTC
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef __ATLAS7_SYSRTC_H__
#define __ATLAS7_SYSRTC_H__

#ifdef CONFIG_SYSRTC_IO_BRIDGE
/* If SYSRTC connect to IO Bridge, we have to use the offset only */
#define _SYSRTC_REG_BASE 0x0
#else
/* If SYSRTC connect to system bus, we can use the absolute address */
#define _SYSRTC_REG_BASE 0x18840000
#endif


#define A7DA_SYSRTC_COUNTER		(_SYSRTC_REG_BASE + 0x2000)
#define A7DA_SYSRTC_ALARM0		(_SYSRTC_REG_BASE + 0x2004)
#define A7DA_SYSRTC_STATUS		(_SYSRTC_REG_BASE + 0x2008)
#define A7DA_SYSRTC_DIV			(_SYSRTC_REG_BASE + 0x200C)
#define A7DA_SYSRTC_ALARM1		(_SYSRTC_REG_BASE + 0x2018)
#define A7DA_SYSRTC_CLK_SWITCH		(_SYSRTC_REG_BASE + 0x201C)

void atlas7_m3_rtc_config(void);

#endif /* __ATLAS7_SYSRTC_H__ */
