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
#include "audio_protocol.h"
#include "image_header.h"
#include "kalimba_ipc.h"
#include "kalimba.h"
#include "buffer.h"
#include "errno.h"

#include <soc_cache.h>
#include <soc_mem.h>
#include <soc_clkc.h>
#include <soc_timer.h>

#define CHAN_NUM                (4)
#define BYTES_OF_SHORT          (2)
#define AUDIO_SAMPLE_NUM        (4800)
#define AUDIO_SAMPLE_NUM_PER_CH (48000)
#define AUDIO_INDEP_ADDR        ((u32 *)0x0ff00000)
#define AUDIO_BUFF_TO_DMA_ADDR	((INT16 *)0x10010000)
#define AUDIO_BASE_ADDR         ((INT16 *)0x10070000)
#define AUDIO_SIZE_DMA          ((u32)AUDIO_BASE_ADDR - (u32)AUDIO_BUFF_TO_DMA_ADDR)
#define AUDIO_SIZE_PER_CH       (48000*2)
#define FL_BUF_ADDR 			((INT16 *)(AUDIO_BASE_ADDR))
#define FR_BUF_ADDR 			((INT16 *)(AUDIO_BASE_ADDR+AUDIO_SIZE_PER_CH))
#define RL_BUF_ADDR				((INT16 *)(AUDIO_BASE_ADDR+2*AUDIO_SIZE_PER_CH))
#define RR_BUF_ADDR				((INT16 *)(AUDIO_BASE_ADDR+3*AUDIO_SIZE_PER_CH))

struct audio_pattern{
	int sine_num;
	int mute_num;
	int cp_time;
};

#define WARNNING_LEVEL_NUM (5)
struct audio_pattern chime_level[WARNNING_LEVEL_NUM] = {
		{4800,43200,1}, // peroid 1000ms
		{4800,19200,2}, // peroid 500ms
		{4800,11200,3}, // peroid 333ms
		{4800,4800,5},  // peroid 200ms
		{4800,0,10}
};

INT16 __on_dram sine_level_5[AUDIO_SAMPLE_NUM];

/* 
	The audio data are consist of two sine blocks

	The first block has 48000 samples, with fade in and fade out

	The second blcok is standard sine, has 48000 samples
	without fade in or fade out
*/
void chime_cp_audio_data()
{
	u32 *raw_audio_addr = AUDIO_INDEP_ADDR;
	u32 raw_audio_size = AUDIO_SAMPLE_NUM*BYTES_OF_SHORT;

	u32 audio_size;
	u32 *audio_addr;

	audio_addr = (u32 *) uxGetImageAddressAndSize(IMAGE_ID_AUDIO_FILE,
						&audio_size);
	LOG("Audio: chime, audio_size = %d, audio_addr = 0x%x\r\n", audio_size, audio_addr);

	/* copy first sine block, sine 100ms with fade in & fade out */
	memcpy(raw_audio_addr,audio_addr,raw_audio_size);

	/* copy second sine block, standard sine 100ms */
	memcpy((void *)sine_level_5,
			(void *)((u32)audio_addr+raw_audio_size),
			raw_audio_size);
}

