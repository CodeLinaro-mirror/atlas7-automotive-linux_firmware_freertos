/*
 * main.c - The main function of Atlas7 Demo
 *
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
#include "queue.h"
#include "croutine.h"

/* Library include files. */
#include "soc_irq.h"
#include "core_cm3.h"

/* platform include files */
#include "io.h"
#include "utils.h"
#include "pm.h"
#include "qspi.h"
#include "canbus.h"

#include "soc_clkc.h"
#include "soc_timer.h"
#include "soc_uart.h"
#include "soc_gpio.h"
#include "soc_pwrc.h"
#include "soc_pwrc_retain.h"
#include "soc_iobridge.h"

#include "debug.h"

#if configINCLUDE_TRACE_RELATED_CLI_COMMANDS == 1
#include "trcUser.h"
#endif

#ifdef CONFIG_ENABLE_CANBUS_DEMO
#include "utils/test/canbus_demo_lib.h"
#endif

#ifdef __PIC_ENABLE__
#define RELOCATE_FLAG	( 0xFC << 24 )
#define RELOCATE_MASK	( 0xFF << 24 )
void vRelocateVectorTable( UBaseType_t uxPicOffset, UBaseType_t *pxVtbl, UBaseType_t uxTblSzInBytes )
{
	uint32_t uxIdx, uxTblSz;
	UBaseType_t *pxVectorEntry;

	uxTblSz = uxTblSzInBytes >> 2;
	for( uxIdx = 1; uxIdx < uxTblSz; uxIdx++ )
	{
		pxVectorEntry = pxVtbl + uxIdx;
		if( *pxVectorEntry != 0 )
		{
			*pxVectorEntry = ( *pxVectorEntry  & ~RELOCATE_MASK ) + uxPicOffset;
		}
	}
}

void vRelocateGlobalOffsetTable( UBaseType_t uxPicOffset, UBaseType_t *pxGotbl, UBaseType_t uxTblSzInBytes )
{
	uint32_t uxIdx, uxTblSz;
	UBaseType_t *pxGotEntry;

	uxTblSz = uxTblSzInBytes >> 2;
	for( uxIdx = 0; uxIdx < uxTblSz; uxIdx++ )
	{
		pxGotEntry = pxGotbl + uxIdx;
		if( (*pxGotEntry & RELOCATE_MASK ) == RELOCATE_FLAG )
		{
			*pxGotEntry = ( *pxGotEntry  & ~RELOCATE_MASK ) + uxPicOffset;
		}
	}
}

void vRelocateDataRel( UBaseType_t uxPicOffset, UBaseType_t *pxDataRel, UBaseType_t uxTblSzInBytes )
{
	uint32_t uxIdx, uxTblSz;
	UBaseType_t *pxDataEntry;

	uxTblSz = uxTblSzInBytes >> 2;
	for( uxIdx = 0; uxIdx < uxTblSz; uxIdx++ )
	{
		pxDataEntry = pxDataRel + uxIdx;
		if( (*pxDataEntry & RELOCATE_MASK ) == RELOCATE_FLAG )
		{
			*pxDataEntry = ( *pxDataEntry  & ~RELOCATE_MASK ) + uxPicOffset;
		}
	}
}
#endif


const static char *pcWakeSrcString[] = {
	"Cold", "Warm", "CAN", "Watchdog"
};
static uint32_t uxWakeSrc, uxBootMode;
void vCheckAndBoostIndepMode(void)
{

	uxWakeSrc = pm_check_wakeup_source();
	if( PM_WAKE_WARM_BOOT == uxWakeSrc || PM_WAKE_CAN == uxWakeSrc )
		return;

	uxBootMode = pm_check_boot_mode();
	if( PM_BOOT_INDEPENDENT == uxBootMode )
		vQspiBoost();
}

/*-----------------------------------------------------------*/
/* if configUSE_IDLE_HOOK == 1, IDLE will call this function*/
void vApplicationIdleHook( void )
{
#if configUSE_CO_ROUTINES == 1
	/* Only when configUSE_CO_ROUTINES == 1, The co-routines are
	executed in the idle task using the idle task hook. */
	for( ;; )
	{
		/* BUG: If you enable configUSE_CO_ROUTINE, but you hadn't
		created any CoRoutine, that means prvInitialiseCoRoutineLists()
		will not be called, it will cause vCoRoutineSchedule() halt
		at: prvCheckPendingReadyList() or prvCheckDelayedList(). */
		vCoRoutineSchedule();
	}
#endif
}

