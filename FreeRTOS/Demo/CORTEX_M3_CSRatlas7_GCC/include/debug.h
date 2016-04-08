/*
 * debug.h - Define the functions and macros used in debug.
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

#ifndef __DEBUG_H__
#define __DEBUG_H__

int xPrintf(const char *format, ...);

#define _DebugMsg(format, ...) xPrintf(format, ##__VA_ARGS__)
#define DebugMsg(format, ...) xPrintf(format, ##__VA_ARGS__)
#define printf(format, ...) xPrintf(format, ##__VA_ARGS__)

#ifdef __DEBUG_LOG__
#define LOG(format, ...) xPrintf(format, ##__VA_ARGS__)
#else
#define LOG(format, ...) do {} while(0)
#endif

#define DebugZone( cond, format, ... ) 	{ if ( cond ) { \
	xPrintf(format, ##__VA_ARGS__); } \
	else { do {} while(0); } \
	}\

#ifdef __DEBUG__
#define DEBUG_MSG DebugMsg
#else
#define DEBUG_MSG(fmt,...)
#endif
#endif	/* __DEBUG_H__ */
