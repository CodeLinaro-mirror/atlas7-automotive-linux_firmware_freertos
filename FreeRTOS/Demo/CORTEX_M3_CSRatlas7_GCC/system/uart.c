/******************************************************************************
 * uart.c - Uart driver for Atlas7 M3 core
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#include "FreeRTOS.h"
#include "task.h"

#include "ctypes.h"
#include "io.h"

#include "soc_uart.h"
#include "soc_timer.h"
#include "soc_clkc.h"
#include "soc_ioc.h"

#define UART_SAMPLE_DIV_LIMIT   0x41

static u32 CalBaudRate(u32 BaudRate, u32 IOClk)
{
	int ioclkDiv = 0, sampleDiv = 0;
	int tmp = 0, i = 0, div = 0, delta = IOClk;

	if (0 == BaudRate)
		return 0;

	for (i = 16; i < UART_SAMPLE_DIV_LIMIT; i++) {
		 /* round */
		div = (IOClk + (BaudRate * i) / 2) / (BaudRate * i);
		tmp = IOClk - div * BaudRate * i;
		tmp = (tmp > 0 ? tmp : (-tmp));

		if (delta > tmp) {
			delta = tmp;
			/* io clk div in doc */
			ioclkDiv = div - 1;
			/* sample div in doc */
			sampleDiv = i - 1;
		}

		if (!tmp)
			break;
	}

	return ioclkDiv | (sampleDiv << 16);
}

void atlas7_uart_init(u32 u_baudrate, u32 ioclk)
{
	/* enable uart clock */
	clkc_enable_uart_io();

	/* enable uart pin mux */
	ioc_enable_uart_mux();

	SOC_REG(A7DA_UART_DIVISOR) = CalBaudRate(u_baudrate, ioclk);

	us_wait(10);

	/* 8 data bits, 1 stop bit, no parity bit */
	SOC_REG(A7DA_UART_LINE_CTRL) = 0x00000003;

	SOC_REG(A7DA_UART_TX_DMA_IO_CTRL) = UART_TX_IO_MODE;
	SOC_REG(A7DA_UART_RX_DMA_IO_CTRL) = UART_RX_IO_MODE;
	SOC_REG(A7DA_UART_TX_DMA_IO_LEN) = 0;
	SOC_REG(A7DA_UART_RX_DMA_IO_LEN) = 0;

	SOC_REG(A7DA_UART_TXFIFO_CTRL) = 0x08 ;
	SOC_REG(A7DA_UART_RXFIFO_CTRL) = 0x10 ;

	SOC_REG(A7DA_UART_TXFIFO_LEVEL_CHK) =
			0x06 | (0x04 << 10) | (0x02 << 20);
	SOC_REG(A7DA_UART_RXFIFO_LEVEL_CHK) =
			0x02 | (0x04 << 10) | (0x06 << 20);

	/* FIFO Reset */
	SOC_REG(A7DA_UART_TXFIFO_OP) = UART_TXFIFO_RESET;
	SOC_REG(A7DA_UART_RXFIFO_OP) = UART_RXFIFO_RESET;

	/* FIFO Start */
	SOC_REG(A7DA_UART_TXFIFO_OP) = UART_TXFIFO_START;
	SOC_REG(A7DA_UART_RXFIFO_OP) = UART_RXFIFO_START;

	us_wait(10);

	SOC_REG(A7DA_UART_TXRX_ENA_REG) = UART_RX_EN | UART_TX_EN;

	/* clear all pending uart interrupts */
	SOC_REG(A7DA_UART_INT_STATUS) = UART_INT_MASK_ALL;
}

void uartWriteByte(u8 ch)
{
	while(SOC_REG(A7DA_UART_TXFIFO_STATUS) & UART_TXFIFO_FULL);

	SOC_REG(A7DA_UART_TXFIFO_DATA) = (ulong)ch;
}

char uartReadByte(void)
{
	u8 ch = 0;
	while(SOC_REG(A7DA_UART_RXFIFO_STATUS) & UART_RXFIFO_EMPTY);

	ch = SOC_REG(A7DA_UART_RXFIFO_DATA);
	return ch;
}
