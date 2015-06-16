/******************************************************************************
 * ctypes.h - Define the most popular data types & macros in C.
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef __C_TYPES_H__
#define __C_TYPES_H__

#include <stdint.h>
#include "compiler.h"

#ifndef container_of
#define container_of(ptr, type, member) \
    (type *)((char *)(ptr) - (char *) &((type *)0)->member)
#endif

#ifndef offsetof
#define offsetof(TYPE, MEMBER) ((size_t) &((TYPE *)0)->MEMBER)
#endif

typedef long long INT64;
typedef long LONG;
typedef int INT32;
typedef short INT16;
typedef char INT8;

typedef long long * PINT64;
typedef long * PLONG;
typedef int * PINT32;
typedef short * PINT16;
typedef char * PINT8;

typedef unsigned long long UINT64;
typedef unsigned long ULONG;
typedef unsigned int UINT32;
typedef unsigned short UINT16;
typedef unsigned char UINT8;

typedef unsigned long long * PUINT64;
typedef unsigned long * PULONG;
typedef unsigned int * PUINT32;
typedef unsigned short * PUINT16;
typedef unsigned char * PUINT8;

typedef unsigned long long u64;
typedef unsigned long ulong;
typedef unsigned long ul;
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;
typedef unsigned long dma_addr_t;

#ifndef __ssize_t_defined
typedef unsigned int size_t;
#define __ssize_t_defined
#endif

#ifndef __off_t_defined
typedef unsigned long off_t;
#define __off_t_defined
#endif

typedef volatile unsigned long ulv;
typedef volatile unsigned char u8v;
typedef volatile unsigned short u16v;

typedef enum {
	false = 0,
	true = 1,
} bool;

typedef enum {
	FALSE = 0,
	TRUE = 1,
} BOOL;

static inline int isspace (int ch)
{
	if ((ch == ' ') || (ch == '\r') ||
		(ch == '\n') || (ch == '\v') ||
		(ch == '\t') || (ch == '\f'))
		return TRUE;
	return FALSE;
}

static inline int isalnum (int ch)
{
	/* ASCII only */
	if (((ch >= '0') && (ch <= '9')) ||
		((ch >= 'A') && (ch <= 'Z')) ||
		((ch >= 'a') && (ch <= 'z')))
		return TRUE;
	return FALSE;
}

static inline int isdigit (int ch)
{
	/* ASCII only */
	if ((ch >= '0') && (ch <= '9'))
		return TRUE;
	return FALSE;
}

static inline int isupper (int ch)
{
	/* ASCII only */
	if ((ch >= 'A') && (ch <= 'Z'))
		return TRUE;
	return FALSE;
}


#endif /* __C_TYPES_H__ */
