/******************************************************************************
 * debug.h - Define the functions and macros used in debug.
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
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

#endif	/* __DEBUG_H__ */
