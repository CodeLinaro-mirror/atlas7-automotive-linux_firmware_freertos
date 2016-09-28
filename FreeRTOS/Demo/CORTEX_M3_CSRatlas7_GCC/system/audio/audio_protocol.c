/*
 * Copyright (c) 2016, The Linux Foundation. All rights reserved.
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
#include "FreeRTOS_CLI.h"
#include "ctypes.h"
#include "debug.h"
#include "soc_irq.h"
#include "misclib.h"
#include "core_cm3.h"
#include "system/rpmsg/rpmsg.h"
#include "audio_protocol.h"
#include "kalimba_ipc.h"
#include "kalimba.h"
#include "buffer.h"
#include "errno.h"
#include "kcm/kasobj.h"
#include "kcm/kcm.h"

#include <soc_cache.h>
#include <soc_mem.h>
#include <soc_clkc.h>
#include "iacc.h"
#include "io.h"

#define _A7DA_DMAC3_BASE					0x10D60000
#define A7DA_DMAC3_DMA_INT_OWNER_REG0		(_A7DA_DMAC3_BASE + 0x164)
#define A7DA_DMAC3_DMA_INT_OWNER_REG1		(_A7DA_DMAC3_BASE + 0x168)

#define MSG_START_STREAM			0x00000001
#define MSG_STOP_STREAM				0x00000002
#define MSG_OPERATOR_CFG			0x00000003
#define MSG_PS_ADDR_SET				0x00000004
#define MSG_PS_UPDATE				0x00000005
#define MSG_DATA_PRODUCED			0x00000006
#define MSG_DATA_CONSUMED			0x00000007
#define MSG_AUDIO_CODEC_SET			0x00000008
#define MSG_GET_AUDIO_CODEC_VOL_RANGE		0x00000009
#define MSG_AUDIO_CODEC_VOL_SET			0x0000000A
#define MSG_DSP_COMMAND				0x0000000B
#define MSG_LICENSE_REQ				0x0000000C
#define MSG_LICENSE_RESP			0x0000000D
#define MSG_DRAM_ALLOCATION_REQ			0x0000000E
#define MSG_DRAM_ALLOCATION_RESP		0x0000000F
#define MSG_DRAM_FREE_REQ			0x00000010
#define MSG_DRAM_FREE_RESP			0x00000011
#define MSG_OP_OBJ_REQ				0x00000012
#define MSG_OP_OBJ_RESP				0x00000013
#define MSG_CTRL_REQ				0x00000014
#define MSG_CTRL_RESP				0x00000015

#define MSG_NEED_ACK				0x1
#define MSG_NEED_RSP				0x2

static struct rpmsg_device *audio_rpdev;

static void set_dmac_owner(int ch)
{
	if (ch > 15)
		return;
	if (ch < 10)
		REG_UPDATE_BITS(A7DA_DMAC3_DMA_INT_OWNER_REG0, 7 << (ch * 3),
				3 << (ch * 3));
	else
		REG_UPDATE_BITS(A7DA_DMAC3_DMA_INT_OWNER_REG1, 7 << ((ch  - 10)* 3),
				3 << ((ch - 10) * 3));
}

static void stop_stream(u32 stream)
{

	if (stream >= MAX_STREAMS) {
		LOG(
				"Max support streams range is from 0 to %d, the require stream is %d\n",
				MAX_STREAMS - 1, stream);
		return;
	}

	struct kasobj_fe *obj_fe = kcm_find_fe(stream);
	DebugMsg("%s stream = %d obj_fe = 0x%x\r\n",__func__, stream,obj_fe);

	struct kcm_chain *chain = kasobj_find_chain_by_fe(obj_fe);

	if (chain) {
		DebugMsg("%s chain = 0x%x \r\n",__func__, chain);
		kcm_stop_chain(chain);
		kcm_put_chain(chain);
	}
}

void start_stream(u32 stream, u32 rate, u32 channels, u32 buff_addr,
		u32 buff_bytes, u32 period_bytes)
{
	//DebugMsg("%s enter \r\n",__func__);
	struct kasobj_fe *obj_fe = kcm_find_fe(stream);
	DebugMsg("%s stream = %d obj_fe = 0x%x\r\n",__func__, stream,obj_fe);


	if (stream >= MAX_STREAMS) {
		LOG("Max support streams range is from 0 to %d, the require stream is %d\n",
				MAX_STREAMS - 1, stream);
		return;
	}
	struct kcm_chain *chain = kcm_prepare_chain(obj_fe, obj_fe->db->playback, channels);

	if (IS_ERR(chain))
	{
		DebugMsg("%s chain error \r\n",__func__);
		return;
	}

	struct kasobj_param kasparam;

	kasparam.rate = rate;
	kasparam.channels = channels;
	kasparam.period_size = period_bytes / 4;
	kasparam.format = KCM_FORMAT_S16_LE;
	kasparam.ep_handle_pa = buff_addr;
	kasparam.buffer_bytes = buff_bytes;

	int ret = kcm_get_chain(chain, &kasparam);
	if (ret)
		DebugMsg("%s kcm_get_chain error \r\n",__func__);

	SOC_REG (A7DA_CLKC_AUDIO_DMAC3_LEAF_CLK_EN_SET) = BIT0;
	set_dmac_owner(7);
	set_dmac_owner(8);
	set_dmac_owner(3);
	set_dmac_owner(9);

	kcm_start_chain(chain);

	//DebugMsg("%s ep_id = %x \r\n",__func__, obj_fe[0].ep_id[0]);
	kalimba_data_produced(obj_fe->ep_id[0]);
}

void data_produced(u32 stream, u32 pos)
{

}

void send_op_obj(u32 *op_name, u32 len)
{
	static u32 msg[2];
	static char name[33];

	if (!audio_rpdev) {
		DebugMsg("Audio IPC: send OP OBJ, rpdev is NULL !\r\n");
		return;
	}
	if (!op_name || len < 1) {
		DebugMsg("Audio IPC: send OP OBJ, invalid OP name !\r\n");
		return;
	}
	strncpy(name, (char *)op_name, len);
	name[len] = '\0';
	msg[0] = MSG_OP_OBJ_RESP;
	msg[1] = (u32)kasobj_find_obj(name, kasobj_type_op);
	DebugMsg("Audio IPC: op-m3 %s 0x%x\r\n", name, msg[1]);
	rpmsg_send(audio_rpdev, (void *)msg, 2 * sizeof(u32));
}

void op_ctrl_rsp(int put, void *op_obj, u32 ctrl_id, u32 value_id, u32 value)
{
	static u32 msg[2];

	if (!audio_rpdev) {
		DebugMsg("Audio IPC: OP ctrl response, rpdev is NULL !\r\n");
		return;
	}
	if (!op_obj) {
		DebugMsg("Audio IPC: OP ctrl response, OP OBJ is NULL !\r\n");
		return;
	}
	msg[0] = MSG_CTRL_RESP;
	msg[1] = kasobj_handle_op_ctrl(op_obj, put, ctrl_id, value_id, value);
	rpmsg_send(audio_rpdev, (void *)msg, 2 * sizeof(u32));
}

int process_audio_msg(u32 msg_id, void *data, int msg_len, void *resp)
{

	u32 *msg = (u32 *)data;
	u32 need_ack_rsp;
	u32 dsp_cmd_payload_size;
	u16 *dsp_cmd_payload;

	switch (msg_id) {
	case MSG_START_STREAM:
		start_stream(msg[0], msg[1], msg[2], msg[3], msg[4], msg[5]);
		break;
	case MSG_STOP_STREAM:
		stop_stream(msg[0]);
		break;
	case MSG_OPERATOR_CFG:
		break;
	case MSG_PS_ADDR_SET:
		kalimba_set_ps_region_addr(msg[0]);
		break;
	case MSG_DATA_PRODUCED:
		data_produced(msg[0], msg[1]);
		break;
	case MSG_DATA_CONSUMED:
		break;
	case MSG_AUDIO_CODEC_SET:
		break;
	case MSG_GET_AUDIO_CODEC_VOL_RANGE:
		break;
	case MSG_AUDIO_CODEC_VOL_SET:
		break;
	case MSG_LICENSE_RESP:
		kalimba_license_resp_send((u16 *)&msg[1], msg[0]);
		break;
	case MSG_DRAM_ALLOCATION_RESP:
		kalimba_dram_allocation_rsp_send(msg[0]);
		break;
	case MSG_DRAM_FREE_RESP:
		kalimba_dram_free_rsp_send();
		break;
	case MSG_DSP_COMMAND:
		need_ack_rsp = msg[0];
		dsp_cmd_payload_size = msg[1] / sizeof (u16);
		dsp_cmd_payload = (u16 *)(&msg[2]);
#if 0
		DebugMsg("DSP CMD: ");
		for (i = 0; i < dsp_cmd_payload_size; i++)
			DebugMsg("%04x ", dsp_cmd_payload[i]);

		DebugMsg("\n");MSG_PS_UPDATE
#endif

		ipc_send_msg(dsp_cmd_payload, dsp_cmd_payload_size, need_ack_rsp,
				resp);

		if (need_ack_rsp & MSG_NEED_RSP)
			return 1;
		break;
	case MSG_OP_OBJ_REQ:
		send_op_obj(&msg[1], msg[0]);
		break;
	case MSG_CTRL_REQ:
		op_ctrl_rsp(msg[0], (void *)msg[1], msg[2], msg[3], msg[4]);
		break;
	default:
		DebugMsg("%s: invaild audio message id: %d\n", __func__, msg_id);
		break;
	}
	return 0;
}

#define DSP_REQ_DATA_BYTES	22

u32 to_linux_msg[3 + (DSP_REQ_DATA_BYTES + 3) / sizeof(u32)];

void kalimba_msg_to_m3_handler(u16 *msg)
{
	u32 msg_len = 0;

	switch (msg[0]) {
	case DATA_PRODUCED:
		to_linux_msg[0] = MSG_DATA_PRODUCED;
		to_linux_msg[1] = kasobj_find_dev_id_by_ep(msg[2]);
		to_linux_msg[2] = (msg[3] << 16 | msg[4]) * 4;
		msg_len = 3 * sizeof(u32);
		break;
	case DATA_CONSUMED:
		to_linux_msg[0] = MSG_DATA_CONSUMED;
		to_linux_msg[1] = kasobj_find_dev_id_by_ep(msg[2]);
		to_linux_msg[2] = (msg[3] << 16 | msg[4]) * 4;
		msg_len = 3 * sizeof(u32);
		break;
	case PS_FLUSH_REQ:
		to_linux_msg[0] = MSG_PS_UPDATE;
		msg_len = sizeof(u32);
		break;
	case KASCMD_SIGNAL_ID_LICENCE_CHECK_REQ:
		to_linux_msg[0] = MSG_LICENSE_REQ;
		to_linux_msg[1] = DSP_REQ_DATA_BYTES;
		memcpy(&to_linux_msg[2], &msg[1], DSP_REQ_DATA_BYTES);
		msg_len = 2 * sizeof(u32) + DSP_REQ_DATA_BYTES;
		break;
	case DRAM_ALLOCATION_REQ:
		to_linux_msg[0] = MSG_DRAM_ALLOCATION_REQ;
		to_linux_msg[1] = (u32)msg[2] * 4;
		msg_len = 2 * sizeof(u32);
		break;
	case DRAM_FREE_REQ:
		to_linux_msg[0] = MSG_DRAM_FREE_REQ;
		to_linux_msg[1] = (msg[2] & 0xffff) | (msg[3] << 16);
		msg_len = 2 * sizeof(u32);
		break;
	default:
		break;
	}

	if (msg_len > 0)
		rpmsg_send(audio_rpdev, (void *)to_linux_msg, msg_len);
}

struct cmd_result {
	u32 cmd_result_id;
	u32 cmd_result_bytes;
	u16 resp[64];
};

static void __rpmsg_audio_protocol_cb(struct rpmsg_device *rpdev,
			void *data, int len, u32 src)
{
	struct cmd_result cmd_result;
	u32 msg_id = ((u32 *)data)[0];

	if (len == 4 && msg_id== 0xffffffff) {
		/* Get the address of source, the linux should send a sync signal to ensure the rpmsg audio connection has worked. */
		rpdev->remote = src;
		return;
	}
	len -= 4;
	data += 4;

	if (process_audio_msg(msg_id, data, len , cmd_result.resp)) {
		cmd_result.cmd_result_id = msg_id | 0x10000000;
		cmd_result.cmd_result_bytes = (cmd_result.resp[1] + 2) * 2;
		rpmsg_sendto(rpdev,  &cmd_result, cmd_result.cmd_result_bytes + 8, src);
	}
}

