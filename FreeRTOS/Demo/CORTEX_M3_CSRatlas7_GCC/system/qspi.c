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

#ifdef __M3_INDEPENDENT__
#define __RUN_SECTION	__on_spram
#else
#define __RUN_SECTION
#endif
/* QSPI control register defines */
#define QSPI_CLK_DELAY(x)	(((x) & 0xFF) << 0)
#define QSPI_RX_FIFO_THD(x)	(((x) & 0xFF) << 8)
#define QSPI_TX_FIFO_THD(x)	(((x) & 0xFF) << 16)
#define QSPI_ENTER_DPM		BIT24
/* SPI MODE: 1: CPOL=1, CPHA=1; 0: CPOL=0, CPHA=0 */
#define QSPI_SPI_MODE		BIT25
#define QSPI_SOFT_RESET		BIT26
#define QSPI_CLK_DIV_MASK	0xF
#define QSPI_CLK_DIV(x)		(((x) &\
				QSPI_CLK_DIV_MASK) << 28)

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
#define QSPI_DEF_MEM_READ_OPCODE(x)	(((x) &\
				QSPI_READ_OPCODE_MASK) << 0)
#define QSPI_PP			0
#define QSPI_PP2O		1
#define QSPI_PP4O		2
#define QSPI_PP4IO		3
#define QSPI_WRITE_OPCODE_MASK	0x7
#define QSPI_WRITE_OPCODE_OFFSET 3
#define QSPI_DEF_MEM_WRITE_OPCODE(x)	(((x) &\
				QSPI_WRITE_OPCODE_MASK) << 3)
#define QSPI_DEF_MEM_ATTR_32	BIT6
#define QSPI_DEF_MEM_ATTR_DPM	BIT7
#define QSPI_DEF_MEM_CHIP_SELECT(x)	(((x) & 0x7) << 8)
#define QSPI_DEF_MEM_AUTO_ID	BIT11

/* QSPI custom instruction setup register defines */
#define QSPI_CI_OPCODE(x)	(((x) & 0xFF) << 0)
#define QSPI_CI_LENGTH(x)	(((x + 1) & 0xF) << 8)
#define QSPI_CI_SPI_WPN		BIT(12)
#define QSPI_CI_SPI_HOLDN	BIT(13)
#define QSPI_CI_CHECK_WIP	BIT(14)
#define QSPI_CI_WREN		BIT(15)

/* QSPI read dummy cycles register defines */
#define QSPI_RX_DELAY_MAX	0x7
#define QSPI_RDC_READ2IO(x)	(((x) & 0xF) << 0)
#define QSPI_RDC_READ4IO(x)	(((x) & 0xF) << 4)
#define QSPI_RX_DELAY(x)	(((x) & 0x7) << 8)

/* QSPI XOTF enable register defines */
#define QSPI_XOTF_DEACTIVATED	(0x0 << 0)
#define QSPI_XOTF_ACTIVATED	(0x1 << 0)

#define QSPI_SOUCRCE_CLK	160000000

/* SPI Flash Device Table */
struct nor_flash_info {
	char            *name;
	/*
	 * JEDEC id zero means "no ID" (most older chips); otherwise it has
	 * a high byte of zero plus three data bytes: the manufacturer id,
	 * then a two byte device id.
	 */
	u32             jedec_id;
	u16             ext_id;
	/*
	 * dummy_2b is for read2io dummy cycles
	 * dummy_4b is for read4io dummy cycles
	 */
	u8		dummy_2b;
	u8		dummy_4b;
	int		(*quad_enable)();
};

static void qspi_nor_macronix_quad_enable();

struct nor_flash_info flash_types[] = {
	/* default */
	{ "default", 0, 0, 8, 8, 0},
	/* Micron n25xxx */
	{ "n25q256a", 0x20ba19, 0, 8, 10, 0},
	/*Micronix mx25xx */
	{ "mx25l25635f", 0xc22019, 0, 4, 6, (void *)qspi_nor_macronix_quad_enable},
	/* Sentinel */
	{},
};


static inline void qspi_ready_wait(void)
{
	while ((SOC_REG(A7DA_QSPI_STAT) & QSPI_REQUEST_RDY) == 0);
}

