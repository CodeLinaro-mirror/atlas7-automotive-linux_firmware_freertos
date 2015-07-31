/******************************************************************************
 * qspi.c - Driver for Atlas7 QSPI
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
 /* FreeRTOS includes. */
#include "FreeRTOS.h"

#include "ctypes.h"
#include "debug.h"
#include "io.h"
#include "pm.h"

#include "soc_qspi.h"
#include "soc_pwrc.h"
#include "soc_timer.h"
#include "soc_ioc.h"
#include "soc_iobridge.h"

/* QSPI control register defines */
#define QSPI_CLK_DELAY(x)	( ( ( x ) & 0xFF ) << 0 )
#define QSPI_RX_FIFO_THD(x)	( ( ( x ) & 0xFF ) << 8 )
#define QSPI_TX_FIFO_THD(x)	( ( ( x ) & 0xFF ) << 16 )
#define QSPI_ENTER_DPM		BIT24
/* SPI MODE: 1: CPOL=1, CPHA=1; 0: CPOL=0, CPHA=0 */
#define QSPI_SPI_MODE		BIT25
#define QSPI_SOFT_RESET		BIT26
#define QSPI_CLK_DIV_MASK	0xF
#define QSPI_CLK_DIV(x)		( ( ( x ) & QSPI_CLK_DIV_MASK ) << 28 )

/* QSPI status register defines */
#define QSPI_DATA_OUT_AV	BIT0
#define QSPI_DATA_IN_RDY	BIT1
#define QSPI_STATUS_DPM		BIT2
#define QSPI_REQUEST_RDY	BIT3
#define QSPI_FREAD_BUSY		BIT4
#define QSPI_DEVICE_SR_OFFSET	24
#define QSPI_DEVICE_SR_MASK	0xFF

/* QSPI default memory register defines */
#define QSPI_FAST_READ		0
#define QSPI_READ2O		1
#define QSPI_READ2IO		2
#define QSPI_READ4O		3
#define QSPI_READ4IO		4
#define QSPI_READ_OPCODE_MASK	0x7
#define QSPI_DEF_MEM_READ_OPCODE(x)	( ( ( x ) & QSPI_READ_OPCODE_MASK) << 0 )
#define QSPI_PP			0
#define QSPI_PP2O		1
#define QSPI_PP4O		2
#define QSPI_PP4IO		3
#define QSPI_WRITE_OPCODE_MASK	0x7
#define QSPI_WRITE_OPCODE_OFFSET 3
#define QSPI_DEF_MEM_WRITE_OPCODE(x)	( ( ( x ) & QSPI_WRITE_OPCODE_MASK) << 3 )
#define QSPI_DEF_MEM_ATTR_32	BIT6
#define QSPI_DEF_MEM_ATTR_DPM	BIT7
#define QSPI_DEF_MEM_CHIP_SELECT(x)	( ( ( x ) & 0x7) << 8 )
#define QSPI_DEF_MEM_AUTO_ID	BIT11

/* QSPI custom instruction setup register defines */
#define QSPI_CI_OPCODE(x)	( (  (x ) & 0xFF ) << 0 )
#define QSPI_CI_LENGTH(x)	( ( ( x + 1 ) & 0xF ) << 8 )
#define QSPI_CI_SPI_WPN		BIT( 12 )
#define QSPI_CI_SPI_HOLDN	BIT( 13 )
#define QSPI_CI_CHECK_WIP	BIT( 14 )
#define QSPI_CI_WREN		BIT( 15 )

/* QSPI read dummy cycles register defines */
#define QSPI_RX_DELAY_MAX	0x7
#define QSPI_RDC_READ2IO(x)	( ( ( x ) & 0xF ) << 0 )
#define QSPI_RDC_READ4IO(x)	( ( ( x ) & 0xF ) << 4 )
#define QSPI_RX_DELAY(x)	( ( ( x ) & 0x7 ) << 8 )

/* QSPI XOTF enable register defines */
#define QSPI_XOTF_DEACTIVATED	( 0x0 << 0 )
#define QSPI_XOTF_ACTIVATED	( 0x1 << 0 )

