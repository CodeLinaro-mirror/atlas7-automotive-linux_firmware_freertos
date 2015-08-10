/******************************************************************************
 * cache.c - cache driver for Atlas7 M3 core
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#include "soc_armm3.h"
#include "soc_cache.h"
#include "io.h"

void vIcacheInvalidate( void )
{
	REG( ARMM3_ICM ) = REG( ARMM3_ICM ) | ICACHE_INVALIDATE;
	while( REG( ARMM3_ICM ) & ICACHE_INVALIDATE );
}

void vDcacheInvalidate( void )
{
	REG( ARMM3_DCM ) = REG( ARMM3_DCM ) | DCACHE_INVALIDATE;
	while( REG( ARMM3_DCM ) & DCACHE_INVALIDATE );
}

void vEnableIcache( void )
{
	vIcacheInvalidate();
	REG( ARMM3_ICC ) = REG( ARMM3_ICC ) | ICACHE_ENABLE;
	while( !( REG( ARMM3_ICC ) & ICACHE_ENABLE ) );
}

void vEnableDcache( void )
{
	vDcacheInvalidate();
	REG( ARMM3_DCC ) = REG( ARMM3_DCC ) | DCACHE_ENABLE;
	while( !( REG( ARMM3_DCC ) & DCACHE_ENABLE ) );
}

void vDcacheFlush( void )
{
	REG( ARMM3_DCM ) = REG( ARMM3_DCM ) | DCACHE_FLUSH;
	while( REG( ARMM3_DCM ) & DCACHE_FLUSH );
}

void vDisableIcache( void )
{
	REG( ARMM3_ICC ) = REG( ARMM3_ICC ) & ( ~ICACHE_ENABLE );
	while( REG( ARMM3_ICC ) & ICACHE_ENABLE );
}

void vDisableDcache( void )
{
	vDcacheFlush();
	REG( ARMM3_DCC ) = REG( ARMM3_DCC ) & ( ~DCACHE_ENABLE );
	while( REG( ARMM3_DCC ) & DCACHE_ENABLE );
}

void vEnableCache( void )
{
	vEnableIcache();
	vEnableDcache();
}

void vDisableCache( void )
{
	vDisableIcache();
	vDisableDcache();
}
