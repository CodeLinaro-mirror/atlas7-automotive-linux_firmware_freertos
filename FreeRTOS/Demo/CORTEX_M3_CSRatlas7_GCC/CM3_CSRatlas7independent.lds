/******************************************************************************
#
# RTOSDemo_indep.lds - independent linker script
#
# Copyright (c) 2014 Cambridge Silicon Radio Limited, a CSR plc group company
#
# Software License Agreement
#
# THIS SOFTWARE IS PROVIDED "AS IS".  NO WARRANTIES, WHETHER EXPRESS, IMPLIED
# OR STATUTORY, INCLUDING, BUT NOT LIMITED TO, IMPLIED WARRANTIES OF
# MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE APPLY TO THIS SOFTWARE.
# CSR SHALL NOT, IN ANY CIRCUMSTANCES, BE LIABLE FOR SPECIAL, INCIDENTAL, OR
# CONSEQUENTIAL DAMAGES, FOR ANY REASON WHATSOEVER.
#
#
#*****************************************************************************/
MEMORY
{
	FLASH (rx) : ORIGIN = 0x18000218, LENGTH = 128K
	SPRAM (rwx) : ORIGIN = 0x17e00000, LENGTH = 32K
	RETAIN (rwx) : ORIGIN = 0x17e08000, LENGTH = 32K
	TRACEM (rw) : ORIGIN = 0x0fec0000, LENGTH = 256K
}

INCLUDE common.lds