/* SPI Flash Device Table */
struct nor_flash_info {
	char            *name;
	/*
	 * JEDEC id zero means "no ID" (most older chips); otherwise it has
	 * a high byte of zero plus three uxData bytes: the manufacturer id,
	 * then a two byte device id.
	 */
	UINT32          jedec_id;
	u16             ext_id;
	/*
	 * The max read opcode for nor flash, it should be follow the
	 * qspi SPEC:
	 * 0 - FAST_READ;
	 * 1 - READ2O
	 * 2 - READ2IO
	 * 3 - READ4O
	 * 4 - READ4IO
	 */
	u8		ucMaxRdOp;
	/*
	 * dummy_2b is for read2io dummy cycles
	 * dummy_4b is for read4io dummy cycles
	 */
	UINT8		dummy_2b;
	UINT8		dummy_4b;
	UINT32		( *quad_enable )();
};

static void prvQspiNorMacronixQuadEnable( void );
static void prvQspiNorSpansionQuadEnable( void );

struct nor_flash_info flash_types[] = {
	/* default */
	{ "default", 0, 0, 8, 8, 0 },
	/* Micron n25xxx */
	{ "n25q256a", 0x20ba19, 0, 4, 8, 10, 0 },
	/*Micronix mx25xx */
	{ "mx25l25635f", 0xc22019, 0, 4, 4, 6,
		( void * )prvQspiNorMacronixQuadEnable },
	{ "mx25l12835f", 0xc22018, 0, 4, 4, 6,
		( void * )prvQspiNorMacronixQuadEnable },
	/* Spansion s25flxx */
	{ "s25fl164K", 0x014017, 0, 4, 4, 4,
		( void * )prvQspiNorSpansionQuadEnable },

	/* Sentinel */
	{},
};


static inline void prvQspiReadyWait( void )
{
	while ( ( SOC_REG( A7DA_QSPI_STAT ) & QSPI_REQUEST_RDY ) == 0 );
}

static void __on_retain prvQspiCustomOut( UINT32 uxCommand, UINT8 * pcDataBuf, UINT32 uxSize )
{
	UINT8 * pcBuf = pcDataBuf;
	UINT32 uxData = 0;
	UINT32 uxLen = uxSize;
	UINT32 uxIdx = 0;

	prvQspiReadyWait();

	if( uxLen > 0 )
	{
		uxIdx = 0;
		uxData = 0;
		while( ( uxLen > 0 ) && ( uxIdx < 4 ) )
		{
			uxData |= pcBuf[ uxIdx ] << ( uxIdx * 8 );
			uxIdx++;
			uxLen--;
		}
		SOC_REG( A7DA_QSPI_CIDR0 ) = uxData;
	}
	if( uxLen > 0 )
	{
		uxIdx = 0;
		uxData = 0;
		pcBuf += sizeof( UINT32 );
		while( ( uxLen > 0 ) && ( uxIdx < 4 ) )
		{
			uxData |= pcBuf[ uxIdx ] << ( uxIdx * 8 );
			uxIdx++;
			uxLen--;
		}
		SOC_REG( A7DA_QSPI_CIDR1 ) = uxData;
	}
	SOC_REG( A7DA_QSPI_CICFG ) = QSPI_CI_OPCODE( uxCommand ) |
			QSPI_CI_LENGTH( uxSize ) | QSPI_CI_SPI_HOLDN |
			QSPI_CI_CHECK_WIP;

	prvQspiReadyWait();
}

static void __on_retain prvQspiCustomIn( UINT32 uxCommand, UINT8 * pcDataBuf, UINT32 uxSize )
{
	UINT8 * pcBuf = pcDataBuf;
	UINT32 uxData = 0;
	UINT32 uxLen = uxSize;
	UINT32 uxIdx = 0;
	UINT8 *pcByte = ( UINT8 *)&uxData;

	prvQspiReadyWait();

	SOC_REG( A7DA_QSPI_CICFG ) = QSPI_CI_OPCODE( uxCommand ) |
			QSPI_CI_LENGTH( uxSize ) | QSPI_CI_SPI_HOLDN |
			QSPI_CI_CHECK_WIP;

	prvQspiReadyWait();

	if( uxLen > 0 )
	{
		uxData = SOC_REG( A7DA_QSPI_CIDR0 );
		uxIdx = 0;
		while( ( uxLen > 0 ) && ( uxIdx < 4 ) )
		{
			pcBuf[ uxIdx ] = pcByte[ uxIdx ];
			uxIdx++;
			uxLen--;
		}
	}
	if( uxLen > 0 )
	{
		pcBuf += sizeof( UINT32 );
		uxData = SOC_REG( A7DA_QSPI_CIDR1 );
		uxIdx = 0;
		while( ( uxLen > 0 ) && ( uxIdx < 4 ) )
		{
			pcBuf[ uxIdx ] = pcByte[ uxIdx ];
			uxIdx++;
			uxLen--;
		}
	}
}