void audio_protocol_init(void)
{
	buffer_init();
	audio_rpdev = rpmsg_create_device("rpmsg-audio",
			__rpmsg_audio_protocol_cb,
					0x1234, RPMSG_ADDR_ANY);
}


static portBASE_TYPE audio_pipe_test( char *pcWriteBuffer,
			size_t xWriteBufferLen,
			const char *pcCommandString )
{
	start_stream(0, 48000, 4, 0x40900000, 230400, 5760);
	return 0;
}

const CLI_Command_Definition_t audio_pipe_testParameter =
{
	"audio_pipe_test",
	"\r\naudio_pipe_test\r\n",
	audio_pipe_test,
	0
};
const CLI_Command_Definition_t *P_KALIMBA_AUDIO_PIPE_TEST_CLI_Parameter =
		&audio_pipe_testParameter;

static portBASE_TYPE ps_update( char *pcWriteBuffer,
			size_t xWriteBufferLen,
			const char *pcCommandString )
{
	u32 msg = MSG_PS_UPDATE;

	rpmsg_send(audio_rpdev, (void *)&msg, sizeof(u32));
	return 0;
}

const CLI_Command_Definition_t ps_updateParameter =
{
	"ps_update",
	"\r\nps_update\r\n",
	ps_update,
	0
};
const CLI_Command_Definition_t *P_KALIMBA_PS_UPDATE_CLI_Parameter =
		&ps_updateParameter;

