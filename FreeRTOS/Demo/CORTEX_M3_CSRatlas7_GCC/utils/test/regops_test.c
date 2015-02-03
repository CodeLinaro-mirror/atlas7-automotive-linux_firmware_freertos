/******************************************************************************
 * regops_test.c - Util for registers operation test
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
#include "debug.h"
#include "misclib.h"

static u32 reg_read(u32 address)
{
	u32 data;
	data = *((volatile u32 *)address);
	return data;
}

static void reg_write(u32 address, u32 val)
{
	*((volatile u32 *)address)=val;
}

static portBASE_TYPE regcmd( char *pcWriteBuffer,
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
	if(NULL == pcParameter2) {
		offset = (uint32_t)strtoul(pcParameter1, NULL, 16);
		val = reg_read(offset);
		DebugMsg("addr:%x val:%x \r\n",offset, val);

		return 0;
	}

	pcParameter2[ xParameter2StringLength ] = 0x00;
	offset = (uint32_t)strtoul(pcParameter1, NULL, 16);
	val = (uint32_t)strtoul(pcParameter2, NULL, 16);
	reg_write(offset,val);

	return 0;
}


const CLI_Command_Definition_t regParameter =
{
	"reg",
	"\r\nreg <address> [val]\r\n",
	regcmd,
	-1
};
const CLI_Command_Definition_t *P_REGOPS_CLI_Parameter = &regParameter;