#define SPINOR_OP_WREN		0x06	/* Write enable */
#define SPINOR_OP_RDSR		0x05	/* Read status register */
#define SPINOR_OP_RDSR2		0x35	/* Read status register 2 */
#define SPINOR_OP_WRSR		0x01	/* Write status register 1 byte */
#define QSPI_MACRONIX_QUAD_EN_BIT	( 0x1<<6)
static void __on_retain prvQspiNorMacronixQuadEnable( void )
{
	UINT8 ucVal = 0;

	prvQspiCustomIn( SPINOR_OP_RDSR, &ucVal, 1 );

	prvQspiCustomOut( SPINOR_OP_WREN, 0, 0 );

	ucVal|= QSPI_MACRONIX_QUAD_EN_BIT;
	prvQspiCustomOut( SPINOR_OP_WRSR, &ucVal, 1 );
}

#define ATLAS7_QSPI_SPANSION_QUAD_EN_BIT        (0x1<<1)
static void __on_retain prvQspiNorSpansionQuadEnable( void )
{
	UINT8 ucVal[2];

	prvQspiCustomIn( SPINOR_OP_RDSR, &ucVal[0], 1 );

	prvQspiCustomIn( SPINOR_OP_RDSR2, &ucVal[1], 1 );

	prvQspiCustomOut( SPINOR_OP_WREN, 0, 0 );

	ucVal[1] |= ATLAS7_QSPI_SPANSION_QUAD_EN_BIT;
	prvQspiCustomOut( SPINOR_OP_WRSR, ucVal, 2 );
}

#define SPINOR_OP_RDID		0x9f	/* Read JEDEC ID */
static void __on_retain prvQspiNorReadJedec( UINT8 * pcJedec, UINT32 uxSize )
{
	UINT8 ucCmd = SPINOR_OP_RDID;

	prvQspiCustomOut( ucCmd, 0, 0 );
	prvQspiCustomIn( ucCmd, pcJedec, uxSize );
}

struct nor_flash_info * __on_retain xQspiNorJedecProbe( void )
{
	struct nor_flash_info	*pxInfo;
	UINT16			usExtJedec;
	UINT32			uxJedec;
	UINT8			ucId[ 5 ];

	prvQspiNorReadJedec( ucId, 5 );

	uxJedec = ucId[ 0 ] << 16 | ucId[ 1 ] << 8 | ucId[ 2 ];
	/*
	 * JEDEC also defines an optional "extended device information"
	 * string for after vendor-specific uxData, after the three bytes
	 * we use here. Supporting some chips might require using it.
	 */
	usExtJedec = ucId[ 3 ] << 8  | ucId[ 4 ];
	for( pxInfo = flash_types; pxInfo->name; pxInfo++ )
	{
		if( pxInfo->jedec_id == uxJedec )
		{
			if (pxInfo->ext_id && pxInfo->ext_id != usExtJedec )
				continue;
			return pxInfo;
		}
	}

	return NULL;
}

void vQspiSetClock( UINT32 uxClk )
{
	UINT32 uxReg = SOC_REG( A7DA_QSPI_CTRL );
	UINT32 uxSpeedHz, uxClkDelay;

	uxReg &= 0x0fffff00;
	uxReg |= uxClk << 28;

	uxSpeedHz = configCPU_CLOCK_HZ / ( 2 * ( uxClk + 1 ) );
 	uxClkDelay = 9 * ( 1000000000 / uxSpeedHz );
	if( uxClkDelay < 100 )
		uxClkDelay = 100;
	uxClkDelay = uxClkDelay / ( 1000000000 / configCPU_CLOCK_HZ );
	if( uxClkDelay > 255 )
		uxClkDelay = 255;

	uxReg |= uxClkDelay;
	SOC_REG( A7DA_QSPI_CTRL ) = uxReg;
}

