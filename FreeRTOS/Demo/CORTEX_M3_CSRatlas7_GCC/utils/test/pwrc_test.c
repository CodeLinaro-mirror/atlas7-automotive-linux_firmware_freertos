/******************************************************************************
 * pwrc_test.c - Util for PWRC test
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
/* FreeRTOS include files. */
#include "FreeRTOS.h"

/* FreeRTOS+CLI includes. */
#include "FreeRTOS-Plus-CLI/FreeRTOS_CLI.h"

/* Library include files. */
#include "ctypes.h"
#include "io.h"
#include "debug.h"

#include "soc_pwrc.h"
#include "soc_iobridge.h"

#include "misclib.h"

static portBASE_TYPE pwrccmd( char *pcWriteBuffer,
			size_t xWriteBufferLen,
			const char *pcCommandString )
{
	char *pcParameter1, *pcParameter2;
	BaseType_t xParameter1StringLength, xParameter2StringLength,xResult;
	uint32_t offset, val;

	pcParameter1 = (char *)FreeRTOS_CLIGetParameter( pcCommandString,
					1, &xParameter1StringLength);
	pcParameter2 = (char *)FreeRTOS_CLIGetParameter( pcCommandString,
					2, &xParameter2StringLength );
	if(NULL == pcParameter1)
		return 0;

	pcParameter1[ xParameter1StringLength ] = 0x00;
	if(NULL == pcParameter2)
	{
		offset = (uint32_t)strtoul(pcParameter1, NULL, 16);
		val = iobridge_register_read(offset);
		DebugMsg("offset:%x val:%x \r\n",offset, val);
		return 0;
	}

	pcParameter2[ xParameter2StringLength ] = 0x00;
	offset = (uint32_t)strtoul(pcParameter1, NULL, 16);
	val = (uint32_t)strtoul(pcParameter2, NULL, 16);
	iobridge_register_write(offset, val);
	return 0;
}

static const CLI_Command_Definition_t pwrcParameter =
{
	"pwrc",
	"\r\npwrc <offset> [val]\r\n",
	pwrccmd,
	-1
};
const CLI_Command_Definition_t *P_PWRC_CLI_Parameter = &pwrcParameter;