static void chime_init_buffer(int level_fl, int level_fr, int level_rl, int level_rr)
{
	u32 i, j;

	int level[CHAN_NUM] = {level_fl, level_fr, level_rl, level_rr};

	INT16 *buf_to_dma = AUDIO_BUFF_TO_DMA_ADDR;
	memset(buf_to_dma,0,AUDIO_SAMPLE_NUM_PER_CH*4*BYTES_OF_SHORT);

	for(i = 0; i < CHAN_NUM; i++)
		if (level[i] <=0 || level[i] > WARNNING_LEVEL_NUM) {
			DebugMsg(" err: level[%d] is %d, should be in 1~5 \r\n", i, level[i]);
			return;
		}

	if (AUDIO_SAMPLE_NUM_PER_CH*BYTES_OF_SHORT > AUDIO_SIZE_PER_CH ||
			AUDIO_SAMPLE_NUM_PER_CH*BYTES_OF_SHORT*4 > AUDIO_SIZE_DMA) {
		DebugMsg(" err:  audio size is larger than reserved size\r\n");
		return;
	}

	u32 *raw_audio_addr = AUDIO_INDEP_ADDR;
	u32 raw_audio_size = AUDIO_SAMPLE_NUM*BYTES_OF_SHORT;

	INT16 *buf_ary[CHAN_NUM] = {FL_BUF_ADDR, FR_BUF_ADDR, RL_BUF_ADDR, RR_BUF_ADDR};

	for(i = 0; i < CHAN_NUM; i++) {
		memset(buf_ary[i], 0, AUDIO_SAMPLE_NUM_PER_CH*BYTES_OF_SHORT);
		u32 lev_idx = level[i]-1;
		for ( j = 0; j < chime_level[lev_idx].cp_time; j++) {
			memcpy(buf_ary[i] + j*(chime_level[lev_idx].sine_num+chime_level[lev_idx].mute_num),
					(level[i] == 5) ? (void *)sine_level_5:(void *)raw_audio_addr,
					raw_audio_size);
		}
	}

	j = 0;
	for(i = 0; i < AUDIO_SAMPLE_NUM_PER_CH; i++) {
		buf_to_dma[j++] = buf_ary[0][i];
		buf_to_dma[j++] = buf_ary[1][i];
		buf_to_dma[j++] = buf_ary[2][i];
		buf_to_dma[j++] = buf_ary[3][i];
	}

	vDcacheFlush();
}

void chime_start_stream()
{
	u32 raw_audio_size = AUDIO_SAMPLE_NUM_PER_CH*4*BYTES_OF_SHORT;
	INT16 *buf_to_dma = AUDIO_BUFF_TO_DMA_ADDR;

	start_stream(CHIME_DEV_ID,48000,CHAN_NUM,
			(u32)buf_to_dma+SOC_SYSTEM_MAP,raw_audio_size,raw_audio_size/2);
}

void chime_stop_stream()
{
	stop_stream(CHIME_DEV_ID,CHAN_NUM);
}

struct test_chan_t
{
	int level_fl;
	int level_fr;
	int level_rl;
	int level_rr;
};

struct test_chan_t __on_dram test_vector[]={
		{5,2,3,4},
		{4,2,3,4},
		{3,2,3,4},
		{2,2,3,4},
		{1,2,3,4},
		{1,5,3,4},
		{1,4,3,4},
		{1,3,3,4},
		{1,2,3,4},
		{1,1,5,4},
		{1,1,4,4},
		{1,1,3,4},
		{1,1,2,4},
		{1,1,1,4},
		{1,1,1,5},
		{1,1,1,4},
		{1,1,1,3},
		{1,1,1,2},
		{1,1,1,1},
};

extern uint32_t uxChimePlayTime;

void trigger_chime(int level_fl, int level_fr, int level_rl, int level_rr)
{
	chime_init_buffer(5, 5, 5, 5);
	chime_start_stream();
	uxChimePlayTime = uxOsGetCurrentTick();
	vUsWait(300000);
	chime_stop_stream();
}

void chime_test()
{
	int i;

	chime_init_buffer(1,2,3,5);
	chime_start_stream();
#if 1
	vUsWait(5000000);

	for (i = 0; i < sizeof(test_vector)/sizeof(test_vector[0]); i++){
		DebugMsg("level %d, %d, %d, %d\r\n",
						test_vector[i].level_fl,
						test_vector[i].level_fr,
						test_vector[i].level_rl,
						test_vector[i].level_rr);
		chime_init_buffer(test_vector[i].level_fl,
						test_vector[i].level_fr,
						test_vector[i].level_rl,
						test_vector[i].level_rr);
		vUsWait(5000000);
	}

	chime_stop_stream();
	DebugMsg("%s test done\r\n",__func__);
#endif
}


static portBASE_TYPE m3_chime_test( char *pcWriteBuffer,
			size_t xWriteBufferLen,
			const char *pcCommandString )
{
	chime_test();
	return 0;
}

const CLI_Command_Definition_t m3_chime_testParameter =
{
	"m3_chime_test",
	"\r\nm3_chime_test\r\n",
	m3_chime_test,
	-1
};
const CLI_Command_Definition_t *P_M3_CHIME_TEST_CLI_Parameter =
		&m3_chime_testParameter;