/*-----------------------------------------------------------*/
/* if configCHECK_FOR_STACK_OVERFLOW == 1, StackOverlow will call this function*/
void vApplicationStackOverflowHook( xTaskHandle pxTask, char *pcTaskName )
{
	( void ) pcTaskName;
	( void ) pxTask;

	/* Run time stack overflow checking is performed if
	configCHECK_FOR_STACK_OVERFLOW is defined to 1 or 2.  This hook
	function is called if a stack overflow is detected. */
	taskDISABLE_INTERRUPTS();
	DebugMsg("StackOverflow Taskname:%s\r\n", pcTaskName);
	for( ;; );
}

/*-----------------------------------------------------------*/
/* if configUSE_MALLOC_FAILED_HOOK == 1, Malloc Failed will call this function*/
void vApplicationMallocFailedHook( void )
{
	/* vApplicationMallocFailedHook() will only be called if
	configUSE_MALLOC_FAILED_HOOK is set to 1 in FreeRTOSConfig.h.  It is a hook
	function that will get called if a call to pvPortMalloc() fails.
	pvPortMalloc() is called internally by the kernel whenever a task, queue,
	timer or semaphore is created.  It is also called by various parts of the
	demo application.  If heap_1.c, heap_2.c or heap_4.c are used, then the
	size of the heap available to pvPortMalloc() is defined by
	configTOTAL_HEAP_SIZE in FreeRTOSConfig.h, and the xPortGetFreeHeapSize()
	API function can be used to query the size of free heap space that remains
	(although it does not provide information on how the remaining heap might
	be fragmented). */
	taskDISABLE_INTERRUPTS();
	DebugMsg("MallocFailed\r\n");
	for( ;; );
}

/*-----------------------------------------------------------*/
extern unsigned int Vectors;
/*-----------------------------------------------------------*/
static void vClkcCheckCa7ReadyFlagsTimeOut(void)
{
	uint32_t uxCount = 1000;
	while(SOC_REG(A7DA_CLKC_CLKC_SW_REG5) != BOOT_TEST_A7_READY)
	{
		if( uxCount-- == 0 )
			break;
		us_wait(1000);
	}
}

static void vHandshakeWithCa7( void )
{
	/* tell A7, M3 is ready */
	clkc_set_m3_ready_flags();
#if 1
	/* Wait A7 ready */
	vClkcCheckCa7ReadyFlagsTimeOut();
#endif
	/* clear flag register */
	clkc_clr_m3_ready_flags();
	clkc_clr_a7_ready_flags();
}

void prvSetupHardware( void )
{
	/* boost QSPI in independent mode */
	vCheckAndBoostIndepMode();

	/* IPC need this clk */
	clkc_enable_vdifm_nocr();

	/* OTP need this clk */
	clkc_enable_gnssm_io();

	/* IOCTOP & TIMER need this clk */
	clkc_enable_audmscm_io();

	/* enable ioc_top */
	clkc_enable_ioc_top_io();

	/* enable timer */
	clkc_enable_timer_io();

	/* Write Vector table to SCB */
	SCB->VTOR = (unsigned int)(&Vectors);

	/* set priority grouping */
	NVIC_SetPriorityGrouping(0x0);

	vHandshakeWithCa7();

	/* Enable IPC interrupt for PM */
	NVIC_SetPriority(INT_IPC_TRGT2_INIT0_INTR2_IRQn, API_SAFE_INTR_PRIO_0);
	NVIC_EnableIRQ(INT_IPC_TRGT2_INIT0_INTR2_IRQn);

	xGpioChipInitialize( eGpioRtcm );
	/* set it for lcdvip domain gpio test */
	//xGpioChipInitialize( eGpioVdifmLcdVip );
	xUartDeviceInitialize( UART0, UART_MODE_INTR, configCLI_BAUD_RATE, configSOC_IO_CLK );

#ifndef __PXP_ENABLE__
	/* Enable canbus wakeup */
	pm_enable_can_wakup( PM_CAN_WAKEUP_CONTROLLER0 );

	if( configCPU_CLOCK_HZ == 192000000 )
		vCanbusInitialize( CAN_PORT0, CAN_SPEED_48M_1M );
	else
		vCanbusInitialize( CAN_PORT0, CAN_SPEED_40M_1M );

	vCanbusInitialize( CAN_PORT1, CAN_SPEED_48M_1M );

#ifdef CONFIG_ENABLE_CANBUS_DEMO
	vCanbusDemoStart();
#endif

#endif	/* __PXP_ENABLE__ */
}

