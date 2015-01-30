/******************************************************************************
 * soc_otp.h - Register and bit definitions for the DS_OTP
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef __ARMM3_OTP_H__
#define __ARMM3_OTP_H__

#define _DS_OTP_BASE 0x18260000

#define OTP_BR_STATUS		(_DS_OTP_BASE + 0x0000)
#define OTP_BR_CONFIG		(_DS_OTP_BASE + 0x0004)
#define OTP_BR_LOCK_BITS0	(_DS_OTP_BASE + 0x0008)
#define OTP_BR_LOCK_BITS1	(_DS_OTP_BASE + 0x000C)
#define OTP_BR_LOCK_BITS2	(_DS_OTP_BASE + 0x0010)
#define OTP_BR_LOCK_BITS3	(_DS_OTP_BASE + 0x0014)
#define OTP_BR_BOOTSTRAP0	(_DS_OTP_BASE + 0x001C)
#define OTP_BR_BOOTSTRAP1	(_DS_OTP_BASE + 0x0020)
#define OTP_STATUS		(_DS_OTP_BASE + 0x0800)
#define OTP_CMD	CMD		(_DS_OTP_BASE + 0x0804)
#define OTP_TESTMODE		(_DS_OTP_BASE + 0x0808)
#define OTP_TIMING_GRAN		(_DS_OTP_BASE + 0x0818)

#endif /* __ARMM3_OTP_H__ */
