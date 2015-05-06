/******************************************************************************
 * virtio_can_test.c - Util to test Virtio CAN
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
#include "misclib.h"
#include "canbus.h"

extern int virtio_can_send_frame(u32 chn, void *data, bool wait);

extern void virtio_can_show_statistic(void);
static portBASE_TYPE vcancmd( char *pcWriteBuffer,
			size_t xWriteBufferLen,
			const char *pcCommandString )
{
	CAN_MSGOBJECT cmsg;
	char *pcParameter1;
	BaseType_t xParameter1StringLength;
	uint32_t count, idx;

	DebugMsg( "START VIRTIO CAN test\r\n" );
	virtio_can_show_statistic();

	pcParameter1 = (char *)FreeRTOS_CLIGetParameter( pcCommandString,
						1, &xParameter1StringLength);
	if(NULL == pcParameter1)
		return 0;

	pcParameter1[ xParameter1StringLength ] = 0x00;
	count = (uint32_t)strtoul(pcParameter1, NULL, 10);

	for (idx = 0; idx < count; idx++) {
		cmsg.ide = true;
		cmsg.rtr = true;
		cmsg.id = 0x7AB;
		cmsg.dlc = 8;
		cmsg.dataHigh = 0xAABB1981;
		cmsg.dataLow = 0xCCDD6398;

		virtio_can_send_frame(3, &cmsg, true);
	}
	DebugMsg( "FINISH VIRTIO CAN test\r\n" );

	return 0;
}

const CLI_Command_Definition_t vcanParameter =
{
	"vcan",
	"\r\nvcan <count>\r\n",
	vcancmd,
	-1
};
const CLI_Command_Definition_t *P_VCAN_CLI_Parameter = &vcanParameter;