void __RUN_SECTION qspi_custom_out(u32 command, u8 *data_buf, u32 size)
{
	u8 *buf = data_buf;
	u32 data = 0;
	int len = size;
	int idx = 0;

	qspi_ready_wait();

	if (len > 0) {
		idx = 0;
		data = 0;
		while((len > 0) && (idx < 4)) {
			data |= buf[idx] << (idx * 8);
			idx++;
			len--;
		}
		SOC_REG(A7DA_QSPI_CIDR0) = data;
	}
	if (len > 0) {
		idx = 0;
		data = 0;
		buf += sizeof(u32);
		while((len > 0) && (idx < 4)) {
			data |= buf[idx] << (idx * 8);
			idx++;
			len--;
		}
		SOC_REG(A7DA_QSPI_CIDR1) = data;
	}
	SOC_REG(A7DA_QSPI_CICFG) = QSPI_CI_OPCODE(command) |
			QSPI_CI_LENGTH(size) | QSPI_CI_SPI_HOLDN |
			QSPI_CI_CHECK_WIP;

	qspi_ready_wait();
}

void __RUN_SECTION qspi_custom_in(u32 command, u8 *data_buf, u32 size)
{
	u8 *buf = data_buf;
	u32 data = 0;
	u32 len = size;
	int idx = 0;
	u8 *pbytes = (u8 *)&data;

	qspi_ready_wait();

	SOC_REG(A7DA_QSPI_CICFG) = QSPI_CI_OPCODE(command) |
			QSPI_CI_LENGTH(size) | QSPI_CI_SPI_HOLDN |
			QSPI_CI_CHECK_WIP;

	qspi_ready_wait();

	if (len > 0) {
		data = SOC_REG(A7DA_QSPI_CIDR0);
		idx = 0;
		while((len > 0) && (idx < 4))
		{
			buf[idx] = pbytes[idx];
			idx++;
			len--;
		}
	}
	if (len > 0) {
		buf += sizeof(u32);
		data = SOC_REG(A7DA_QSPI_CIDR1);
		idx = 0;
		while((len > 0) && (idx < 4))
		{
			buf[idx] = pbytes[idx];
			idx++;
			len--;
		}
	}
}


#define SPINOR_OP_WREN		0x06	/* Write enable */
#define SPINOR_OP_RDSR		0x05	/* Read status register */
#define SPINOR_OP_WRSR		0x01	/* Write status register 1 byte */
#define QSPI_MACRONIX_QUAD_EN_BIT	(0x1<<6)
void __RUN_SECTION qspi_nor_macronix_quad_enable()
{
	u8 val = 0;

	qspi_custom_in(SPINOR_OP_RDSR, &val, 1);

	qspi_custom_out(SPINOR_OP_WREN, 0, 0);

	val |= QSPI_MACRONIX_QUAD_EN_BIT;
	qspi_custom_out(SPINOR_OP_WRSR, &val, 1);

	val = 0;
	qspi_custom_in(SPINOR_OP_RDSR, &val, 1);
#ifndef __M3_INDEPENDENT__
	if (!(val > 0 && (val & QSPI_MACRONIX_QUAD_EN_BIT)))
		DebugMsg("Macronix Quad bit not set\r\n");
#endif
}

#define SPINOR_OP_RDID		0x9f	/* Read JEDEC ID */
void __RUN_SECTION qspi_nor_read_jedec(u8 *jedec, u32 size)
{
	u8 cmd = SPINOR_OP_RDID;

	qspi_custom_out(cmd, 0, 0);
	qspi_custom_in(cmd, jedec, size);
}

struct nor_flash_info * __RUN_SECTION qspi_nor_jedec_probe(void)
{
	struct nor_flash_info	*info;
	u16                     ext_jedec;
	u32			jedec;
	u8			id[5];

	qspi_nor_read_jedec(id, 5);

