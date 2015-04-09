/******************************************************************************
 * soc_uart.h - Register and bit definitions for the UART
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef __ATLAS7_UART_H__
#define __ATLAS7_UART_H__

#define _UART_REG_BASE 0x18010000

/* Registers of UART */
#define A7DA_UART_LINE_CTRL		(_UART_REG_BASE + 0x0040)
#define A7DA_UART_TXRX_ENA_REG		(_UART_REG_BASE + 0x004C)
#define A7DA_UART_DIVISOR		(_UART_REG_BASE + 0x0050)
#define A7DA_UART_INT_ENABLE_SET	(_UART_REG_BASE + 0x0054)
#define A7DA_UART_INT_STATUS		(_UART_REG_BASE + 0x0058)
#define A7DA_UART_RISC_DSP_MODE		(_UART_REG_BASE + 0x005C)
#define A7DA_UART_INT_ENABLE_CLR	(_UART_REG_BASE + 0x0060)
#define A7DA_UART_TX_DMA_IO_CTRL	(_UART_REG_BASE + 0x0100)
#define A7DA_UART_TX_DMA_IO_LEN		(_UART_REG_BASE + 0x0104)
#define A7DA_UART_TXFIFO_CTRL		(_UART_REG_BASE + 0x0108)
#define A7DA_UART_TXFIFO_LEVEL_CHK	(_UART_REG_BASE + 0x010C)
#define A7DA_UART_TXFIFO_OP		(_UART_REG_BASE + 0x0110)
#define A7DA_UART_TXFIFO_STATUS		(_UART_REG_BASE + 0x0114)
#define A7DA_UART_TXFIFO_DATA		(_UART_REG_BASE + 0x0118)
#define A7DA_UART_RX_DMA_IO_CTRL	(_UART_REG_BASE + 0x0120)
#define A7DA_UART_RX_DMA_IO_LEN		(_UART_REG_BASE + 0x0124)
#define A7DA_UART_RXFIFO_CTRL		(_UART_REG_BASE + 0x0128)
#define A7DA_UART_RXFIFO_LEVEL_CHK	(_UART_REG_BASE + 0x012C)
#define A7DA_UART_RXFIFO_OP		(_UART_REG_BASE + 0x0130)
#define A7DA_UART_RXFIFO_STATUS		(_UART_REG_BASE + 0x0134)
#define A7DA_UART_RXFIFO_DATA		(_UART_REG_BASE + 0x0138)

/* Registers of UART ADD */
#define A7DA_UART_AFC_CTRL		(_UART_REG_BASE + 0x0140)
#define A7DA_UART_RX_DMA_CNTR		(_UART_REG_BASE + 0x0144)
#define A7DA_UART_SWH_DMA_IO		(_UART_REG_BASE + 0x0148)

/* Definition of UART BITs */
#define UART_TX_IO_MODE		0x1
#define UART_RX_IO_MODE		0x1
#define UART_RX_EN		0x1
#define UART_TX_EN		0x2
#define UART_TXFIFO_RESET	0x1
#define UART_TXFIFO_START	0x2
#define UART_RXFIFO_RESET	0x1
#define UART_RXFIFO_START	0x2
#define UART_RXFIFO_EMPTY	0x100
#define UART_TXFIFO_EMPTY	0x40
#define UART_TXFIFO_FULL	0x20
#define UART_RXFIFO_FULL	0x20

#define UART_INT_MASK_ALL	0xFFFF
#define UART_FIFO_FULL		0x20

/* Functions of uart initialize */
void atlas7_uart_init(u32 u_baudrate, u32 ioclk);
char uartReadByte(void);
void uartWriteByte(u8 ch);

#endif /* __ATLAS7_UART_H__ */
