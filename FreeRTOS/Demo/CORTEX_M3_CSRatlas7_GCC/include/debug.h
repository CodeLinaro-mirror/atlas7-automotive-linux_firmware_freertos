/******************************************************************************
 * debug.h - Define the functions and macros used in debug.
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef __DEBUG_H__
#define __DEBUG_H__

#define DebugMsg _DebugMsg
void _DebugMsg (char *sz, ...);

#define printf	DebugMsg
#define fprintf	DebugMsg
#define puts	DebugMsg

#define DebugZone(cond,msg) ((cond)?(DebugMsg msg):0)

#ifndef ASSERT
#define ASSERT(expr)	((void)0)
#endif

#ifdef __DEBUG_LOG__
#define LOG(format, ...) DebugMsg(format, ##__VA_ARGS__)
#else
#define LOG(format, ...) do {} while(0)
#endif

#endif	/* __DEBUG_H__ */