static u16 lic_req_data[] = {
		0xb9ec, 0xefa6, 0x44db,
		0xcf11, 0x5a9e, 0x1220, 0xf74b,
		0xca12, 0x4207, 0xf02f, 0x7aac
};

static portBASE_TYPE lic_ctrl_test( char *pcWriteBuffer,
			size_t xWriteBufferLen,
			const char *pcCommandString )
{
	to_linux_msg[0] = MSG_LICENSE_REQ;
	to_linux_msg[1] = DSP_REQ_DATA_BYTES;

	memcpy(&to_linux_msg[2], lic_req_data , DSP_REQ_DATA_BYTES);
	rpmsg_send(audio_rpdev, (void *)to_linux_msg,
			2 * sizeof(u32) + DSP_REQ_DATA_BYTES);
	return 0;
}

const CLI_Command_Definition_t lic_ctrl_testParameter =
{
	"lic_ctrl_test",
	"\r\nlic_ctrl_test\r\n",
	lic_ctrl_test,
	0
};
const CLI_Command_Definition_t *P_KALIMBA_LIC_CTRL_TEST_CLI_Parameter =
		&lic_ctrl_testParameter;


static portBASE_TYPE dram_free_test( char *pcWriteBuffer,
			size_t xWriteBufferLen,
			const char *pcCommandString )
{
	char *pcParameter1;
	BaseType_t xParameter1StringLength;
	u32 addr;

	pcParameter1 = ( char * )FreeRTOS_CLIGetParameter( pcCommandString, 1, &xParameter1StringLength );

	if (pcParameter1 == NULL) {
		DebugMsg("Command error: dram_free_test <addr>\n");
		return 0;
	}
	addr = (u32)strtoul( pcParameter1, NULL, 0 );
	to_linux_msg[0] = MSG_DRAM_FREE_REQ;
	to_linux_msg[1] = addr;
	rpmsg_send(audio_rpdev, (void *)to_linux_msg, 8);
	return 0;
}

