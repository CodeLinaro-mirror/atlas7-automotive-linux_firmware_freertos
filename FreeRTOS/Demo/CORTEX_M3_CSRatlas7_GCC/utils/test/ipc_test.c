/******************************************************************************
 * ipc_test.c - Util to test Atlas7 IPC
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
/* FreeRTOS include files. */
#include "FreeRTOS.h"
#include "task.h"

/* FreeRTOS+CLI includes. */
#include "FreeRTOS-Plus-CLI/FreeRTOS_CLI.h"

/* Library include files. */
#include "ctypes.h"
#include "io.h"
#include "debug.h"
#include "soc_clkc.h"
#include "soc_irq.h"
#include "soc_ipc.h"
#include "core_cm3.h"
#include "soc_kas.h"


static int kas_ipc_test_state;

void INT_IPC_TRGT2_INIT0_INTR1_Handler(void)
{
	u32 reg;
	DebugMsg("IPC Intr 1, flag 0x%x, addr 0x%x\r\n",
		clkc_get_m3_wakeup_flag(), clkc_get_m3_wakeup_addr());

	/* read register to clear the interrupt */
	reg = SOC_REG(A7DA_IPC_TRGT2_INIT0_1);
	/* mask compiler warning */
	reg = reg;
}

/* A7_NS to M3 Interrupt#2 Handler */
void INT_IPC_TRGT2_INIT1_INTR2_Handler(void)
{
	u32 reg;
	/* read register to clear the interrupt */
	reg = SOC_REG(A7DA_IPC_TRGT2_INIT1_2);
	reg = reg; /* remove complier warning */
	LOG("INT_IPC_TRGT2_INIT1_INTR2_Handler Unhandled!\r\n");
}

void INT_IPC_TRGT2_INIT3_INTR1_Handler(void)
{
	u32 reg;

	DebugMsg("INT_IPC_TRGT2_INIT3_INTR1_Handler\r\n");

	/* read register to clear the interrupt */
	reg = SOC_REG(A7DA_IPC_TRGT2_INIT3_1);
	reg = reg; /* remove complier warning */
	if (!kas_ipc_test_state) {
		DebugMsg("START KAS IPC TESTING...\r\n");
		SOC_REG(A7DA_IPC_TRGT3_INIT2_1) = 0x1;
		SOC_REG(A7DA_IPC_TRGT3_INIT2_2) = 0x1;
		kas_ipc_test_state++;
	} else {
		DebugMsg("KAS IPC TEST PASSED 1!\r\n");
	}
}

void INT_IPC_TRGT2_INIT3_INTR2_Handler(void)
{
	volatile u32 reg;

	DebugMsg("INT_IPC_TRGT2_INIT3_INTR2_Handler\r\n");

	/* read register to clear the interrupt */
	reg = SOC_REG(A7DA_IPC_TRGT2_INIT3_2);
	reg = reg; /* remove complier warning */
	if (kas_ipc_test_state) {
		DebugMsg("KAS IPC TEST PASSED 2!\r\n");
	}
}

static portBASE_TYPE ipccmd( char *pcWriteBuffer,
			size_t xWriteBufferLen,
			const char *pcCommandString )
{
	DebugMsg( "start m3-a7 ipc test\r\n" );

	/* Setup IPC interrupts' priority */
	NVIC_SetPriority(INT_IPC_TRGT2_INIT0_INTR1_IRQn, API_SAFE_INTR_PRIO_0);
	NVIC_SetPriority(INT_IPC_TRGT2_INIT1_INTR2_IRQn, API_SAFE_INTR_PRIO_0);

	/* enable ipc irq from m3 side */
	NVIC_EnableIRQ(INT_IPC_TRGT2_INIT0_INTR1_IRQn);
	NVIC_EnableIRQ(INT_IPC_TRGT2_INIT1_INTR2_IRQn);


	SOC_REG(A7DA_IPC_TRGT0_INIT2_1) = 0x1;
	vTaskDelay( 1 );
	SOC_REG(A7DA_IPC_TRGT0_INIT2_2) = 0x1;
	vTaskDelay( 1 );
	SOC_REG(A7DA_IPC_TRGT1_INIT2_1) = 0x1;
	vTaskDelay( 1 );
	SOC_REG(A7DA_IPC_TRGT1_INIT2_2) = 0x1;
	vTaskDelay( 1 );

	DebugMsg( "end m3-a7 ipc test\r\n" );

	return 0;
}

static portBASE_TYPE ipckascmd( char *pcWriteBuffer,
			size_t xWriteBufferLen,
			const char *pcCommandString )
{
	DebugMsg( "start m3-kas ipc test\r\n" );

	kas_ipc_test_state = 0;

	/* Setup IPC interrupts' priority */
	NVIC_SetPriority(INT_IPC_TRGT2_INIT3_INTR1_IRQn, API_SAFE_INTR_PRIO_0);
	NVIC_SetPriority(INT_IPC_TRGT2_INIT3_INTR2_IRQn, API_SAFE_INTR_PRIO_0);

	/* enable ipc irq in m3 side */
	NVIC_EnableIRQ(INT_IPC_TRGT2_INIT3_INTR1_IRQn);
	NVIC_EnableIRQ(INT_IPC_TRGT2_INIT3_INTR2_IRQn);

	prvSetupKas();

	DebugMsg( "end m3-kas ipc test\r\n" );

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

const CLI_Command_Definition_t ipckasParameter =
{
	"ipckas",
	"\r\nipckas <...>:\r\n",
	ipckascmd,
	0
};
const CLI_Command_Definition_t *P_IPCKAS_CLI_Parameter = &ipckasParameter;
