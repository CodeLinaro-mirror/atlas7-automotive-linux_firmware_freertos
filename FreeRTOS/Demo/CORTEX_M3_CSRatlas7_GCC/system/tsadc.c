/*
 * Copyright (c) 2015-2016, The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *    * Redistributions of source code must retain the above copyright
 *      notice, this list of conditions and the following disclaimer.
 *
 *    * Redistributions in binary form must reproduce the above
 *      copyright notice, this list of conditions and the following
 *      disclaimer in the documentation and/or other materials provided
 *      with the distribution.
 *
 *    * Neither the name of The Linux Foundation nor the names of its
 *      contributors may be used to endorse or promote products derived
 *      from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 * IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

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
#define ANA_TEMPSENSOR_CTRL 0x10E3002C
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

	/* enable temperature sensor */
	SOC_REG(ANA_TEMPSENSOR_CTRL) = 0x33;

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
