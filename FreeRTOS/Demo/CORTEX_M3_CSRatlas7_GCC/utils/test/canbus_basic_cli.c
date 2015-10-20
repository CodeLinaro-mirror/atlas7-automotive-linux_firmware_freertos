/*
 * canbus_basic_cli.c - basic cli command interface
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
#include "ctypes.h"
#include "debug.h"

#include "soc_pwrc.h"
#include "soc_iobridge.h"

#include "CANmod3.h"
#include "canbus.h"

#include "misclib.h"

static portBASE_TYPE prvCanBusTranMesCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1, *pcParameter2, *pcParameter3, *pcParameter4, *pcParameter5, *pcParameter6;
	BaseType_t xParameter1StringLength, xParameter2StringLength, xParameter3StringLength,
			xParameter4StringLength, xParameter5StringLength, xParameter6StringLength;
	uint32_t uxPort, uxMesgType, uxID, uxDataLen;
	uint32_t uxDataHigh, uxDataLow;
	CAN_MSGOBJECT xPacket;
	uint32_t uxRet;

	uxPort = uxMesgType = uxID = uxDataLen = uxDataHigh = uxDataLow = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	pcParameter2 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 2, &xParameter2StringLength );
	pcParameter3 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 3, &xParameter3StringLength );
	pcParameter4 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 4, &xParameter4StringLength );
	pcParameter5 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 5, &xParameter5StringLength );
	pcParameter6 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 6, &xParameter6StringLength );

	if( NULL == pcParameter1 && NULL == pcParameter2 )
		return 0;

	pcParameter1[ xParameter1StringLength ] = 0x00;
	uxPort = ( uint32_t )strtoul( pcParameter1, NULL, 0 );

	pcParameter2[ xParameter2StringLength ] = 0x00;
	uxMesgType = ( uint32_t )strtoul( pcParameter2, NULL, 0 );

	if( NULL != pcParameter3 )
	{
		pcParameter3[ xParameter3StringLength ] = 0x00;
		uxID = ( uint32_t )strtoul( pcParameter3, NULL, 0 );
	}

	if( NULL != pcParameter4 )
	{
		pcParameter4[ xParameter4StringLength ] = 0x00;
		uxDataLen = ( uint32_t )strtoul( pcParameter4, NULL, 0 );
	}

	if( NULL != pcParameter5 )
	{
		pcParameter5[ xParameter5StringLength ] = 0x00;
		uxDataHigh = ( uint32_t )strtoul( pcParameter5, NULL, 0 );
	}

	if( NULL != pcParameter6 )
	{
		pcParameter6[ xParameter6StringLength ] = 0x00;
		uxDataLow = ( uint32_t )strtoul( pcParameter6, NULL, 0 );
	}

	DebugMsg( "message port is %d, type is %d, id is %x, len is %d, data is 0x%x, 0x%x\r\n",
			uxPort, uxMesgType, uxID, uxDataLen, uxDataHigh, uxDataLow );

	if( uxMesgType == 0 )
		xPacket.rtr = 0;
	else
		xPacket.rtr = 1;

	if( uxID & 0x1ffff800)
		xPacket.ide = 1;
	else
		xPacket.ide = 0;
	xPacket.id = uxID;
	xPacket.dlc = uxDataLen;
	xPacket.dataHigh = uxDataHigh;
	xPacket.dataLow = uxDataLow;

	if( uxPort > CAN_PORT1 )
		uxPort = CAN_PORT1;

	uxRet = xCanSend( uxPort, &xPacket, 31, CAN_SEND_NORMAL );

	if ( CAN_OK != uxRet)
		DebugMsg( "send failed, ret is 0x%x \r\n", uxRet );

	return 0;
}

static portBASE_TYPE prvCanBusEnablePortCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1;
	BaseType_t xParameter1StringLength;
	uint32_t uxPort = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	if(NULL != pcParameter1)
	{
		pcParameter1[ xParameter1StringLength ] = 0x00;
		uxPort = ( uint32_t )strtoul( pcParameter1, NULL, 0 );
	}

	DebugMsg( "can enable port is %d\r\n", uxPort );

	xCanStart( uxPort, CANOP_MODE_NORMAL );

	return 0;
}

static portBASE_TYPE prvCanBusDisablePortCommand( char *pcWriteBuffer, size_t xWriteBufferLen, const char *pcCommandString )
{
	char *pcParameter1;
	BaseType_t xParameter1StringLength;
	uint32_t uxPort = 0;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );
	if(NULL != pcParameter1)
	{
		pcParameter1[ xParameter1StringLength ] = 0x00;
		uxPort = ( uint32_t )strtoul(pcParameter1, NULL, 0);
	}

	DebugMsg( "can disable port is %d\r\n", uxPort );

	xCanStop( uxPort );

	return 0;
}



static const CLI_Command_Definition_t xCanbusTranMesParameter =
{
	"can_tran_mes",
	"\r\ncan_tran_mes <port> <type> <ID> <length> <data1> <data2>\r\n \
	port: 0 - can0; 1 - can1 \r\n \
	type: 0 - data; 1 - remote\r\n",
	prvCanBusTranMesCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_TranMes_CLI_Parameter = &xCanbusTranMesParameter;

const CLI_Command_Definition_t xCanbusEnablePortParameter =
{
	"can_enable",
	"\r\ncan_enable <port_num>\r\n \
	port_num: 0 - CAN0, 1 - CAN1\r\n",
	prvCanBusEnablePortCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_EnablePort_CLI_Parameter = &xCanbusEnablePortParameter;


const CLI_Command_Definition_t xCanbusDisablePortParameter =
{
	"can_disable",
	"\r\ncan_disable <port_num>\r\n \
	port_num: 0 - CAN0, 1 - CAN1\r\n",
	prvCanBusDisablePortCommand,
	-1
};
const CLI_Command_Definition_t *P_CANBUS_DisablePort_CLI_Parameter = &xCanbusDisablePortParameter;