static void vChangeCpuClock192Mhz(void)
{
	volatile UINT32 uxRtcPllCtl, uxRtcPllCtlOld;

	uxRtcPllCtlOld = uxIoBridgeRead( A7DA_PWRC_RTC_PLL_CTRL );

#ifndef __ATLAS7_STEP_B__
	uxRtcPllCtl = uxRtcPllCtlOld;
	uxRtcPllCtl &= ( ~( 0x3FFF << 1 ) );
	uxRtcPllCtl |= ( 0x1404 << 1 ); /* 168MHZ */
	vIoBridgeWrite( A7DA_PWRC_RTC_PLL_CTRL, uxRtcPllCtl );
	uxRtcPllCtlOld = uxIoBridgeRead( A7DA_PWRC_RTC_PLL_CTRL );
	if( ( ( uxRtcPllCtlOld >> 1 ) & 0x3FFF ) != 0x1404 )
	{
		return;
	}

	uxRtcPllCtl = uxRtcPllCtlOld;
	uxRtcPllCtl &= ( ~( 0x3FFF << 1 ) );
	uxRtcPllCtl |= ( 0x14FB << 1 ); /* 176MHZ */
	vIoBridgeWrite( A7DA_PWRC_RTC_PLL_CTRL, uxRtcPllCtl );
	uxRtcPllCtlOld = uxIoBridgeRead( A7DA_PWRC_RTC_PLL_CTRL );
	if( ( ( uxRtcPllCtlOld >> 1 ) & 0x3FFF ) != 0x14FB )
	{
		return;
	}

	uxRtcPllCtl = uxRtcPllCtlOld;
	uxRtcPllCtl &= ( ~( 0x3FFF << 1 ) );
	uxRtcPllCtl |= ( 0x15EC << 1 ); /* 184MHZ */
	vIoBridgeWrite( A7DA_PWRC_RTC_PLL_CTRL, uxRtcPllCtl );
	uxRtcPllCtlOld = uxIoBridgeRead( A7DA_PWRC_RTC_PLL_CTRL );
	if( ( ( uxRtcPllCtlOld >> 1 ) & 0x3FFF ) != 0x15EC )
	{
		return;
	}
#endif

	uxRtcPllCtl = uxRtcPllCtlOld;
	uxRtcPllCtl &= ( ~( 0x3FFF << 1 ) );
	uxRtcPllCtl |= ( 0x16E0 << 1 ); /* 192MHZ */
	vIoBridgeWrite( A7DA_PWRC_RTC_PLL_CTRL, uxRtcPllCtl );
	uxRtcPllCtlOld = uxIoBridgeRead( A7DA_PWRC_RTC_PLL_CTRL );
	if( ( ( uxRtcPllCtlOld >> 1 ) & 0x3FFF ) != 0x16E0 )
	{
		return;
	}
}

extern unsigned int debugRecorderDataPtr;
void Main(void)
{
#if configINCLUDE_TRACE_RELATED_CLI_COMMANDS == 1
	vTraceInitTraceData();
#endif

	if( configCPU_CLOCK_HZ == 192000000 )
		vChangeCpuClock192Mhz();

	/* Setup the ports used by the demo and the clock. */
	prvSetupHardware();

#ifdef __PIC_ENABLE__
	DebugMsg("FreeRTOS-PIE main entry, %s boot, %s mode\r\n", pcWakeSrcString[uxWakeSrc], ( PM_BOOT_INDEPENDENT == uxBootMode ) ? "Independent" : "Dependent");
#else
	DebugMsg("FreeRTOS main entry, %s boot, %s mode\r\n", pcWakeSrcString[uxWakeSrc], ( PM_BOOT_INDEPENDENT == uxBootMode ) ? "Independent" : "Dependent");
#endif

	vTaskRemoteprocCreate();

	vUARTCommandConsoleStart( mainUART_COMMAND_CONSOLE_STACK_SIZE + 8,
				mainUART_COMMAND_CONSOLE_TASK_PRIORITY );
	vRegisterSampleCLICommands();

	/* Start the scheduler running the tasks and co-routines just created. */
	vTaskStartScheduler();

	/* Should not get here unless we did not have enough memory to start the
	scheduler. */
	while ( 1 );
}
