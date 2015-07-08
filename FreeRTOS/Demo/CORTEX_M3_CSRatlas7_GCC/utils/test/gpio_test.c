/******************************************************************************
 * virtio_can_test.c - Util to test Virtio CAN
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
/* FreeRTOS include files. */
#include "FreeRTOS.h"
#include "task.h"

/* FreeRTOS+CLI includes. */
#include "FreeRTOS_CLI.h"

/* Library include files. */
#include "ctypes.h"
#include "io.h"
#include "debug.h"
#include "misclib.h"
#include "soc_gpio.h"


static char *pcGpioTestString = "This is gpio isr test string!";
void vGpioTestPinISR( eGpioChipId eChipId, uint8_t ucGpioIdx, void *pxData )
{
	const char *pxStr = pxData;

	vGpioDisableInterrupt( eChipId, ucGpioIdx );
	vGpioClearInterrupt( eChipId, ucGpioIdx );

	DebugMsg( "%s\r\n", pxStr );
	DebugMsg( "GPIO Interrupt, ChipId=%d PinIdx=%d\r\n", eChipId, ucGpioIdx, pxStr );

	vGpioEnableInterrupt( eChipId, ucGpioIdx );
}

static portBASE_TYPE prvGpioIntrTestCmd( char *pcWriteBuffer,
			size_t xWriteBufferLen,
			const char *pcCommandString )
{
	char *pcParameter1;
	BaseType_t xParameter1StringLength;
	uint32_t uxStart = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	if( NULL == pcParameter1 )
	{
		return 0;
	}

	pcParameter1[ xParameter1StringLength ] = 0x00;
	uxStart = ( uint32_t )strtoul( pcParameter1, NULL, 0 );

	DebugMsg( "%s gpio interrupt test\r\n", uxStart ? "start" : "stop" );
	if ( uxStart )
		xGpioRegisterInterrupt( vGpioTestPinISR, eGpioRtcm, GPIO_RTC_3, eGpioIrqTypeEdgeRising, pcGpioTestString );
	else
		vGpioUnRegisterInterrupt( eGpioRtcm, GPIO_RTC_3 );

	return pdFALSE;
}

CLI_Command_Definition_t xGpioIntrTestCmdParameter =
{
	"gpio_intr",
	"\r\ngpio_intr: <en>\r\n \
	en:	0 - stop \r\n \
		1 - start \r\n",
	prvGpioIntrTestCmd,
	-1
};

const CLI_Command_Definition_t *P_GPIO_INTR_CLI_Parameter = &xGpioIntrTestCmdParameter;
