/******************************************************************************
 * uart.c - Uart driver for Atlas7 M3 core
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#include "ctypes.h"
#include "io.h"
#include "misclib.h"

#include "soc_uart.h"
#include "soc_timer.h"
#include "soc_clkc.h"
#include "soc_ioc.h"

#define UART_SAMPLE_DIV_LIMIT   0x41

typedef char * va_list;
#define _INTSIZEOF(n)   ((sizeof(n) + sizeof(int) - 1) & ~(sizeof(int) - 1))
#define va_start(ap,v)  (ap = (va_list)&v + _INTSIZEOF(v))
#define va_arg(ap,t)    (*(t *)((ap += _INTSIZEOF(t)) - _INTSIZEOF(t)))
#define va_end(ap)      (ap = (va_list)0)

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

void DbgPutString(const char *str)
{
	while (*str)
		uartWriteByte(*str++);
}

static void pOutputByte(u8 c)
{
	uartWriteByte(c);
}


static void pOutputNumHex (ulong n, long depth)
{
	if (depth)
		depth--;

	if ((n & ~0xf) || depth) {
		pOutputNumHex(n >> 4, depth);
		n &= 0xf;
	}

	if (n < 10)
		pOutputByte((u8)(n + '0'));
	else
		pOutputByte((u8)(n - 10 + 'A'));
}

void pOutputNumDecimal (ulong n)
{
	if (n >= 10) {
		pOutputNumDecimal(n / 10);
		n %= 10;
	}
	pOutputByte((u8)(n + '0'));
}

static void OutputString (const u8 *s)
{
	while (*s)

		uartWriteByte(*s++);
}

void _DebugMsg (char *sz, ...)
{
	u8 c;
	va_list vl;

	va_start(vl, sz);

	while (*sz) {
		c = *sz++;
		switch (c) {
		case '%':
			c = *sz++;
			switch (c) {
			case 'x':
				pOutputNumHex(va_arg(vl, ulong), 0);
				break;
			case 'B':
				pOutputNumHex(va_arg(vl, ulong), 2);
				break;
			case 'H':
				pOutputNumHex(va_arg(vl, ulong), 4);
				break;
			case 'X':
				pOutputNumHex(va_arg(vl, ulong), 8);
				break;
			case 'd':
				{
					long	l;

					l = va_arg(vl, long);
					if (l < 0) {
						pOutputByte('-');
						l = - l;
					}
					pOutputNumDecimal((ulong)l);
				}
				break;
			case 'u':
				pOutputNumDecimal(va_arg(vl, ulong));
				break;
			case 's':
				OutputString(va_arg(vl, u8 *));
				break;
			case '%':
				pOutputByte('%');
				break;
			case 'c':
				c = va_arg(vl, u8);
				pOutputByte(c);
				break;

			default:
				pOutputByte(' ');
				break;
			}
			break;
		case '\r':
			if (*sz == '\n')
				sz ++;
			c = '\n';
			/* fall through */
		case '\n':
			pOutputByte('\r');
			/* fall through */
		default:
			pOutputByte(c);
		}
	}

	va_end(vl);
}