void vQspiSetMode( UINT32 uxMode )
{
	UINT32 uxReg = SOC_REG( A7DA_QSPI_CTRL );

	uxReg &= 0xf5ffffff;
	uxReg |= ( uxMode & 0x1 ) << 25;
	SOC_REG( A7DA_QSPI_CTRL ) = uxReg;
}

void vQspiSetClkDelay( UINT32 uxClkDelay )
{
	UINT32 uxReg = SOC_REG( A7DA_QSPI_CTRL );

	uxReg &= 0xffffff00;
	uxReg |= ( uxClkDelay & 0xff );
	SOC_REG( A7DA_QSPI_CTRL ) = uxReg;
}

void vQspiSetWorkMode( UINT32 uxRdOp, UINT32 uxWrtOp, UINT32 uxExtAddr )
{
	SOC_REG( A7DA_QSPI_DEFMEM ) =
		( uxRdOp & 0x7) | ( uxWrtOp & 0x7) << 3 | uxExtAddr << 6;
}

void vQspiSetDummy( UINT32 uxR2IO, UINT32 uxR4IO )
{
	UINT32 uxReg = SOC_REG( A7DA_QSPI_RDC );

	uxReg &= 0x700;
	uxReg |= ( uxR2IO & 0xf ) | ( uxR4IO & 0xf ) << 4;
	SOC_REG( A7DA_QSPI_RDC ) = uxReg;
}

void vQspiSetRxDelay( UINT32 uxRxDelay )
{
	UINT32 uxReg = SOC_REG( A7DA_QSPI_RDC );

	uxReg &= 0xff;
	uxReg |= ( uxRxDelay & 0x7 ) << 8;
	SOC_REG( A7DA_QSPI_RDC ) = uxReg;
}

void vQspiEnterDpm( void )
{
	UINT32 uxReg = SOC_REG( A7DA_QSPI_CTRL );

	SOC_REG( A7DA_QSPI_DEFMEM ) = 1 << 7;

	uxReg |= QSPI_ENTER_DPM;
	prvQspiReadyWait();
	DebugMsg( "qspi ctl register is 0x%x\r\n", (UINT32 )SOC_REG( A7DA_QSPI_CTRL ) );
	DebugMsg( "qspi ddpm register is 0x%x\r\n", (UINT32 )SOC_REG( A7DA_QSPI_DDPM ) );
	SOC_REG( A7DA_QSPI_CTRL ) = uxReg;
	DebugMsg( "qspi ctl register is 0x%x\r\n", (UINT32 )SOC_REG( A7DA_QSPI_CTRL ) );
}

void vQspiLeaveDpm( void )
{
	UINT32 uxReg = SOC_REG( A7DA_QSPI_CTRL );

	uxReg &= ~QSPI_ENTER_DPM;
	SOC_REG( A7DA_QSPI_CTRL ) = uxReg;
	DebugMsg( "qspi ctl register is 0x%x\r\n", (UINT32 )SOC_REG( A7DA_QSPI_CTRL ) );
}

void vQspiEnter32addr( void )
{
	prvQspiReadyWait();
	SOC_REG( A7DA_QSPI_CICFG ) = 0xe1b7;
}

void vQspiLeave32addr( void )
{
	prvQspiReadyWait();
	SOC_REG( A7DA_QSPI_CICFG ) = 0xe1e9;
}

void vQspiSetXipBase( UINT32 uxBase )
{
	SOC_REG( A7DA_QSPI_XOTF_BASE ) = uxBase;
}

void vQspiSwitchHost( void )
{
	SOC_REG( A7DA_QSPI_XOTF_EN ) = 0;
	us_wait( 10 );
	prvQspiReadyWait();
}

void vQspiSwitchXotf( void )
{
	prvQspiReadyWait();
	SOC_REG( A7DA_QSPI_XOTF_EN ) = 1;
}