	jedec     = id[0] << 16 | id[1] << 8 | id[2];
	/*
	 * JEDEC also defines an optional "extended device information"
	 * string for after vendor-specific data, after the three bytes
	 * we use here. Supporting some chips might require using it.
	 */
	ext_jedec = id[3] << 8  | id[4];

#ifndef __M3_INDEPENDENT__
	DebugMsg("JEDEC =  0x%x [%x %x %x %x %x]\r\n",
		jedec, id[0], id[1], id[2], id[3], id[4]);
#endif
	for (info = flash_types; info->name; info++) {
		if (info->jedec_id == jedec) {
			if (info->ext_id && info->ext_id != ext_jedec)
				continue;
			return info;
		}
	}
#ifndef __M3_INDEPENDENT__
	DebugMsg("Unrecognized JEDEC id %06x\r\n", jedec);
#endif
	return NULL;
}

void qspi_set_clock(int clk)
{
	u32 regval = SOC_REG(A7DA_QSPI_CTRL);
	u32 speed_hz, clk_delay;

	regval &= 0x0fffff00;
	regval |= clk << 28;

	speed_hz = QSPI_SOUCRCE_CLK / (2 * (clk + 1));
 	clk_delay = 9 * (1000000000 / speed_hz);
	if( clk_delay < 100)
		clk_delay = 100;
	clk_delay = clk_delay / (1000000000/ QSPI_SOUCRCE_CLK);
	if( clk_delay > 255)
		clk_delay = 255;

	regval |= clk_delay;
	SOC_REG(A7DA_QSPI_CTRL) = regval;
	/*
	DebugMsg("qspi controll register is 0x%x\r\n", (UINT32)SOC_REG(A7DA_QSPI_CTRL));
	*/
}

void qspi_set_mode(int mode)
{
	u32 regval = SOC_REG(A7DA_QSPI_CTRL);

	regval &= 0xf5ffffff;
	regval |= mode << 25;
	SOC_REG(A7DA_QSPI_CTRL) = regval;
	/*DebugMsg("qspi controll register is 0x%x\r\n", (UINT32)SOC_REG(A7DA_QSPI_CTRL));*/
}

void qspi_set_clk_delay(int clk_delay)
{
	u32 regval = SOC_REG(A7DA_QSPI_CTRL);

	regval &= 0xffffff00;
	regval |= (clk_delay & 0xff);
	SOC_REG(A7DA_QSPI_CTRL) = regval;
	/*DebugMsg("qspi controll register is 0x%x\r\n", (UINT32)SOC_REG(A7DA_QSPI_CTRL));*/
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
	/*DebugMsg("qspi dummy register is 0x%x\r\n", (UINT32)SOC_REG(A7DA_QSPI_RDC));*/
}

void qspi_set_rx_delay(int rx_delay)
{
	u32 regval = SOC_REG(A7DA_QSPI_RDC);

	regval &= 0xff;
	regval |= (rx_delay & 0x7) << 8;
	SOC_REG(A7DA_QSPI_RDC) = regval;
	/*DebugMsg("qspi dummy register is 0x%x\r\n", (UINT32)SOC_REG(A7DA_QSPI_RDC));*/
}

void qspi_enter_dpm(void)
{
	u32 regval = SOC_REG(A7DA_QSPI_CTRL);

	SOC_REG(A7DA_QSPI_DEFMEM) = 1<<7;

	regval |= QSPI_ENTER_DPM;
	qspi_ready_wait();
	DebugMsg("qspi ctl register is 0x%x\r\n", (UINT32)SOC_REG(A7DA_QSPI_CTRL));
	DebugMsg("qspi ddpm register is 0x%x\r\n", (UINT32)SOC_REG(A7DA_QSPI_DDPM));
	SOC_REG(A7DA_QSPI_CTRL) = regval;
	DebugMsg("qspi ctl register is 0x%x\r\n", (UINT32)SOC_REG(A7DA_QSPI_CTRL));
}

void qspi_leave_dpm(void)
{
	u32 regval = SOC_REG(A7DA_QSPI_CTRL);

	regval &= ~QSPI_ENTER_DPM;
	SOC_REG(A7DA_QSPI_CTRL) = regval;
	DebugMsg("qspi ctl register is 0x%x\r\n", (UINT32)SOC_REG(A7DA_QSPI_CTRL));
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
	struct nor_flash_info *info;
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

	info = qspi_nor_jedec_probe();
	if(0 != info->quad_enable)
		info->quad_enable();
}

