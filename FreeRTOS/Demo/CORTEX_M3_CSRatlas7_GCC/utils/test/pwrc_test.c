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
#include "pm.h"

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

enum power_mode
{
	ACTIVE = 0,
	DEEPSLEEP_M3,
	HIBERNATE_M3,
	DEEPSLEEP,
	HIBERNATE,
};
static portBASE_TYPE powermodecmd( char *pcWriteBuffer,
				size_t xWriteBufferLen,
				const char *pcCommandString )
{
	char *pcParameter1;
	BaseType_t xParameter1StringLength;
	int type = 0;

	pcParameter1 = (char *)FreeRTOS_CLIGetParameter( pcCommandString,
					1, &xParameter1StringLength );

	if( NULL != pcParameter1 ) {
		pcParameter1[ xParameter1StringLength ] = 0x00;
		type = (uint32_t)strtoul(pcParameter1, NULL, 0);
	}

	DebugMsg("power mode is: %x\r\n", type);
	switch (type)
	{
	case ACTIVE:
		break;
	case DEEPSLEEP_M3:
		canbus_goto_power_saving_mode( PM_DEEP_SLEEP );
		break;
	case HIBERNATE_M3:
		canbus_goto_power_saving_mode( PM_HIBERNATION );
		break;
	case DEEPSLEEP:
		canbus_goto_power_saving_mode( PM_DEEP_SLEEP );
		break;
	case HIBERNATE:
		canbus_goto_power_saving_mode( PM_HIBERNATION );
		break;
	default:
		DebugMsg("cannot support such type.\r\n");
		return 0;
	}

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

static const CLI_Command_Definition_t powermodeParameter =
{
	"power_mode",
	"\r\npower_mode <mode>\r\n \
	mode: \r\n \
	0(default) - active \r\n \
	1 - deep sleep m3 \r\n \
	2 - hibernate m3 \r\n \
	3 - deep sleep \r\n \
	4 - hibernate\r\n",
	powermodecmd,
	-1
};
const CLI_Command_Definition_t *P_PWRC_PowerMode_CLI_Parameter = &powermodeParameter;
