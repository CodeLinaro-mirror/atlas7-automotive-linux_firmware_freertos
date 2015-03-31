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
#include "qspi_test_xip.h"


static portBASE_TYPE prvQspiXipTestCommand( char *pcWriteBuffer,
		size_t xWriteBufferLen, const char *pcCommandString )
{
	xTaskCreate( qspi_xip_test, 0, configMINIMAL_STACK_SIZE + 100,
		NULL, tskIDLE_PRIORITY + 1 , NULL );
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
