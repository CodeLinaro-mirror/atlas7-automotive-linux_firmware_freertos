/******************************************************************************
 * compiler.h - Define the attributes & macros will be used by complier.
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef __COMPILER_H__
#define __COMPILER_H__

#if defined(__CC_ARM)
#define __inline	__inline
#elif defined(__ICCARM__)
#define __inline	inline
#elif defined(__GNUC__)
#define __inline	inline
#endif

#ifndef __on_spram
#define __on_spram __attribute__((section(".spram")))
#endif

#ifndef __on_retain
#define __on_retain __attribute__((section(".retain")))
#endif

#ifndef __packed
#define __packed __attribute__((packed))
#endif

#endif	/* __COMPILER_H__ */
