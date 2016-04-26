/*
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

	.syntax unified
	.cpu cortex-m3
	.fpu softvfp
	.thumb

	.section .text.Startup
	.align 1
	.type Reset_Handler, %function

	.equ PM_ARG_BOOT_ENTRY, 0x17E0FFC0

.extern vIcacheEnable
.extern vDcacheEnable
.extern vDcacheFlush

.extern memset
.extern memcpy
.extern Main

	# Default entry point
Reset_Handler:
	.global Reset_Handler

	# Dectect PIC execute address
	adr r9, Reset_Handler

	# save context for wake up
	ldr r0, =PM_ARG_BOOT_ENTRY
	str r9, [r0]

	# Set SP to temporary stack
	ldr sp, =_stack_top_addr_temp

#ifndef __M3_TINY_LOADER_USED__
    # that if enable I and D cache again, there may be issue
	# Enable ICache
	blx vIcacheEnable

#ifdef __ATLAS7_STEP_B__
	# Enable DCache
	blx vDcacheEnable
#endif
#endif

	# Set parameters for memset, stack grows from high to low
	ldr r0, =_stack_bottom_addr
	ldr r1, =0x0
	ldr r2, =_m3_stack_size
	blx memset

	# Set real stack pointer
	ldr sp, =_stack_top_addr

	# Clear left memory space
	ldr r0, =_stack_top_addr
	ldr r1, =0x0
	ldr r2, =_m3_memory_size
	ldr r3, =_m3_stack_size
	sub r2, r2, r3
	blx memset

	# Copy data section to memory
	ldr r0, =_data
	ldr r1, =_data_load_offset
	add r1,	r1, r9
	ldr r2, =_data_size
	blx memcpy

	# Copy retain section to retain memory
	ldr r0, =_retain
	ldr r1, =_retain_load_offset
	add r1,	r1, r9
	ldr r2, =_retain_size
	blx memcpy

#ifdef __PIC_ENABLE__

.extern vRelocateVectorTable
.extern vRelocateGlobalOffsetTable
.extern vRelocateDataRel
	# Copy vector table to relocated address
	ldr r0, =_m3_vector_table_addr
	ldr r1, =_vtbl_load_offset
	add r1,	r1, r9
	ldr r2, =_vtbl_size
	blx memcpy

	# Adjust vector table with PIC execute address
	mov r0, r9
	ldr r1, =_m3_vector_table_addr;
	ldr r2, =_vtbl_size
	blx vRelocateVectorTable

	# Copy global offset table to relocated address
	ldr r0, =_m3_got_table_addr
	ldr r1, =_gotbl_load_offset
	add r1,	r1, r9
	ldr r2, =_gotbl_size
	blx memcpy

	# Adjust global offset table with PIC execute address
	mov r0, r9
	ldr r1, =_m3_got_table_addr;
	ldr r2, =_gotbl_size
	blx vRelocateGlobalOffsetTable

	# Copy data.rel section to memory
	ldr r0, =_data_rel
	ldr r1, =_data_rel_load_offset
	add r1,	r1, r9
	ldr r2, =_data_rel_size
	blx memcpy

	# Adjust data.rel with PIC execute address
	mov r0, r9
	ldr r1, =_data_rel;
	ldr r2, =_data_rel_size
	blx vRelocateDataRel

	# Set Global offset table address to PIC register
	ldr r9, =_m3_got_table_addr
#endif

#ifdef __ATLAS7_STEP_B__
	# Flush Retain Section from Dcache to Memory for I-port access
	blx vDcacheFlush
#endif

	# Walkaround Cortex M3 Errata#838469
	dsb

	# Start working
	blx Main
	b .
	.size Reset_Handler, .-Reset_Handler

.extern xPortPendSVHandler
.extern xPortSysTickHandler
.extern vPortSVCHandler
.extern INT_TIMER_0_Handler
.extern INT_TIMER_1_Handler
.extern INT_TIMER_2_Handler
.extern INT_TIMER_3_Handler
.extern INT_TIMER_4_Handler
.extern INT_TIMER_5_Handler
.extern INT_TIMER_6_Handler
.extern INT_TIMER_7_Handler
.extern INT_TIMER_8_Handler
.extern INT_TIMER_9_Handler
.extern INT_TIMER_10_Handler
.extern INT_TIMER_11_Handler
.extern INT_SYSRTC_ALARM0_Handler
.extern INT_SYSRTC_ALARM1_Handler
.extern INT_IPC_TRGT2_INIT0_INTR1_Handler
.extern INT_IPC_TRGT2_INIT0_INTR2_Handler
.extern INT_IPC_TRGT2_INIT1_INTR1_Handler
.extern INT_IPC_TRGT2_INIT1_INTR2_Handler
.extern INT_IPC_TRGT2_INIT3_INTR1_Handler
.extern INT_IPC_TRGT2_INIT3_INTR2_Handler
.extern INT_UART0_Handler
.extern INT_UART1_Handler
.extern INT_UART2_Handler
.extern INT_UART3_Handler
.extern INT_UART4_Handler
.extern INT_UART5_Handler
.extern INT_UART6_Handler
.extern INT_CBUS0_Handler
.extern INT_CBUS1_Handler
.extern INT_GPIO_MEDIAM_0_Handler
.extern INT_GPIO_MEDIAM_1_Handler
.extern INT_GPIO_VDIFM_0_Handler
.extern INT_GPIO_VDIFM_1_Handler
.extern INT_GPIO_VDIFM_2_Handler
.extern INT_GPIO_VDIFM_3_Handler
.extern INT_GPIO_RTCM_Handler
.extern INT_TSCADC_Handler


	.section .Vector,"a",%progbits
	.align 7
	.globl Vector
	.globl Vectors
Vectors:
	.long	_stack_top_addr		/* Top of Stack */
	.long	Reset_Handler		/* Reset Handler */
	.long	NMI_Handler		/* NMI Handler */
	.long	HardFault_Handler	/* Hard Fault Handler */
	.long	MemManage_Handler	/* MPU Fault Handler */
	.long	BusFault_Handler	/* Bus Fault Handler */
	.long	UsageFault_Handler	/* Usage Fault Handler */
	.long	0			/* Reserved */
	.long	0			/* Reserved */
	.long	0			/* Reserved */
	.long	0			/* Reserved */
	.long	vPortSVCHandler		/* SVCall Handler */
	.long	DebugMon_Handler	/* Debug Monitor Handler */
	.long	0			/* Reserved */
	.long	xPortPendSVHandler	/* PendSV Handler */
	.long	xPortSysTickHandler	/* SysTick Handler */

	/* External interrupts */
	.long	INT_TIMER_0_Handler	/* 0 */
	.long	INT_TIMER_1_Handler	/* 1 */
	.long	INT_TIMER_2_Handler	/* 2 */
	.long	INT_I2S1_Handler	/* 3 */
	.long	INT_SPDIF_Handler	/* 4 */
	.long	INT_MEDIA_Handler	/* 5 */
	.long	INT_GRAPHIC_Handler	/* 6 */
	.long	INT_VSS_VITERBI_Handler	/* 7 */
	.long	INT_VSS_RD_DMAC_Handler	/* 8 */
	.long	INT_VSS_WR_DMAC_Handler	/* 9 */
	.long	INT_USB0_Handler	/* 10 */
	.long	INT_USB1_Handler	/* 11 */
	.long	INT_DMAC0_Handler	/* 12 */
	.long	INT_GPIO_MEDIAM_0_Handler	/* 13 */
	.long	INT_GPIO_MEDIAM_1_Handler	/* 14 */
	.long	INT_SPI0_Handler	/* 15 */
	.long	INT_SPI1_Handler	/* 16 */
	.long	INT_UART0_Handler	/* 17 */
	.long	INT_UART1_Handler	/* 18 */
	.long	INT_UART2_Handler	/* 19 */
	.long	INT_USP0_Handler	/* 20 */
	.long	INT_USP1_Handler	/* 21 */
	.long	INT_USP2_Handler	/* 22 */
	.long	INT_SDIO23_Handler	/* 23 */
	.long	INT_I2C0_Handler	/* 24 */
	.long	INT_I2C1_Handler	/* 25 */
	.long	INT_CC_SEC_Handler	/* 26 */
	.long	INT_CC_PUB_Handler	/* 27 */
	.long	INT_SYS2PCI_Handler	/* 28 */
	.long	INT_CPU_PMU_Handler	/* 29 */
	.long	INT_LCD0_Handler	/* 30 */
	.long	INT_VPP0_Handler	/* 31 */
	.long	INT_PWRC_Handler	/* 32 */
	.long	INT_TSC_Handler		/* 33 */
	.long	INT_TSCADC_Handler	/* 34 */
	.long	INT_AC97_Handler	/* 35 */
	.long	INT_ROM_Handler		/* 36 */
	.long	INT_SYS2PCI2_Handler	/* 37 */
	.long	INT_SDIO01_Handler	/* 38 */
	.long	INT_SDIO45_Handler	/* 39 */
	.long	INT_PCICOPY_Handler	/* 40 */
	.long	INT_NAND_Handler	/* 41 */
	.long	INT_SECURITY_Handler	/* 42 */
	.long	INT_GPIO_VDIFM_0_Handler	/* 43 */
	.long	INT_GPIO_VDIFM_1_Handler	/* 44 */
	.long	INT_GPIO_VDIFM_2_Handler	/* 45 */
	.long	INT_GPIO_VDIFM_3_Handler	/* 46 */
	.long	INT_GPIO_RTCM_Handler	/* 47 */
	.long	INT_PULSEC_Handler	/* 48 */
	.long	INT_TIMER_3_Handler	/* 49 */
	.long	INT_TIMER_4_Handler	/* 50 */
	.long	INT_TIMER_5_Handler	/* 51 */
	.long	INT_SYSRTC_ALARM0_Handler	/* 52 */
	.long	INT_SYSRTC_TIC_Handler	/* 53 */
	.long	INT_SYSRTC_ALARM1_Handler	/* 54 */
	.long	INT_DMAC2_Handler	/* 55 */
	.long	INT_DMAC3_Handler	/* 56 */
	.long	INT_A7CA_WRAP_Handler	/* 57 */
	.long	INT_TIMER_WATCHDOG_1ST_Handler	/* 58 */
	.long	INT_GMAC_SBD_Handler	/* 59 */
	.long	INT_IACC_Handler	/* 60 */
	.long	INT_G2D_Handler		/* 61 */
	.long	INT_LCD1_Handler	/* 62 */
	.long	INT_VIP1_Handler	/* 63 */
	.long	INT_LVDS_Handler	/* 64 */
	.long	INT_VPP1_Handler	/* 65 */
	.long	INT_UART3_Handler	/* 66 */
	.long	INT_CBUS0_Handler	/* 67 */
	.long	INT_CBUS1_Handler	/* 68 */
	.long	INT_UART4_Handler	/* 69 */
	.long	INT_GMAC_PMT_Handler	/* 70 */
	.long	INT_UART5_Handler	/* 71 */
	.long	INT_MEDIAE0_Handler	/* 72 */
	.long	INT_MEDIAE1_Handler	/* 73 */
	.long	INT_TIMER_6_Handler	/* 74 */
	.long	INT_TIMER_7_Handler	/* 75 */
	.long	INT_TIMER_8_Handler	/* 76 */
	.long	INT_TIMER_9_Handler	/* 77 */
	.long	INT_TIMER_10_Handler	/* 78 */
	.long	INT_TIMER_11_Handler	/* 79 */
	.long	INT_DMACN_USP0_Handler	/* 80 */
	.long	INT_DMAC_NAND_Handler	/* 81 */
	.long	INT_CPU_PMU1_Handler	/* 82 */
	.long	INT_CPU_AXIERRIRQ_Handler	/* 83 */
	.long	INT_DMACN_VIP1_Handler	/* 84 */
	.long	INT_AFECVDVIP0_Handler	/* 85 */
	.long	INT_DMAC0_SEC_Handler	/* 86 */
	.long	INT_DMAC2_SEC_Handler	/* 87 */
	.long	INT_DMAC3_SEC_Handler	/* 88 */
	.long	INT_DMAC4_SEC_Handler	/* 89 */
	.long	INT_LCD0_FRONT_Handler	/* 90 */
	.long	INT_LCD1_FRONT_Handler	/* 91 */
	.long	INT_M3_CTINTISR0_Handler	/* 92 */
	.long	INT_M3_CTINTISR1_Handler	/* 93 */
	.long	INT_ID_CPU_CTIIRQ0_Handler	/* 94 */
	.long	INT_ID_CPU_CTIIRQ1_Handler	/* 95 */
	.long	INT_DCU_Handler		/* 96 */
	.long	INT_NOCFIFO_Handler	/* 97 */
	.long	INT_SDIO67_Handler	/* 98 */
	.long	INT_DMAC4_Handler	/* 99 */
	.long	INT_UART6_Handler	/* 100 */
	.long	INT_USP3_Handler	/* 101 */
	.long	INT_NOC_AUDMSCM_INTR_Handler	/* 102 */
	.long	INT_NOC_BTM_INTR_Handler	/* 103 */
	.long	INT_NOC_CPUM_INTR_Handler	/* 104 */
	.long	INT_NOC_DDRM_INTR_Handler	/* 105 */
	.long	INT_NOC_GNSSM_INTR_Handler	/* 106 */
	.long	INT_NOC_GPUM_INTR_Handler	/* 107 */
	.long	INT_NOC_MEDIAM_INTR_Handler	/* 108 */
	.long	INT_NOC_RTCM_INTR_Handler	/* 109 */
	.long	INT_NOC_VDIFM_INTR_Handler	/* 110 */
	.long	INT_TIMER_M3_0_Handler	/* 111 */
	.long	INT_TIMER_M3_1_Handler	/* 112 */
	.long	INT_TIMER_M3_2_Handler	/* 113 */
	.long	INT_RESERVED5_Handler	/* 114 */
	.long	INT_RESERVED6_Handler	/* 115 */
	.long	INT_RESERVED7_Handler	/* 116 */
	.long	INT_RESERVED8_Handler	/* 117 */
	.long	INT_RESERVED9_Handler	/* 118 */
	.long	INT_RESERVED10_Handler	/* 119 */
	.long	INT_RESERVED11_Handler	/* 120 */
	.long	INT_RESERVED12_Handler	/* 121 */
	.long	INT_IPC_TRGT2_INIT0_INTR1_Handler	/* 122 */
	.long	INT_IPC_TRGT2_INIT1_INTR1_Handler	/* 123 */
	.long	INT_IPC_TRGT2_INIT3_INTR1_Handler	/* 124 */
	.long	INT_IPC_TRGT2_INIT0_INTR2_Handler	/* 125 */
	.long	INT_IPC_TRGT2_INIT1_INTR2_Handler	/* 126 */
	.long	INT_IPC_TRGT2_INIT3_INTR2_Handler	/* 127 */

    .extern vPortException
	.macro Exception_Handler handler_name
	.align 1
	.thumb_func
	.weak \handler_name
	.type \handler_name, %function