const CLI_Command_Definition_t dram_free_testParameter =
{
	"dram_free_test",
	"\r\ndram_free_test <addr>:\r\n",
	dram_free_test,
	-1
};
const CLI_Command_Definition_t *P_KALIMBA_DRAM_FREE_TEST_CLI_Parameter =
		&dram_free_testParameter;

static portBASE_TYPE dram_allocation_test( char *pcWriteBuffer,
			size_t xWriteBufferLen,
			const char *pcCommandString )
{
	char *pcParameter1;
	BaseType_t xParameter1StringLength;
	u32 size;

	pcParameter1 = (char *) FreeRTOS_CLIGetParameter(pcCommandString, 1,
			&xParameter1StringLength);

	if (pcParameter1 == NULL) {
		DebugMsg("Command error: dram_free_test <addr>\n");
		return 0;
	}
	size = (u32) strtoul(pcParameter1, NULL, 0);

	to_linux_msg[0] = MSG_DRAM_ALLOCATION_REQ;
	to_linux_msg[1] = size;
	rpmsg_send(audio_rpdev, (void *)to_linux_msg, 8);
	return 0;
}

const CLI_Command_Definition_t dram_allocation_testParameter =
{
	"dram_allocation_test",
	"\r\ndram_allocation_test <size>\r\n",
	dram_allocation_test,
	-1
};
const CLI_Command_Definition_t *P_KALIMBA_DRAM_ALLOCATION_TEST_CLI_Parameter =
		&dram_allocation_testParameter;
