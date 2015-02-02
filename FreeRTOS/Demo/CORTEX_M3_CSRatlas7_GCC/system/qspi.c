/******************************************************************************
 * qspi.c - Driver for Atlas7 QSPI
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#include "ctypes.h"
#include "debug.h"
#include "io.h"

#include "soc_qspi.h"
#include "soc_pwrc.h"
#include "soc_timer.h"
#include "soc_ioc.h"
#include "soc_iobridge.h"

static int qspi_ready_wait(void)
{
	while ((SOC_REG(A7DA_QSPI_STAT) & 0x8) == 0)
		;
	return 0;
}

void qspi_set_clock(int clk)
{
	u32 regval = SOC_REG(A7DA_QSPI_CTRL);

	regval &= 0x0fffffff;
	regval |= clk << 28;
	SOC_REG(A7DA_QSPI_CTRL) = regval;
}

void qspi_set_mode(int mode)
{
	u32 regval = SOC_REG(A7DA_QSPI_CTRL);

	regval &= 0xf5ffffff;
	regval |= mode << 25;
	SOC_REG(A7DA_QSPI_CTRL) = regval;
}

void qspi_set_clk_delay(int clk_delay)
{
	u32 regval = SOC_REG(A7DA_QSPI_CTRL);

	regval &= 0xffffff00;
	regval |= (clk_delay & 0xff);
	SOC_REG(A7DA_QSPI_CTRL) = regval;
}

void qspi_set_work_mode(int rd_op, int wrt_op, int ext_addr)
{
	SOC_REG(A7DA_QSPI_DEFMEM) =
		(rd_op & 0x7) | (wrt_op & 0x7) << 3 | ext_addr << 6;
}

void qspi_set_dummy(int r2io, int r4io)
{
	u32 regval = SOC_REG(A7DA_QSPI_RDC);

	regval &= 0x700;
	regval |= (r2io & 0xf) | (r4io & 0xf) << 4;
	SOC_REG(A7DA_QSPI_RDC) = regval;
}

void qspi_set_rx_delay(int rx_delay)
{
	u32 regval = SOC_REG(A7DA_QSPI_RDC);

	regval &= 0xff;
	regval |= (rx_delay & 0x3) << 8;
	SOC_REG(A7DA_QSPI_RDC) = regval;
}

void qspi_enter_32addr(void)
{
	qspi_ready_wait();
	SOC_REG(A7DA_QSPI_CICFG) = 0xe1b7;
}

void qspi_leave_32addr(void)
{
	qspi_ready_wait();
	SOC_REG(A7DA_QSPI_CICFG) = 0xe1e9;
}

void qspi_set_xip_base(int base)
{
	SOC_REG(A7DA_QSPI_XOTF_BASE) = base;
}

void qspi_switch_host(void)
{
	int i;

	SOC_REG(A7DA_QSPI_XOTF_EN) = 0;
	us_wait(10);
	qspi_ready_wait();
}

void qspi_switch_xotf(void)
{
	qspi_ready_wait();
	SOC_REG(A7DA_QSPI_XOTF_EN) = 1;
}

void qspi_init(void)
{
	/*enable clock*/
	DebugMsg("enable QSPI clock\r\n");
	iobridge_register_write(A7DA_PWRC_SPI0_CLK_EN, 0x1);

	DebugMsg("Set QSPI IOC\r\n");
	ioc_enable_qspi_mux();

	/*config QSPI control register
	set Default Memory Register
	*/
	SOC_REG(A7DA_QSPI_DEFMEM) = 0;

	/*After write to DMR, need wait at least 4 clock cycles*/
	us_wait(1);

	/*Disable XOTF for safety
	Wait QSPI controller ready for next command
	*/
	qspi_switch_host();
	us_wait(1);
	/*set Control Register, clock_div =7, 80/8=10MHz*/
	SOC_REG(A7DA_QSPI_CTRL) = 0x70101080;

	/*set rx_delay*/
	SOC_REG(A7DA_QSPI_RDC) = 0xa8 | (0x7) << 8;

	SOC_REG(A7DA_QSPI_DELAY_LINE) = 0;
}

int qspi_erase_sector(u32 flash_addr)
{
	int i = 0;

	qspi_ready_wait();

	SOC_REG(A7DA_QSPI_ACCRR0) = flash_addr;
	SOC_REG(A7DA_QSPI_ACCRR1) = 0;
	SOC_REG(A7DA_QSPI_ACCRR2) = 0x2;
	us_wait(10);

	qspi_ready_wait();

    return 0;
}

void qspi_erase_flash(u32 flash_addr, int size)
{
	int i = 0;
	int addr = flash_addr;

	for (i=0; i < size;) {
		qspi_erase_sector(addr);
		i += 0x1000;
		addr += 0x1000;
	}
}


void qspi_io_write(u32 flash_addr, const u32 *source, u32 size)
{
	int i;

	qspi_ready_wait();

	SOC_REG(A7DA_QSPI_ACCRR0) = flash_addr;
	SOC_REG(A7DA_QSPI_ACCRR1) = size;
	SOC_REG(A7DA_QSPI_ACCRR2) = 0x1;

	for (i = 0; i < size/sizeof(int); i++) {
		while ((SOC_REG(A7DA_QSPI_STAT) & 0x2) == 0)
			;
		SOC_REG(A7DA_QSPI_RWDATA) = source[i];
	}
}

void qspi_io_read(u32 flash_addr, u32 *dest, u32 size)
{
	int i;

	qspi_ready_wait();

	SOC_REG(A7DA_QSPI_ACCRR0) = flash_addr;
	SOC_REG(A7DA_QSPI_ACCRR1) = size;
	SOC_REG(A7DA_QSPI_ACCRR2) = 0x0;

	for (i = 0; i < size/sizeof(int); i++) {
		while ((SOC_REG(A7DA_QSPI_STAT) & 0x1) == 0)
			;
		dest[i] = SOC_REG(A7DA_QSPI_RWDATA);
	}
}
