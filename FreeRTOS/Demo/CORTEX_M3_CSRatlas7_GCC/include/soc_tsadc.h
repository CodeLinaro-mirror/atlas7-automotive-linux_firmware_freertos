/******************************************************************************
 * soc_tsadc.h - Register and bit definitions for the TSADC
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef __TSADC_H__
#define __TSADC_H__

#define _TSADC_REG_BASE 0x10d80000

/* Registers of TSADC */
#define A7DA_TSADC_CTRL1		(_TSADC_REG_BASE + 0x0000)
#define A7DA_TSADC_CTRL2		(_TSADC_REG_BASE + 0x0004)
#define A7DA_TSADC_INTR_STATUS		(_TSADC_REG_BASE + 0x0010)
#define A7DA_TSADC_AUX1			(_TSADC_REG_BASE + 0x001c)
#define A7DA_TSADC_AUX2			(_TSADC_REG_BASE + 0x0020)
#define A7DA_TSADC_AUX3			(_TSADC_REG_BASE + 0x0024)
#define A7DA_TSADC_AUX4			(_TSADC_REG_BASE + 0x0028)
#define A7DA_TSADC_AUX5			(_TSADC_REG_BASE + 0x002c)
#define A7DA_TSADC_AUX6			(_TSADC_REG_BASE + 0x0030)
#define A7DA_TSADC_AUX7			(_TSADC_REG_BASE + 0x0034)
#define A7DA_TSADC_AUX8			(_TSADC_REG_BASE + 0x0038)
#define A7DA_TSADC_TEMP1		(_TSADC_REG_BASE + 0x004c)
#define A7DA_TSADC_TEMP2		(_TSADC_REG_BASE + 0x0050)
#define A7DA_TSADC_INTR_SET		(_TSADC_REG_BASE + 0x0054)
#define A7DA_TSADC_INTR_CLR		(_TSADC_REG_BASE + 0x0058)

/* Definition of TSADC BITs */
/* INTR register defines */
#define A7DA_TSADC_DATA_INTR_EN		0x10
#define A7DA_TSADC_DATA_INTR		BIT0

/* DATA register defines */
#define A7DA_TSADC_DATA_VALID		BIT30
#define A7DA_TSADC_DATA_MASK		0x3FFF
#define A7DA_TSADC_CHANNEL_MASK		( 0x1F << 10 )

typedef enum {
	AUX1 = 0,
	AUX2,
	AUX3,
	AUX4,
	AUX5,
	AUX6,
	AUX7,
	AUX8,
	TEMP1,
	TEMP2,
} ChannelIds;

struct TscChannel {
	uint32_t ulMode;
	uint32_t ulValReg;
};

/* Functions of tsadc initialize */
void vTsadcInit( void );

void vTsadcEnable( void );
void vTsadcDisable( void );

/* get channel voltage */
uint32_t ulTsadcGetVoltage( ChannelIds eChannel );

#endif /* __TSADC_H__ */
