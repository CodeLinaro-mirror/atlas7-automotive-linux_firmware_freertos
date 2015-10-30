#ifndef _AES_H_
#define _AES_H_

#define AES_FRAME_BYTE_NUM      32          /* 128 bit */
#define AES_MAX_FIFO_DEPTH      32          /* 32 DWORDs */


typedef volatile  unsigned int    VUINT32,  *PVUINT32;


typedef unsigned long DWORD;
typedef DWORD *PDWORD;
typedef unsigned char   BYTE;


typedef BYTE *LPBYTE;
typedef BYTE *PBYTE;

typedef struct AES_REG
{
    VUINT32 modeConfig;
    VUINT32 dataCnt;
    VUINT32 ctrCountInit[4];
    VUINT32 ctrKey[4];
    VUINT32 startCp;
    VUINT32 status;
    VUINT32 intEn;
    VUINT32 ctrCountMask[4];
    VUINT32 res[47];

    VUINT32 txDmaAddr;
    VUINT32 txDmaLen;
    VUINT32 txDmaCtrl;
    VUINT32 txFifoLevelChk;
    VUINT32 txFifoOp;
    VUINT32 txFifoStatus;
    VUINT32 txFifoData;
    VUINT32 res2[57];

    VUINT32 rxDmaAddr;
    VUINT32 rxDmaLen;
    VUINT32 rxDmaCtrl;
    VUINT32 rxFifoLevelChk;
    VUINT32 rxFifoOp;
    VUINT32 rxFifoStatus;
    VUINT32 rxFifoData;
}AES_REG;

/* AES_MODE_CONFIG */
#define AES_ENABLE          0x01
#define AES_RESET_SETUP     0x02
#define AES_RESET_CLEAR     0x00
#define AES_LITTLE_ENDIAN   0x04
#define AES_CTR_MODE        0x08

/* AES_TX _DMA_CTRL and AES_RX _DMA_CTRL */
#define AES_IO_MODE         0x01
#define AES_DMA_MODE        0x00
#define AES_READ_FIFO       0x02
#define AES_WRITE_FIFO      0x00
#define AES_RW_BIG_ENDIAN   0x08
#define AES_FLUSH_RX_FIFO   0x04

/* AES_START_CP */
#define AES_START           0x01
#define AES_TX_DMA_START    0x02
#define AES_RX_DMA_START    0x04

/* AES_STATUS */
#define AES_COMPUTE_COMPLETED     0x01
#define AES_TX_DMA_COMPLETED      0x02
#define AES_RX_DMA_COMPLETED      0x04

/* AES_TX _FIFO_STATUS and AES_RX _FIFO_STATUS */
#define	AES_FIFO_EMPTY	          0x2
#define	AES_FIFO_FULL	          0x1


#endif /* _AES_H_ */
