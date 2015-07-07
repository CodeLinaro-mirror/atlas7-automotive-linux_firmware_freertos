/******************************************************************************
 * qspi.h - Header for qspi.
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef __QSPI_H__
#define __QSPI_H__

void vQspiSetClock( UINT32 uxClk );
void vQspiSetMode(UINT32 uxMode);
void vQspiSetClkDelay( UINT32 uxClkDelay );
void vQspiSetWorkMode( UINT32 uxRdOp, UINT32 uxWrtOp, UINT32 uxExtAddr );
void vQspiSetDummy( UINT32 uxR2IO, UINT32 uxR4IO );
void vQspiSetRxDelay( UINT32 uxRxDelay );
void vQspiEnterDpm( void );
void vQspiLeaveDpm( void );
void vQspiEnter32addr( void );
void vQspiLeave32addr( void );
void vQspiSetXipBase( UINT32 uxBase);
void vQspiSwitchHost( void );
void vQspiSwitchXotf( void );
void vQspiInit( void );
void vQspiEraseSector( UINT32 uxFlashAddr );
void vQspiEraseFlash( UINT32 uxFlashAddr, UINT32 uxSize);
void vQspiIoWrite( UINT32 uxFlashAddr, const UINT32 * pxSource, UINT32 uxSize );
void vQspiIoRead( UINT32 uxFlashAddr, UINT32 *pxDest, UINT32 uxSize );
void vQspiBoost( void );
void vQspiEnableXipFromWakeup( void );

#endif	/* __QSPI_H__ */