int qspi_erase_sector(u32 flash_addr)
{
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

void __on_retain qspi_enable_xip_from_wakeup(void)
{
	iobridge_register_write(A7DA_PWRC_SPI0_CLK_EN, 0x1);
	ioc_enable_qspi_mux();

	/* Disable QSPI XOTF mode */
	SOC_REG(A7DA_QSPI_XOTF_EN) &= ~QSPI_XOTF_ACTIVATED;
	SOC_REG(A7DA_QSPI_XOTF_EN) |= QSPI_XOTF_DEACTIVATED;

	/* Restore QSPI configuration registers */
	SOC_REG(A7DA_QSPI_CTRL) = MEM(PM_ARG_QSPI_REG_CTRL);
	SOC_REG(A7DA_QSPI_RDC) = MEM(PM_ARG_QSPI_REG_RDC);
	SOC_REG(A7DA_QSPI_DEFMEM) = MEM(PM_ARG_QSPI_REG_DEFMEM);
	SOC_REG(A7DA_QSPI_DELAY_LINE) = MEM(PM_ARG_QSPI_REG_DELAY_LINE);

	/* Check for ready */
	qspi_ready_wait();

	/* Enable XOTF */
	SOC_REG(A7DA_QSPI_XOTF_EN) |= QSPI_XOTF_ACTIVATED;
}

void __on_spram qspi_boost(void)
{
	u32 to_us;
	struct nor_flash_info	*info;

	/* Disable QSPI XOTF mode */
	SOC_REG(A7DA_QSPI_XOTF_EN) &= ~QSPI_XOTF_ACTIVATED;
	SOC_REG(A7DA_QSPI_XOTF_EN) |= QSPI_XOTF_DEACTIVATED;

	/* Wait 10 us for QSPI controller ready */
	to_us = os_get_current_tick() + 11;
	while (os_get_current_tick() < to_us);

	info = qspi_nor_jedec_probe();
	if (!info)  {
		/* keep 1 bit and default clock, re-rnable XIP */
		SOC_REG(A7DA_QSPI_XOTF_EN) |= QSPI_XOTF_ACTIVATED;
		return;
	}

	/* Check for ready */
	qspi_ready_wait();

	/* Wait 1 us for QSPI controller ready */
	to_us = os_get_current_tick() + 2;
	while (os_get_current_tick() < to_us);

	/* Configure QSPI Registers, save for Power Management Wake up */
	/* set Control Register, clock_div =0, 160/2=80MHz*/
	MEM(PM_ARG_QSPI_REG_CTRL) = QSPI_CLK_DIV(0) | QSPI_TX_FIFO_THD(0x10) |
				QSPI_RX_FIFO_THD(0x10) | QSPI_CLK_DELAY(0x12);
	SOC_REG(A7DA_QSPI_CTRL) = MEM(PM_ARG_QSPI_REG_CTRL);

	/* set rx_delay*/
	MEM(PM_ARG_QSPI_REG_RDC) = QSPI_RX_DELAY(0x1) |
				QSPI_RDC_READ4IO(info->dummy_4b) |
				QSPI_RDC_READ2IO(info->dummy_2b);
	SOC_REG(A7DA_QSPI_RDC) = MEM(PM_ARG_QSPI_REG_RDC);

	/* enable 4 bit mode */
	MEM(PM_ARG_QSPI_REG_DEFMEM) = QSPI_DEF_MEM_READ_OPCODE(QSPI_READ4IO);
	SOC_REG(A7DA_QSPI_DEFMEM) = MEM(PM_ARG_QSPI_REG_DEFMEM);

	MEM(PM_ARG_QSPI_REG_DELAY_LINE) = 0;
	SOC_REG(A7DA_QSPI_DELAY_LINE) = MEM(PM_ARG_QSPI_REG_DELAY_LINE);

	if(0 != info->quad_enable)
		info->quad_enable();

	/* Check for ready */
	qspi_ready_wait();

        /* Enable XIP */
        SOC_REG(A7DA_QSPI_XOTF_EN) |= QSPI_XOTF_ACTIVATED;
}
