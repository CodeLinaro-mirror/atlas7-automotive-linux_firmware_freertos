/******************************************************************************
 * ctypes.h - Define the most popular data types & macros in C.
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef __C_TYPES_H__
#define __C_TYPES_H__

#include <stdint.h>
#include <stdio.h>
#include <ctype.h>
#include "compiler.h"

#ifndef container_of
#define container_of(ptr, type, member) \
    (type *)((char *)(ptr) - (char *) &((type *)0)->member)
#endif

#ifndef offsetof
#define offsetof(TYPE, MEMBER) ((size_t) &((TYPE *)0)->MEMBER)
#endif

typedef char * va_list;
#define _INTSIZEOF(n)   ((sizeof(n) + sizeof(int) - 1) & ~(sizeof(int) - 1))
#define va_start(ap,v)  (ap = (va_list)&v + _INTSIZEOF(v))
#define va_arg(ap,t)    (*(t *)((ap += _INTSIZEOF(t)) - _INTSIZEOF(t)))
#define va_end(ap)      (ap = (va_list)0)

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

#endif /* __C_TYPES_H__ */
