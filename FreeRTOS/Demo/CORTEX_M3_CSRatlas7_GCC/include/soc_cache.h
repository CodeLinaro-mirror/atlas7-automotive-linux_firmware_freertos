/******************************************************************************
 * soc_cache.h - cache bit definitions, API export
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef __ATLAS7_CM3_CACHE_H__
#define __ATLAS7_CM3_CACHE_H__

#define ICACHE_INVALIDATE	( 0x1 )
#define ICACHE_ENABLE		( 0x1 )
#define DCACHE_INVALIDATE	( 0x1 )
#define DCACHE_ENABLE		( 0x1 )
#define DCACHE_FLUSH		( 0x1 << 1 )

void vIcacheInvalidate( void );
void vDcacheInvalidate( void );
void vEnableIcache( void );
void vEnableDcache( void );
void vDisableIcache( void );
void vDisableDcache( void );
void vEnableCache( void );
void vDisableCache( void );
void vDcacheFlush( void );

#endif /* __ATLAS7_CM3_CACHE_H__ */