void vQspiInit( void )
{
	struct nor_flash_info *pxInfo;
	/*enable clock*/
	DebugMsg( "enable QSPI clock...\r\n" );
	iobridge_register_write( A7DA_PWRC_SPI0_CLK_EN, 0x1 );

	DebugMsg( "Set QSPI IOC\r\n" );
	ioc_enable_qspi_mux();

	/*config QSPI control register
	set Default Memory Register
	*/
	SOC_REG( A7DA_QSPI_DEFMEM ) = 0;

	/*After write to DMR, need wait at least 4 clock cycles*/
	us_wait( 1 );

	/*Disable XOTF for safety
	Wait QSPI controller ready for next command
	*/
	vQspiSwitchHost();

	/*set Control Register, clock_div =7, 80/8=10MHz*/
	SOC_REG( A7DA_QSPI_CTRL ) = QSPI_RX_FIFO_THD( 0x10 ) | QSPI_TX_FIFO_THD( 0x10 );

	vQspiSetClock(7);

	/*set uxRxDelay*/
	SOC_REG( A7DA_QSPI_RDC ) = 0x7 << 8;

	SOC_REG( A7DA_QSPI_DELAY_LINE ) = 0;

	pxInfo = xQspiNorJedecProbe();
	if( 0 != pxInfo->quad_enable )
		pxInfo->quad_enable();

	/*set uxRxDelay*/
	SOC_REG( A7DA_QSPI_RDC ) = QSPI_RX_DELAY( 0x7 ) |
				QSPI_RDC_READ4IO( pxInfo->dummy_4b ) |
				QSPI_RDC_READ2IO( pxInfo->dummy_2b );
}

void vQspiEraseSector( UINT32 uxFlashAddr )
{
	prvQspiReadyWait();

	SOC_REG( A7DA_QSPI_ACCRR0 ) = uxFlashAddr;
	SOC_REG( A7DA_QSPI_ACCRR1 ) = 0;
	SOC_REG( A7DA_QSPI_ACCRR2 ) = 0x2;
	us_wait( 10 );

	prvQspiReadyWait();
}

void vQspiEraseFlash( UINT32 uxFlashAddr, UINT32 uxSize )
{
	UINT32 uxN = 0;
	UINT32 uxAddr = uxFlashAddr;

	for ( uxN = 0; uxN < uxSize; )
	{
		vQspiEraseSector( uxAddr );
		uxN += 0x1000;
		uxAddr += 0x1000;
	}
}


void vQspiIoWrite( UINT32 uxFlashAddr, const UINT32 * pxSource, UINT32 uxSize )
{
	UINT32 uxN;

	prvQspiReadyWait();

	SOC_REG( A7DA_QSPI_ACCRR0 ) = uxFlashAddr;
	SOC_REG( A7DA_QSPI_ACCRR1 ) = uxSize;
	SOC_REG( A7DA_QSPI_ACCRR2 ) = 0x1;

	for( uxN = 0; uxN < uxSize / sizeof( UINT32 ); uxN++ )
	{
		while ( ( SOC_REG( A7DA_QSPI_STAT ) & 0x2 ) == 0 )
			;
		SOC_REG( A7DA_QSPI_RWDATA ) = pxSource[ uxN ];
	}
}

void vQspiIoRead( UINT32 uxFlashAddr, UINT32 *pxDest, UINT32 uxSize )
{
	UINT32 uxN;

	prvQspiReadyWait();

	SOC_REG( A7DA_QSPI_ACCRR0 ) = uxFlashAddr;
	SOC_REG( A7DA_QSPI_ACCRR1 ) = uxSize;
	SOC_REG( A7DA_QSPI_ACCRR2 ) = 0x0;

	for ( uxN = 0; uxN < uxSize / sizeof( UINT32 ); uxN++ )
	{
		while ( ( SOC_REG( A7DA_QSPI_STAT ) & 0x1 ) == 0 )
			;
		pxDest[ uxN ] = SOC_REG( A7DA_QSPI_RWDATA );
	}
}

