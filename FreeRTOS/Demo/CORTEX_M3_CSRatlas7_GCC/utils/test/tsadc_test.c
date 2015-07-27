/******************************************************************************
 * tsadc_test.c - util for TSADC test
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
/* Scheduler include files. */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

/* FreeRTOS+CLI includes. */
#include "FreeRTOS_CLI.h"

/* Library include files. */
#include "soc_tsadc.h"
#include "soc_ioc.h"
#include "debug.h"
#include "misclib.h"


static portBASE_TYPE prvTsadcEnableCommand( char *pcWriteBuffer,
		size_t xWriteBufferLen, const char *pcCommandString )
{
	vTsadcEnable();
	return 0;
}

static portBASE_TYPE prvTsadcDisableCommand( char *pcWriteBuffer,
		size_t xWriteBufferLen, const char *pcCommandString )
{
	vTsadcDisable();
	return 0;
}

static portBASE_TYPE prvTsadcInitCommand( char *pcWriteBuffer,
		size_t xWriteBufferLen, const char *pcCommandString )
{
	vTsadcInit();
	return 0;
}

static portBASE_TYPE prvTsadcGetVoltCommand( char *pcWriteBuffer,
		size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1;
	BaseType_t xParameter1StringLength;
	ChannelIds eChannel = 0;
	uint32_t ulVolt = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString,
				1, &xParameter1StringLength );
	if( NULL != pcParameter1 )
	{
		pcParameter1[ xParameter1StringLength ] = 0x00;
		eChannel = (ChannelIds)strtoul( pcParameter1, NULL, 0 );
	}

	ulVolt = ulTsadcGetVoltage( eChannel );

	DebugMsg("The channel voltage = %dmv \r\n", ulVolt);

	return 0;
}

CLI_Command_Definition_t xTsadcGetVoltParameter =
{
	"tsadc_getvolt",
	"\r\ntsadc_getvolt <channel>\r\n \
	channel: 0 - 9 - enter\r\n",
	prvTsadcGetVoltCommand,
	-1
};
const CLI_Command_Definition_t *P_TSADC_GetVolt_CLI_Parameter = &xTsadcGetVoltParameter;

CLI_Command_Definition_t xTsadcEnableParameter =
{
	"tsadc_enable",
	"\r\ntsadc_enable\r\n",
	prvTsadcEnableCommand,
	-1
};
const CLI_Command_Definition_t *P_TSADC_ENABLE_CLI_Parameter = &xTsadcEnableParameter;

CLI_Command_Definition_t xTsadcDisableParameter =
{
	"tsadc_disable",
	"\r\ntsadc_disable\r\n",
	prvTsadcDisableCommand,
	-1
};
const CLI_Command_Definition_t *P_TSADC_DISABLE_CLI_Parameter = &xTsadcDisableParameter;

CLI_Command_Definition_t xTsadcInitParameter =
{
	"tsadc_init",
	"\r\ntsadc_init\r\n",
	prvTsadcInitCommand,
	-1
};
const CLI_Command_Definition_t *P_TSADC_INIT_CLI_Parameter = &xTsadcInitParameter;
