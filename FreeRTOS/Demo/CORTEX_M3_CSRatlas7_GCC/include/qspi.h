/******************************************************************************
 * qspi.h - Header for qspi.
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef __QSPI_H__
#define __QSPI_H__

void qspi_set_clock(int clk);
void qspi_set_mode(int mode);
void qspi_set_clk_delay(int clk_delay);
void qspi_set_work_mode(int rd_op, int wrt_op, int ext_addr);
void qspi_set_dummy(int r2io, int r4io);
void qspi_set_rx_delay(int rx_delay);
void qspi_enter_dpm(void);
void qspi_leave_dpm(void);
void qspi_enter_32addr(void);
void qspi_leave_32addr(void);
void qspi_set_xip_base(int base);
void qspi_switch_host(void);
void qspi_switch_xotf(void);
void qspi_init(void);
int qspi_erase_sector(u32 flash_addr);
void qspi_erase_flash(u32 flash_addr, int size);
void qspi_io_write(u32 flash_addr, const u32 *source, u32 size);
void qspi_io_read(u32 flash_addr, u32 *dest, u32 size);
void qspi_boost(void);
void qspi_enable_xip_from_wakeup(void);

#endif	/* __QSPI_H__ */