void __on_retain vQspiEnableXipFromWakeup( void )
{
	iobridge_register_write(A7DA_PWRC_SPI0_CLK_EN, 0x1 );
	ioc_enable_qspi_mux();

	/* Disable QSPI XOTF mode */
	SOC_REG( A7DA_QSPI_XOTF_EN ) &= ~QSPI_XOTF_ACTIVATED;
	SOC_REG( A7DA_QSPI_XOTF_EN ) |= QSPI_XOTF_DEACTIVATED;

	/* Restore QSPI configuration registers */
	SOC_REG( A7DA_QSPI_CTRL ) = MEM( PM_ARG_QSPI_REG_CTRL );
	SOC_REG( A7DA_QSPI_RDC ) = MEM( PM_ARG_QSPI_REG_RDC );
	SOC_REG( A7DA_QSPI_DEFMEM ) = MEM( PM_ARG_QSPI_REG_DEFMEM );
	SOC_REG( A7DA_QSPI_DELAY_LINE ) = MEM( PM_ARG_QSPI_REG_DELAY_LINE );

	/* Check for ready */
	prvQspiReadyWait();

	/* Enable XOTF */
	SOC_REG( A7DA_QSPI_XOTF_EN ) |= QSPI_XOTF_ACTIVATED;
}

void __on_retain vQspiBoost( void )
{
	UINT32 uxToUs;
	struct nor_flash_info	*pxInfo;

	/* Disable QSPI XOTF mode */
	SOC_REG( A7DA_QSPI_XOTF_EN ) &= ~QSPI_XOTF_ACTIVATED;
	SOC_REG( A7DA_QSPI_XOTF_EN ) |= QSPI_XOTF_DEACTIVATED;

	/* Wait 10 us for QSPI controller ready */
	uxToUs = os_get_current_tick() + 11;
	while( os_get_current_tick() < uxToUs );

	pxInfo = xQspiNorJedecProbe();
	if( !pxInfo )  {
		/* keep 1 bit and default clock, re-rnable XIP */
		SOC_REG( A7DA_QSPI_XOTF_EN ) |= QSPI_XOTF_ACTIVATED;
		return;
	}

	/* Check for ready */
	prvQspiReadyWait();

	/* Wait 1 us for QSPI controller ready */
	uxToUs = os_get_current_tick() + 2;
	while( os_get_current_tick() < uxToUs );

	/* Configure QSPI Registers, save for Power Management Wake up */
	/* set Control Register, clock_div =0, 160/2=80MHz*/
	MEM( PM_ARG_QSPI_REG_CTRL ) = QSPI_CLK_DIV( 0 ) | QSPI_TX_FIFO_THD( 0x10 ) |
				QSPI_RX_FIFO_THD( 0x10 ) | QSPI_CLK_DELAY( 0x12 );
	SOC_REG( A7DA_QSPI_CTRL ) = MEM( PM_ARG_QSPI_REG_CTRL );

	/* set uxRxDelay*/
	MEM( PM_ARG_QSPI_REG_RDC ) = QSPI_RX_DELAY( 0x2 ) |
				QSPI_RDC_READ4IO( pxInfo->dummy_4b ) |
				QSPI_RDC_READ2IO( pxInfo->dummy_2b );
	SOC_REG( A7DA_QSPI_RDC ) = MEM( PM_ARG_QSPI_REG_RDC );

	/* enable 4 bit mode */
	MEM( PM_ARG_QSPI_REG_DEFMEM ) = QSPI_DEF_MEM_READ_OPCODE( pxInfo->ucMaxRdOp );
	SOC_REG( A7DA_QSPI_DEFMEM ) = MEM( PM_ARG_QSPI_REG_DEFMEM );

	MEM( PM_ARG_QSPI_REG_DELAY_LINE ) = 0;
	SOC_REG( A7DA_QSPI_DELAY_LINE ) = MEM( PM_ARG_QSPI_REG_DELAY_LINE );

	if( 0 != pxInfo->quad_enable )
		pxInfo->quad_enable();

	/* Check for ready */
	prvQspiReadyWait();

        /* Enable XIP */
        SOC_REG( A7DA_QSPI_XOTF_EN ) |= QSPI_XOTF_ACTIVATED;
}
