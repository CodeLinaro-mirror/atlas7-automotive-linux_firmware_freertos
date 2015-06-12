/******************************************************************************
 * qspi_test.c - util for QSPI test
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
#include "FreeRTOS-Plus-CLI/FreeRTOS_CLI.h"

/* Library include files. */
#include "soc_qspi.h"
#include "soc_ioc.h"
#include "debug.h"
#include "misclib.h"

#include "qspi.h"
#include "qspi_test_xip.h"


static portBASE_TYPE prvQspiXipTestCommand( char *pcWriteBuffer,
		size_t xWriteBufferLen, const char *pcCommandString )
{
	xTaskCreate( qspi_xip_test, 0, configMINIMAL_STACK_SIZE + 100,
		NULL, tskIDLE_PRIORITY + 1 , NULL );
	return 0;
}

static portBASE_TYPE prvQspiInitCommand( char *pcWriteBuffer,
		size_t xWriteBufferLen, const char *pcCommandString )
{
	qspi_init();
	return 0;
}

enum {
	DPM_LEAVE = 0,
	DPM_ENTER,
};
static portBASE_TYPE prvQspiDpmTestCommand( char *pcWriteBuffer,
		size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1;
	BaseType_t xParameter1StringLength;
	uint32_t type = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString,
				1, &xParameter1StringLength );
	if(NULL != pcParameter1)
	{
		pcParameter1[ xParameter1StringLength ] = 0x00;
		type = (uint32_t)strtoul(pcParameter1, NULL, 0);
	}

	DebugMsg( "qspi %s dmp mode.\r\n", type == 0? "leave":"enter");

	if(type == DPM_LEAVE)
		qspi_leave_dpm();
	else
	{
		qspi_enter_dpm();
	}
	return 0;
}

static portBASE_TYPE prvQspiDpmPrintStatusCommand( char *pcWriteBuffer,
		size_t xWriteBufferLen, const char *pcCommandString )
{
	DebugMsg( "qspi status reg is 0x%x \r\n", (UINT32)SOC_REG(A7DA_QSPI_STAT) );
	/*DebugMsg( "qspi ctrl reg is 0x%x \r\n", (UINT32)SOC_REG(A7DA_QSPI_CTRL) );*/
	return 0;
}

CLI_Command_Definition_t xQspiXipTestParameter =
{
	"qspi_xip",
	"\r\nqspi_xip\r\n",
	prvQspiXipTestCommand,
	-1
};

const CLI_Command_Definition_t *P_QSPI_XIPTest_CLI_Parameter = &xQspiXipTestParameter;
CLI_Command_Definition_t xQspiInitParameter =
{
	"qspi_init",
	"\r\nqspi_init\r\n",
	prvQspiInitCommand,
	-1
};
const CLI_Command_Definition_t *P_QSPI_INIT_CLI_Parameter = &xQspiInitParameter;

CLI_Command_Definition_t xQspiDpmTestParameter =
{
	"qspi_dpm",
	"\r\nqspi_dpm <type>\r\n \
	type: 0 - leave; 1 - enter\r\n",
	prvQspiDpmTestCommand,
	-1
};
const CLI_Command_Definition_t *P_QSPI_DpmTest_CLI_Parameter = &xQspiDpmTestParameter;

CLI_Command_Definition_t xQspiDpmPrintStatusParameter =
{
	"qspi_print",
	"\r\nqspi_print: print out the status register.\r\n",
	prvQspiDpmPrintStatusCommand,
	0
};
const CLI_Command_Definition_t *P_QSPI_DpmPrintStatus_CLI_Parameter = &xQspiDpmPrintStatusParameter;