\handler_name :
	mrs     r0, ipsr /* r0 = dintno */
    bl vPortException
	.size \handler_name, . - \handler_name
	.endm

	.section .text.intr_handlers
	.align 1

	Exception_Handler NMI_Handler
	Exception_Handler HardFault_Handler
	Exception_Handler MemManage_Handler
	Exception_Handler BusFault_Handler
	Exception_Handler UsageFault_Handler
	Exception_Handler SVC_Handler
	Exception_Handler DebugMon_Handler
	Exception_Handler PendSV_Handler
	Exception_Handler SysTick_Handler
	Exception_Handler INT_TIMER_0_Handler			/* 0 */
	Exception_Handler INT_TIMER_1_Handler			/* 1 */
	Exception_Handler INT_TIMER_2_Handler			/* 2 */
	Exception_Handler INT_I2S1_Handler			/* 3 */
	Exception_Handler INT_SPDIF_Handler			/* 4 */
	Exception_Handler INT_MEDIA_Handler			/* 5 */
	Exception_Handler INT_GRAPHIC_Handler			/* 6 */
	Exception_Handler INT_VSS_VITERBI_Handler		/* 7 */
	Exception_Handler INT_VSS_RD_DMAC_Handler		/* 8 */
	Exception_Handler INT_VSS_WR_DMAC_Handler		/* 9 */
	Exception_Handler INT_USB0_Handler			/* 10 */
	Exception_Handler INT_USB1_Handler			/* 11 */
	Exception_Handler INT_DMAC0_Handler			/* 12 */
	Exception_Handler INT_GPIO_MEDIAM_0_Handler		/* 13 */
	Exception_Handler INT_GPIO_MEDIAM_1_Handler		/* 14 */
	Exception_Handler INT_SPI0_Handler			/* 15 */
	Exception_Handler INT_SPI1_Handler			/* 16 */
	Exception_Handler INT_UART0_Handler			/* 17 */
	Exception_Handler INT_UART1_Handler			/* 18 */
	Exception_Handler INT_UART2_Handler			/* 19 */
	Exception_Handler INT_USP0_Handler			/* 20 */
	Exception_Handler INT_USP1_Handler			/* 21 */
	Exception_Handler INT_USP2_Handler			/* 22 */
	Exception_Handler INT_SDIO23_Handler			/* 23 */
	Exception_Handler INT_I2C0_Handler			/* 24 */
	Exception_Handler INT_I2C1_Handler			/* 25 */
	Exception_Handler INT_CC_SEC_Handler			/* 26 */
	Exception_Handler INT_CC_PUB_Handler			/* 27 */
	Exception_Handler INT_SYS2PCI_Handler			/* 28 */
	Exception_Handler INT_CPU_PMU_Handler			/* 29 */
	Exception_Handler INT_LCD0_Handler			/* 30 */
	Exception_Handler INT_VPP0_Handler			/* 31 */
	Exception_Handler INT_PWRC_Handler			/* 32 */
	Exception_Handler INT_TSC_Handler			/* 33 */
	Exception_Handler INT_TSCADC_Handler			/* 34 */
	Exception_Handler INT_AC97_Handler			/* 35 */
	Exception_Handler INT_ROM_Handler			/* 36 */
	Exception_Handler INT_SYS2PCI2_Handler			/* 37 */
	Exception_Handler INT_SDIO01_Handler			/* 38 */
	Exception_Handler INT_SDIO45_Handler			/* 39 */
	Exception_Handler INT_PCICOPY_Handler			/* 40 */
	Exception_Handler INT_NAND_Handler			/* 41 */
	Exception_Handler INT_SECURITY_Handler			/* 42 */
	Exception_Handler INT_GPIO_VDIFM_0_Handler		/* 43 */
	Exception_Handler INT_GPIO_VDIFM_1_Handler		/* 44 */
	Exception_Handler INT_GPIO_VDIFM_2_Handler		/* 45 */
	Exception_Handler INT_GPIO_VDIFM_3_Handler		/* 46 */
	Exception_Handler INT_GPIO_RTCM_Handler			/* 47 */
	Exception_Handler INT_PULSEC_Handler			/* 48 */
	Exception_Handler INT_TIMER_3_Handler			/* 49 */
	Exception_Handler INT_TIMER_4_Handler			/* 50 */
	Exception_Handler INT_TIMER_5_Handler			/* 51 */
	Exception_Handler INT_SYSRTC_ALARM0_Handler		/* 52 */
	Exception_Handler INT_SYSRTC_TIC_Handler		/* 53 */
	Exception_Handler INT_SYSRTC_ALARM1_Handler		/* 54 */
	Exception_Handler INT_DMAC2_Handler			/* 55 */
	Exception_Handler INT_DMAC3_Handler			/* 56 */
	Exception_Handler INT_A7CA_WRAP_Handler			/* 57 */
	Exception_Handler INT_TIMER_WATCHDOG_1ST_Handler			/* 58 */
	Exception_Handler INT_GMAC_SBD_Handler			/* 59 */
	Exception_Handler INT_IACC_Handler			/* 60 */
	Exception_Handler INT_G2D_Handler			/* 61 */
	Exception_Handler INT_LCD1_Handler			/* 62 */
	Exception_Handler INT_VIP1_Handler			/* 63 */
	Exception_Handler INT_LVDS_Handler			/* 64 */
	Exception_Handler INT_VPP1_Handler			/* 65 */
	Exception_Handler INT_UART3_Handler			/* 66 */
	Exception_Handler INT_CBUS0_Handler			/* 67 */
	Exception_Handler INT_CBUS1_Handler			/* 68 */
	Exception_Handler INT_UART4_Handler			/* 69 */
	Exception_Handler INT_GMAC_PMT_Handler			/* 70 */
	Exception_Handler INT_UART5_Handler			/* 71 */
	Exception_Handler INT_MEDIAE0_Handler			/* 72 */
	Exception_Handler INT_MEDIAE1_Handler			/* 73 */
	Exception_Handler INT_TIMER_6_Handler			/* 74 */
	Exception_Handler INT_TIMER_7_Handler			/* 75 */
	Exception_Handler INT_TIMER_8_Handler			/* 76 */
	Exception_Handler INT_TIMER_9_Handler			/* 77 */
	Exception_Handler INT_TIMER_10_Handler			/* 78 */
	Exception_Handler INT_TIMER_11_Handler			/* 79 */
	Exception_Handler INT_DMACN_USP0_Handler		/* 80 */
	Exception_Handler INT_DMAC_NAND_Handler			/* 81 */
	Exception_Handler INT_CPU_PMU1_Handler			/* 82 */
	Exception_Handler INT_CPU_AXIERRIRQ_Handler		/* 83 */
	Exception_Handler INT_DMACN_VIP1_Handler		/* 84 */
	Exception_Handler INT_AFECVDVIP0_Handler		/* 85 */
	Exception_Handler INT_DMAC0_SEC_Handler			/* 86 */
	Exception_Handler INT_DMAC2_SEC_Handler			/* 87 */
	Exception_Handler INT_DMAC3_SEC_Handler			/* 88 */
	Exception_Handler INT_DMAC4_SEC_Handler			/* 89 */
	Exception_Handler INT_LCD0_FRONT_Handler		/* 90 */
	Exception_Handler INT_LCD1_FRONT_Handler		/* 91 */
	Exception_Handler INT_M3_CTINTISR0_Handler		/* 92 */
	Exception_Handler INT_M3_CTINTISR1_Handler		/* 93 */
	Exception_Handler INT_ID_CPU_CTIIRQ0_Handler		/* 94 */
	Exception_Handler INT_ID_CPU_CTIIRQ1_Handler		/* 95 */
	Exception_Handler INT_DCU_Handler			/* 96 */
	Exception_Handler INT_NOCFIFO_Handler			/* 97 */
	Exception_Handler INT_SDIO67_Handler			/* 98 */
	Exception_Handler INT_DMAC4_Handler			/* 99 */
	Exception_Handler INT_UART6_Handler			/* 100 */
	Exception_Handler INT_USP3_Handler			/* 101 */
	Exception_Handler INT_NOC_AUDMSCM_INTR_Handler		/* 102 */
	Exception_Handler INT_NOC_BTM_INTR_Handler		/* 103 */
	Exception_Handler INT_NOC_CPUM_INTR_Handler		/* 104 */
	Exception_Handler INT_NOC_DDRM_INTR_Handler		/* 105 */
	Exception_Handler INT_NOC_GNSSM_INTR_Handler		/* 106 */
	Exception_Handler INT_NOC_GPUM_INTR_Handler		/* 107 */
	Exception_Handler INT_NOC_MEDIAM_INTR_Handler		/* 108 */
	Exception_Handler INT_NOC_RTCM_INTR_Handler		/* 109 */
	Exception_Handler INT_NOC_VDIFM_INTR_Handler		/* 110 */
	Exception_Handler INT_TIMER_M3_0_Handler			/* 111 */
	Exception_Handler INT_TIMER_M3_1_Handler			/* 112 */
	Exception_Handler INT_TIMER_M3_2_Handler			/* 113 */
	Exception_Handler INT_RESERVED5_Handler			/* 114 */
	Exception_Handler INT_RESERVED6_Handler			/* 115 */
	Exception_Handler INT_RESERVED7_Handler			/* 116 */
	Exception_Handler INT_RESERVED8_Handler			/* 117 */
	Exception_Handler INT_RESERVED9_Handler			/* 118 */
	Exception_Handler INT_RESERVED10_Handler		/* 119 */
	Exception_Handler INT_RESERVED11_Handler		/* 120 */
	Exception_Handler INT_RESERVED12_Handler		/* 121 */
	Exception_Handler INT_IPC_TRGT2_INIT0_INTR1_Handler	/* 122 */
	Exception_Handler INT_IPC_TRGT2_INIT1_INTR1_Handler	/* 123 */
	Exception_Handler INT_IPC_TRGT2_INIT3_INTR1_Handler	/* 124 */
	Exception_Handler INT_IPC_TRGT2_INIT0_INTR2_Handler	/* 125 */
	Exception_Handler INT_IPC_TRGT2_INIT1_INTR2_Handler	/* 126 */
	Exception_Handler INT_IPC_TRGT2_INIT3_INTR2_Handler	/* 127 */

	.section .retain
	.align 2
	.type    Irq_Restore, %function
	.global  Irq_Restore

Irq_Restore:
	mrs r1, primask
	msr primask, r0
	mov r0, r1
	bx  lr

	.section .retain
	.align 2
	.type    Irq_Save, %function
	.global  Irq_Save

Irq_Save:
	mrs r0, primask
	ldr r1, = 0x1
	msr primask, r1
	bx  lr

	.end
