/******************************************************************************
 * ipc_test.c - Util to test Atlas7 IPC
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
#include "soc_clkc.h"
#include "soc_ipc.h"

void INT_IPC_TRGT2_INIT0_INTR1_Handler(void)
{
	volatile u32 reg;

	DebugMsg("IPC Intr 1, flag 0x%x, addr 0x%x\r\n",
		clkc_get_m3_wakeup_flag(), clkc_get_m3_wakeup_addr());

	/* read register to clear the interrupt */
	reg = SOC_REG(A7DA_IPC_TRGT2_INIT0_1);
	/* mask compiler warning */
	reg = reg;
}

static portBASE_TYPE ipccmd( char *pcWriteBuffer,
			size_t xWriteBufferLen,
			const char *pcCommandString )
{
	int i,j;
	DebugMsg( "start ipc test\r\n" );

	SOC_REG(A7DA_IPC_TRGT0_INIT2_1) = 0x1;
	vTaskDelay( 1 );
	SOC_REG(A7DA_IPC_TRGT1_INIT2_1) = 0x1;
	vTaskDelay( 1 );
	SOC_REG(A7DA_IPC_TRGT0_INIT2_1) = 0x1;
	vTaskDelay( 1 );
	SOC_REG(A7DA_IPC_TRGT0_INIT2_2) = 0x1;
	vTaskDelay( 1 );
	DebugMsg( "end ipc test\r\n" );

	return 0;
}

const CLI_Command_Definition_t ipcParameter =
{
	"ipc",
	"\r\nipc <...>:\r\n",
	ipccmd,
	0
};
const CLI_Command_Definition_t *P_IPC_CLI_Parameter = &ipcParameter;

