/******************************************************************************
 * soc_gpio.h - Register and bit definitions for the RTCM GPIO
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef __ATLAS7_GPIO_H__
#define __ATLAS7_GPIO_H__

#include <io.h>

/* Registers of GPIO RTCM */
#define _GPIO_RTCM_BASE 0x18890000

#define A7DA_GPIO_RTCM_CFG_0	(_GPIO_RTCM_BASE + 0x0000)
#define A7DA_GPIO_RTCM_CFG_1	(_GPIO_RTCM_BASE + 0x0004)
#define A7DA_GPIO_RTCM_CFG_2	(_GPIO_RTCM_BASE + 0x0008)
#define A7DA_GPIO_RTCM_CFG_3	(_GPIO_RTCM_BASE + 0x000C)
#define A7DA_GPIO_RTCM_CFG_4	(_GPIO_RTCM_BASE + 0x0010)
#define A7DA_GPIO_RTCM_CFG_5	(_GPIO_RTCM_BASE + 0x0014)
#define A7DA_GPIO_RTCM_CFG_6	(_GPIO_RTCM_BASE + 0x0018)
#define A7DA_GPIO_RTCM_CFG_7	(_GPIO_RTCM_BASE + 0x001C)
#define A7DA_GPIO_RTCM_CFG_8	(_GPIO_RTCM_BASE + 0x0020)
#define A7DA_GPIO_RTCM_CFG_9	(_GPIO_RTCM_BASE + 0x0024)
#define A7DA_GPIO_RTCM_CFG_10	(_GPIO_RTCM_BASE + 0x0028)
#define A7DA_GPIO_RTCM_CFG_11	(_GPIO_RTCM_BASE + 0x002C)
#define A7DA_GPIO_RTCM_CFG_12	(_GPIO_RTCM_BASE + 0x0030)
#define A7DA_GPIO_RTCM_STATUS	(_GPIO_RTCM_BASE + 0x008C)

/* Definition of GPIO RTCM PINS */
#define GPIO_RTC_0	0	/* rtc_gpio_0 Both */
#define GPIO_RTC_1	1	/* rtc_gpio_1 Both */
#define GPIO_RTC_2	2	/* rtc_gpio_2 Both */
#define GPIO_RTC_3	3	/* rtc_gpio_3 Both */
#define GPIO_RTC_4	4	/* low_bat_ind_b Both */
#define GPIO_RTC_5	5	/* can0_tx Both */
#define GPIO_RTC_6	6	/* can0_rx Both */
#define GPIO_RTC_7	7	/* spi0_clk Both */
#define GPIO_RTC_8	8	/* spi0_cs_b Both */
#define GPIO_RTC_9	9	/* spi0_io_0 Both */
#define GPIO_RTC_10	10	/* spi0_io_1 Both */
#define GPIO_RTC_11	11	/* spi0_io_2 Both */
#define GPIO_RTC_12	12	/* spi0_io_3 Both */

/* Definition bits of GPIO Control Registers */
#define A7DA_GPIO_CTL_INTR_LOW_MASK		BIT0
#define A7DA_GPIO_CTL_INTR_HIGH_MASK		BIT1
#define A7DA_GPIO_CTL_INTR_TYPE_MASK		BIT2
#define A7DA_GPIO_CTL_INTR_EN_MASK		BIT3
#define A7DA_GPIO_CTL_INTR_STATUS_MASK		BIT4
#define A7DA_GPIO_CTL_OUT_EN_MASK		BIT5
#define A7DA_GPIO_CTL_DATAOUT_MASK		BIT6
#define A7DA_GPIO_CTL_DATAIN_MASK		BIT7

/* MACRO to get GPIO RTCM Control Register */
#define A7DA_GPIO_RTCM_CTRL(i)	(_GPIO_RTCM_BASE + 4 * (i))

/* Functions of GPIO operation */
void gpio_set_direction_input(u32 gpio);
void gpio_set_direction_output(u32 gpio, u32 value);
void __on_retain retain_gpio_set_direction_output(u32 gpio, u32 value);
void gpio_set_value(u32 gpio, u32 value);
u32 gpio_get_value(u32 gpio);

int atlas7_gpio_rtcm_init(void);

#endif /* __ATLAS7_GPIO_H__ */
