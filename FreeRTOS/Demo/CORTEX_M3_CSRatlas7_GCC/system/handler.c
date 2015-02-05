/******************************************************************************
 * handler.c - For system interrupt handlers
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#include "ctypes.h"
#include "debug.h"

#include "io.h"

void __get_registers_from_stack(u32 *p_fault_stack_addr)
{
	/*
	 * These are volatile to try and prevent the compiler/linker
	 * optimising them away as the variables never actually get used.
	 * If the debugger won't show the values of the variables, make
	 * them global my moving their declaration outside of this function.
	 */
	volatile u32 r0;
	volatile u32 r1;
	volatile u32 r2;
	volatile u32 r3;
	volatile u32 r12;
	volatile u32 lr; /* Link register. */
	volatile u32 pc; /* Program counter. */
	volatile u32 psr;/* Program status register. */

	r0 = p_fault_stack_addr[0];
	r1 = p_fault_stack_addr[1];
	r2 = p_fault_stack_addr[2];
	r3 = p_fault_stack_addr[3];

	r12 = p_fault_stack_addr[4];
	lr = p_fault_stack_addr[5];
	pc = p_fault_stack_addr[6];
	psr = p_fault_stack_addr[7];

	DebugMsg("\nHard fault handler, last pc is 0x%X\n"
		"\rr0 :0x%X r1:0x%X r2:0x%X r3 :0x%X\n",
		"\rr12:0x%X lr:0x%X pc:0x%X psr:0x%X\n",
		 pc, r0, r1, r2, r3, r12, lr, pc, psr);
	return;
}

void HardFault_Handler( void ) __attribute__( ( naked ) );
void HardFault_Handler(void)
{
    __asm volatile
    (
        " tst lr, #4                                                \n"
        " ite eq                                                    \n"
        " mrseq r0, msp                                             \n"
        " mrsne r0, psp                                             \n"
        " ldr r1, [r0, #24]                                         \n"
        " ldr r2, handler2_address_const                            \n"
        " bx r2                                                     \n"
        " handler2_address_const: .word __get_registers_from_stack  \n"
    );
}

/* Debug purpose */
void NMI_Handler(void)
{
	DebugMsg("NMI Handler");
}

void MemManage_Handler(void)
{
	DebugMsg("MemManage_Handler");
}

void UsageFault_Handler (void)
{
	DebugMsg("UsageFault_Handler");
}

void DebugMon_Handler(void)
{
	DebugMsg("DebugMon_Handler");
}

void BusFault_Handler(void)
{
	DebugMsg("BusFault_Handler");
}

