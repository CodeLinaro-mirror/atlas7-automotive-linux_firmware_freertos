/*
 * qspi_test.c - util for QSPI test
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
#include "semphr.h"

/* FreeRTOS+CLI includes. */
#include "FreeRTOS_CLI.h"

/* Library include files. */
#include "soc_qspi.h"
#include "soc_ioc.h"
#include "debug.h"
#include "misclib.h"

#include "qspi.h"
#include "qspi_test_xip.h"


static portBASE_TYPE prvQspiXipTestCommand( char *pcWriteBuffer,
		size_t xWriteBufferLen, const char *pcCommandString )
{
	xTaskCreate( vQspiXipTestStart, 0, configMINIMAL_STACK_SIZE + 128,
		NULL, tskIDLE_PRIORITY + 1 , NULL );
	return 0;
}

static portBASE_TYPE prvQspiInitCommand( char *pcWriteBuffer,
		size_t xWriteBufferLen, const char *pcCommandString )
{
	vQspiInit();
	return 0;
}

enum {
	DPM_LEAVE = 0,
	DPM_ENTER,
};
static portBASE_TYPE prvQspiDpmTestCommand( char *pcWriteBuffer,
		size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1;
	BaseType_t xParameter1StringLength;
	uint32_t type = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString,
				1, &xParameter1StringLength );
	if( NULL != pcParameter1 )
	{
		pcParameter1[ xParameter1StringLength ] = 0x00;
		type = ( uint32_t )strtoul( pcParameter1, NULL, 0 );
	}

	DebugMsg( "qspi %s dmp mode.\r\n", type == 0? "leave":"enter" );

	if( type == DPM_LEAVE )
		vQspiLeaveDpm();
	else
	{
		vQspiEnterDpm();
	}
	return 0;
}

static portBASE_TYPE prvQspiDpmPrintStatusCommand( char *pcWriteBuffer,
		size_t xWriteBufferLen, const char *pcCommandString )
{
	DebugMsg( "qspi status reg is 0x%x \r\n", (UINT32)SOC_REG(A7DA_QSPI_STAT) );
	/*DebugMsg( "qspi ctrl reg is 0x%x \r\n", (UINT32)SOC_REG(A7DA_QSPI_CTRL) );*/
	return 0;
}

const CLI_Command_Definition_t xQspiXipTestParameter =
{
	"qspi_xip",
	"\r\nqspi_xip\r\n",
	prvQspiXipTestCommand,
	-1
};

const CLI_Command_Definition_t *P_QSPI_XIPTest_CLI_Parameter = &xQspiXipTestParameter;
const CLI_Command_Definition_t xQspiInitParameter =
{
	"qspi_init",
	"\r\nqspi_init\r\n",
	prvQspiInitCommand,
	-1
};
const CLI_Command_Definition_t *P_QSPI_INIT_CLI_Parameter = &xQspiInitParameter;

const CLI_Command_Definition_t xQspiDpmTestParameter =
{
	"qspi_dpm",
	"\r\nqspi_dpm <type>\r\n \
	type: 0 - leave; 1 - enter\r\n",
	prvQspiDpmTestCommand,
	-1
};
const CLI_Command_Definition_t *P_QSPI_DpmTest_CLI_Parameter = &xQspiDpmTestParameter;

const CLI_Command_Definition_t xQspiDpmPrintStatusParameter =
{
	"qspi_print",
	"\r\nqspi_print: print out the status register.\r\n",
	prvQspiDpmPrintStatusCommand,
	0
};
const CLI_Command_Definition_t *P_QSPI_DpmPrintStatus_CLI_Parameter = &xQspiDpmPrintStatusParameter;
