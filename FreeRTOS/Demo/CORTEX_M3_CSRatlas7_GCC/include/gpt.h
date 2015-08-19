/*
 * Gpt.h - Driver for Atlas7 Timer Controller
 *
 * Copyright (c) 2015-2016, The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *    * Redistributions of source code must retain the above copyright
 *      notice, this list of conditions and the following disclaimer.
 *
 *    * Redistributions in binary form must reproduce the above
 *      copyright notice, this list of conditions and the following
 *      disclaimer in the documentation and/or other materials provided
 *      with the distribution.
 *
 *    * Neither the name of The Linux Foundation nor the names of its
 *      contributors may be used to endorse or promote products derived
 *      from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
 * IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef GPT_H_
#define GPT_H_
/* ================================================ [ INC   ] ====================================================== */
#include "ctypes.h"
#include "errno.h"
/* ================================================ [ MACRO ] ====================================================== */
#define GPT_MAX_TIMER 6

/* ================================================ [ TYPE  ] ====================================================== */
typedef enum
{
    eGptChipA,
    eGptChipB,
    eGptChipMax
}eGptChipId;

/* Callback function of GPT timer interrupts */
typedef void ( xGptTimerISR )( eGptChipId eChipId,uint8_t ucGptIdx,void *pxData);

typedef struct
{
    uint16_t TIMER_DIV;
    uint8_t  LOOP_EN;
    uint8_t  INTR_EN;

    uint32_t uxPeriod;
}xGptParameter;

/* ================================================ [ DATA  ] ====================================================== */
/* ================================================ [ FUNC  ] ====================================================== */
int32_t xGptInitialize( eGptChipId eChipId );
void    vGptDeinitialize( eGptChipId eChipId );

void    vGptUnRegisterInterrupt( eGptChipId eChipId, uint8_t ucGptIdx );
int32_t xGptRegisterInterrupt( xGptTimerISR *pxGptIsr, eGptChipId eChipId, uint8_t ucGptIdx, void *pxData );

int32_t xGptStartTimer( eGptChipId eChipId, uint8_t ucGptIdx, xGptParameter* pxParam );
void    vGptStopTimer( eGptChipId eChipId, uint8_t ucGptIdx );

uint32_t vGptGetTimerElapsed( eGptChipId eChipId, uint8_t ucGptIdx );
uint32_t vGptGetTimerRemaining( eGptChipId eChipId, uint8_t ucGptIdx );

void    vGptDebug( eGptChipId eChipId, uint8_t ucGptIdx );

#endif /* GPT_H_ */
