/******************************************************************************
 * tsadc.c - TSADC driver for Atlas7 M3 core
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#include "FreeRTOS.h"
#include "task.h"

#include "ctypes.h"
#include "io.h"

#include "soc_tsadc.h"
#include "soc_timer.h"
#include "soc_clkc.h"
#include "soc_ioc.h"
#include "debug.h"

#define ANA_PMUCTL1 0x10E30020
#define AUDIO_PLL_CTRL_1 0x10E30230
#define AUDIO_REF_CTRL2 0x10E3003C
#define AUDIO_ANA_REF_CTRL0 0x10E30064

static struct TscChannel xChannels[] = {
	{ 0x04, A7DA_TSADC_AUX1 },
	{ 0x05, A7DA_TSADC_AUX2 },
	{ 0x06, A7DA_TSADC_AUX3 },
	{ 0x07, A7DA_TSADC_AUX4 },
	{ 0x08, A7DA_TSADC_AUX5 },
	{ 0x09, A7DA_TSADC_AUX6 },
	{ 0x0A, A7DA_TSADC_AUX7 },
	{ 0x0B, A7DA_TSADC_AUX8 },
	{ 0x12, A7DA_TSADC_TEMP1 },
	{ 0x13, A7DA_TSADC_TEMP2 },
	{ }
};

void vTsadcInit( void )
{
	/* enable adc clock */
	clkc_enable_tsadc();

	/* enable tsadc ldo */
	SOC_REG( ANA_PMUCTL1 ) |= BIT1 | BIT4;

	/* enable pll */
	SOC_REG( AUDIO_PLL_CTRL_1 ) = 0x545;
	SOC_REG( AUDIO_PLL_CTRL_1 ) = 0x1545;

	vTaskDelay( 1 );
	SOC_REG( AUDIO_ANA_REF_CTRL0 ) |= BIT6 | BIT4 | BIT0;
	/* Temporary untill vams fix */
	SOC_REG( AUDIO_REF_CTRL2 ) |= BIT7 | BIT2;

	/* tsc init */
	SOC_REG( A7DA_TSADC_INTR_SET ) |= BIT1 | BIT0;
	SOC_REG( A7DA_TSADC_CTRL1 ) |= BIT23;
	SOC_REG( A7DA_TSADC_CTRL2 ) = 0xd025;
}

void vTsadcEnable()
{
	SOC_REG( ANA_PMUCTL1 ) |= BIT1 | BIT4;
}

void vTsadcDisable()
{
	SOC_REG( ANA_PMUCTL1 ) &= ~( BIT1 | BIT4 );
}

static uint32_t prvTsadcRawToVolt( uint32_t ulRawValue )
{
	return ulRawValue * 7 * 1320 / 4095 / 2;
}

uint32_t ulTsadcGetVoltage( ChannelIds eChannel )
{
	volatile uint32_t ulCtrl1Tmp = 0;
	volatile uint32_t ulRawValue = 0;
	volatile uint16_t usTimeount = 0;

	ulCtrl1Tmp = SOC_REG( A7DA_TSADC_CTRL1 );
	if ( ulCtrl1Tmp & A7DA_TSADC_CHANNEL_MASK )
		return 0;
	/* disable data interrupt */
	SOC_REG( A7DA_TSADC_INTR_CLR ) &= ~A7DA_TSADC_DATA_INTR;

	SOC_REG( A7DA_TSADC_CTRL1 ) = BIT24 | BIT22 | BIT23 | BIT15
				| ( xChannels[ eChannel ].ulMode << 10 );

	usTimeount = 50;
	do {
		ulRawValue = SOC_REG( xChannels[ eChannel ].ulValReg );
		if ( ulRawValue & A7DA_TSADC_DATA_VALID )
		{
			break;
		}
		else if ( usTimeount <= 0 )
		{
			SOC_REG( A7DA_TSADC_CTRL1 ) = ulCtrl1Tmp;
			SOC_REG( A7DA_TSADC_INTR_SET ) |= A7DA_TSADC_DATA_INTR;
			return 0;
		}
		vTaskDelay( 1 / portTICK_RATE_MS );
		usTimeount--;
	} while( 1 );

	ulRawValue &= A7DA_TSADC_DATA_MASK;

	SOC_REG( A7DA_TSADC_CTRL1 ) = ulCtrl1Tmp;
	/* enable data interrupt */
	SOC_REG( A7DA_TSADC_INTR_SET ) |= A7DA_TSADC_DATA_INTR;

	return prvTsadcRawToVolt( ulRawValue );
}
