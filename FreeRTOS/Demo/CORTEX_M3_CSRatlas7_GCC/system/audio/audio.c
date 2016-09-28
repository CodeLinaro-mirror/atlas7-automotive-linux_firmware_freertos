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

#include "kalimba.h"
#include "iacc.h"
#include "atlas7-codec.h"
#include "i2s.h"
#include "usp.h"
#include "buffer.h"
#include "chime.h"

void audio_init(void)
{
	kalimba_init();
	buffer_init();
	chime_cp_audio_data();

	atlas7_codec_setup();
	atlas7_codec_start(1, 4, 0, 48000);
	atlas7_codec_start(0, 1, 0x1080, 48000); /* Mono capture */
	/* atlas7_codec_start(0, 2, 0x1850, 48000);  Stereo LineIn input */
	iacc_setup();
	/* i2s_setup(2, 48000, 0, 1); */
	usp_setup(0, 2, 48000, 0, 1);
	usp_setup(1, 2, 48000, 0, 1);
	usp_setup(2, 2, 48000, 0, 1);
	usp_setup(3, 1, 48000, 0, 1);
	usp_setup(3, 1, 48000, 0, 0);
}
