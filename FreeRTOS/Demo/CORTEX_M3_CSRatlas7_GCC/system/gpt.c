/*
 * Gpt.c - Driver for Atlas7 OSTimer Controller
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

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#include "ctypes.h"
#include "debug.h"

#include "soc_irq.h"
#include "core_cm3.h"

#include "soc_timer.h"
#include "gpt.h"

/* ================================================ [ MACRO ] ====================================================== */
/* register file */
#define GPT_REG_CTRL(chip,timer)        SOC_REG(A7DA_TIMER_32COUNTER_0_CTRL+((timer)*4)+((chip)*0x8000))
#define GPT_REG_MATCH(chip,timer)       SOC_REG(A7DA_TIMER_MATCH_0+((timer)*4)+((chip)*0x8000))
#define GPT_REG_MATCH_NUM(chip,timer)   SOC_REG(A7DA_TIMER_32COUNTER_0_MATCH_NUM+((timer)*4)+((chip)*0x8000))
#define GPT_REG_COUNTER(chip,timer)     SOC_REG(A7DA_TIMER_COUNTER_0+((timer)*4)+((chip)*0x8000))
#define GPT_REG_INT_STATUS(chip)        SOC_REG(A7DA_TIMER_INTR_STATUS+((chip)*0x8000))

#define GPT_REG_WATCHDOG_2ND_MATCH(chip)    SOC_REG(A7DA_TIMER_MATCH_WD+((chip)*0x8000))
#define GPT_REG_WATCHDOG_2ND_COUNTER(chip)  SOC_REG(A7DA_TIMER_COUNTER_WD+((chip)*0x8000))
#define GPT_REG_WATCHDOG_STATUS(chip)       SOC_REG(A7DA_TIMER_WATCHDOG_STATUS+((chip)*0x8000))
#define GPT_REG_WATCHDOG_EN(chip)           SOC_REG(A7DA_TIMER_WATCHDOG_EN+((chip)*0x8000))
#define GPT_REG_WATCHDOG_CTRL(chip)         SOC_REG(A7DA_TIMER_32COUNTER_WD_CTRL+((chip)*0x8000))

#define IS_GPT_TIMER_STARTED(chip,timer)  (0 != (GPT_REG_CTRL(chip,timer)&0x1))

#define GPT_ISR(id,chip,timer)                  \
    void INT_TIMER_##id##_Handler(void)         \
    {                                           \
        prvGptIshHandler(chip,timer);           \
    }

//#define GPT_ENABLE_LOCK
//#define GPT_DEBUG_MSG(f,...) DebugMsg(f, ##__VA_ARGS__)

#ifndef GPT_DEBUG_MSG
#define GPT_DEBUG_MSG(f,...)
#endif

/* bit offset in CTRL register */
#define BOF_TIMER_DIV  16
#define BOF_LOOP_EN     2
#define BOF_INTR_EN     1
#define BOF_COUNT_EN    0

/* ================================================ [ TYPE  ] ====================================================== */
typedef struct GPT_CHIP_INFO
{
    uint8_t ucIrq[GPT_MAX_TIMER];
} xGptChipInfo;

typedef struct GPT_CHIP
{
    #ifdef GPT_ENABLE_LOCK
    SemaphoreHandle_t xLock;
    #endif
    void *pxGptIsrDataList[ GPT_MAX_TIMER ];
    xGptTimerISR *pxGptIsrList[ GPT_MAX_TIMER ];
    const xGptChipInfo *pxHwInfo;
} xGptChip;

/* ================================================ [ DECL  ] ====================================================== */
static void prvGptIshHandler(eGptChipId eChipID,uint8_t ucTimerIdx);
/* ================================================ [ DATA  ] ====================================================== */
static xGptChip *pxGptChipList[ eGptChipMax ];
static const xGptChipInfo xGptChipHwInfoList[eGptChipMax] =
{
    {{INT_TIMER_0_IRQn,INT_TIMER_1_IRQn,INT_TIMER_2_IRQn,INT_TIMER_3_IRQn,INT_TIMER_4_IRQn, INT_TIMER_5_IRQn }},
    {{INT_TIMER_6_IRQn,INT_TIMER_7_IRQn,INT_TIMER_8_IRQn,INT_TIMER_9_IRQn,INT_TIMER_10_IRQn,INT_TIMER_11_IRQn}}
};
/* ================================================ [ FUNC  ] ====================================================== */
static void prvGptIshHandler(eGptChipId eChipId,uint8_t ucTimerIdx)
{
    xGptTimerISR *pxIsrCallback;
    void *pxIsrData;
    uint8_t ucIrq;
    xGptChip *pxGptChip;
    pxGptChip = pxGptChipList[ eChipId ];
    ucIrq = pxGptChip->pxHwInfo->ucIrq[ucTimerIdx];

    GPT_DEBUG_MSG("  # prvGptIsrHandler(%d,%d)\r\n",eChipId,ucTimerIdx);

    NVIC_DisableIRQ( ucIrq );
    NVIC_ClearPendingIRQ( ucIrq );

    if( (ucTimerIdx==GPT_WDG_TIMER) &&
        (GPT_REG_WATCHDOG_EN(eChipId)))
    {
        GPT_DEBUG_MSG("  # Watchdog(%d,wdg_status=0x%x,intr_status=0x%x)\r\n",eChipId,GPT_REG_WATCHDOG_STATUS(eChipId),GPT_REG_INT_STATUS(eChipId));
        GPT_REG_WATCHDOG_STATUS(eChipId) = 1;
    }

    GPT_REG_INT_STATUS(eChipId) = ((uint32_t)1<<ucTimerIdx);

    if( 0 == (GPT_REG_CTRL(eChipId,ucTimerIdx)&(1<<BOF_LOOP_EN)) )
    {   /* this is one shot mode, clear the CTRL register, automatically stop*/
        GPT_REG_CTRL(eChipId,ucTimerIdx) = 0;
    }

    pxIsrCallback = pxGptChip->pxGptIsrList[ucTimerIdx];
    if ( NULL != pxIsrCallback )
    {
        pxIsrData = pxGptChip->pxGptIsrDataList[ ucTimerIdx ];
        pxIsrCallback( eChipId, ucTimerIdx, pxIsrData );
    }

    NVIC_EnableIRQ( ucIrq );
}

int32_t xGptInitialize  (eGptChipId  eChipId)
{
    int32_t xRet;
    uint32_t uxIndex;
    xGptChip * pxGptChip;

    if(eChipId < eGptChipMax)
    {
        pxGptChip = pxGptChipList[eChipId];
        if ( NULL == pxGptChip )
        {
            pxGptChip = ( xGptChip * )pvPortMalloc( sizeof( xGptChip ) );

            if ( NULL == pxGptChip )
            {
                xRet = -ENOMEM;
            }
            else
            {
                #ifdef GPT_ENABLE_LOCK
                pxGptChip->xLock = xSemaphoreCreateMutex();
                if ( NULL == pxGptChip->xLock )
                {
                    configASSERT( 0 );
                    xRet = -EINVAL;
                    vPortFree( pxGptChip );
                }
                else
                #endif
                {
                    pxGptChip->pxHwInfo = &xGptChipHwInfoList[eChipId];

                    for ( uxIndex=0; uxIndex<GPT_MAX_TIMER; uxIndex++ )
                    {
                        pxGptChip->pxGptIsrDataList[uxIndex] = NULL;
                        pxGptChip->pxGptIsrList[uxIndex]     = NULL;
                        NVIC_SetPriority( pxGptChip->pxHwInfo->ucIrq[uxIndex], API_SAFE_INTR_PRIO_0 );
                    }
                    pxGptChipList[eChipId] = pxGptChip;
                    xRet = 0;   /* all initialized OK */
                }
            }
        }
        else
        {
            xRet = -EEXIST; /* device has already been initialized */
        }
    }
    else
    {
        configASSERT( 0 );
        xRet = -ENODEV;
    }

    GPT_DEBUG_MSG("  # xGptInitialize(%d)=%d\r\n",eChipId,xRet);

    return xRet;
}

void    vGptDeinitialize(eGptChipId  eChipId)
{
    xGptChip * pxGptChip;

    if(eChipId < eGptChipMax)
    {
        pxGptChip = pxGptChipList[eChipId];
        if( NULL == pxGptChip )
        {
            /* do nothing as already not initialized */
        }
        else
        {
            #ifdef GPT_ENABLE_LOCK
            vSemaphoreDelete(pxGptChip->xLock);
            #endif
            vPortFree( pxGptChip );
            pxGptChipList[eChipId] = NULL;
        }
    }
    else
    {
        configASSERT( 0 );
    }

    GPT_DEBUG_MSG("  # vGptDeinitialize(%d)\r\n");
}

void    vGptUnRegisterInterrupt( eGptChipId eChipId, uint8_t ucGptIdx )
{
    xGptChip *pxGptChip = pxGptChipList[ eChipId ];

    configASSERT( eChipId < eGptChipMax );
    configASSERT( pxGptChip );
    configASSERT( ucGptIdx < GPT_MAX_TIMER );
    #ifdef GPT_ENABLE_LOCK
    xSemaphoreTake( pxGptChip->xLock, portMAX_DELAY );
    #endif
    NVIC_DisableIRQ( pxGptChip->pxHwInfo->ucIrq[ucGptIdx] );
    pxGptChip->pxGptIsrList[ ucGptIdx ] = NULL;
    pxGptChip->pxGptIsrDataList[ ucGptIdx ] = NULL;
    #ifdef GPT_ENABLE_LOCK
    xSemaphoreGive( pxGptChip->xLock );
    #endif
    GPT_DEBUG_MSG("vGptUnRegisterInterrupt(%d,%d)\r\n",eChipId,ucGptIdx);
}

int32_t xGptRegisterInterrupt( xGptTimerISR *pxGptIsr, eGptChipId eChipId, uint8_t ucGptIdx, void *pxData )
{
    int32_t xRet;
    xGptChip *pxGptChip = pxGptChipList[eChipId];

    configASSERT( eChipId < eGptChipMax );
    configASSERT( pxGptChip );
    configASSERT( ucGptIdx < GPT_MAX_TIMER );

    if ( false == IS_GPT_TIMER_STARTED( eChipId, ucGptIdx ) )
    {
        #ifdef GPT_ENABLE_LOCK
        xSemaphoreTake( pxGptChip->xLock, portMAX_DELAY );
        #endif
        pxGptChip->pxGptIsrList[ucGptIdx] = pxGptIsr;
        pxGptChip->pxGptIsrDataList[ucGptIdx] = pxData;
        NVIC_EnableIRQ( pxGptChip->pxHwInfo->ucIrq[ucGptIdx] );
        #ifdef GPT_ENABLE_LOCK
        xSemaphoreGive( pxGptChip->xLock );
        #endif
        xRet = 0; /* OK */
    }
    else
    {
        xRet = -EACCES;
    }

    GPT_DEBUG_MSG("  # xGptRegisterInterrupt(%d,%d)=%d\r\n",eChipId,ucGptIdx,xRet);

    return xRet;
}

int32_t xGptStartTimer( eGptChipId eChipId, uint8_t ucGptIdx, const xGptParameter* pxParam )
{
    int32_t xRet;
    xGptChip *pxGptChip = pxGptChipList[eChipId];

    configASSERT( eChipId < eGptChipMax );
    configASSERT( pxGptChip );
    configASSERT( ucGptIdx < GPT_MAX_TIMER );
    configASSERT( pxParam );

    if ( false == IS_GPT_TIMER_STARTED( eChipId, ucGptIdx ) )
    {
        #ifdef GPT_ENABLE_LOCK
        xSemaphoreTake( pxGptChip->xLock, portMAX_DELAY );
        #endif
        NVIC_ClearPendingIRQ( pxGptChip->pxHwInfo->ucIrq[ucGptIdx] );
        GPT_REG_CTRL(eChipId,ucGptIdx)    = 0;
        GPT_REG_COUNTER(eChipId,ucGptIdx) = 0;
        GPT_REG_MATCH(eChipId,ucGptIdx) = pxParam->uxPeriod;
        GPT_REG_CTRL(eChipId,ucGptIdx) = ((uint32_t) pxParam->TIMER_DIV << BOF_TIMER_DIV) + \
                (pxParam->LOOP_EN << BOF_LOOP_EN) + (pxParam->INTR_EN << BOF_INTR_EN) + (1<<BOF_COUNT_EN);
        #ifdef GPT_ENABLE_LOCK
        xSemaphoreGive( pxGptChip->xLock );
        #endif
        xRet = 0; /* OK */
    }
    else
    {
        xRet = -EACCES;
    }

    GPT_DEBUG_MSG("  # xGptStartTimer(%d,%d)=%d\r\n",eChipId,ucGptIdx,xRet);

    return xRet;
}

void vGptStopTimer( eGptChipId eChipId, uint8_t ucGptIdx )
{
    xGptChip *pxGptChip = pxGptChipList[eChipId];

    configASSERT( eChipId < eGptChipMax );
    configASSERT( pxGptChip );
    configASSERT( ucGptIdx < GPT_MAX_TIMER );
    #ifdef GPT_ENABLE_LOCK
    xSemaphoreTake( pxGptChip->xLock, portMAX_DELAY );
    #endif
    GPT_REG_CTRL(eChipId,ucGptIdx) = 0;
    GPT_REG_COUNTER(eChipId,ucGptIdx) = 0;
    GPT_REG_MATCH(eChipId,ucGptIdx) = 0;
    #ifdef GPT_ENABLE_LOCK
    xSemaphoreGive( pxGptChip->xLock );
    #endif
    GPT_DEBUG_MSG("  # vGptStopTimer(%d,%d)\r\n",eChipId,ucGptIdx);
}

uint32_t xGptGetTimerElapsed( eGptChipId eChipId, uint8_t ucGptIdx )
{
    uint32_t uxValue;
    configASSERT( eChipId < eGptChipMax );
    configASSERT( ucGptIdx < GPT_MAX_TIMER );

    if ( false == IS_GPT_TIMER_STARTED( eChipId, ucGptIdx ) )
    {
        uxValue = 0;
    }
    else
    {
        uxValue = GPT_REG_COUNTER(eChipId,ucGptIdx);
    }

    return uxValue;
}
uint32_t xGptGetTimerRemaining( eGptChipId eChipId, uint8_t ucGptIdx )
{
    uint32_t uxValue;
    configASSERT( eChipId < eGptChipMax );
    configASSERT( ucGptIdx < GPT_MAX_TIMER );

    if ( false == IS_GPT_TIMER_STARTED( eChipId, ucGptIdx ) )
    {
        uxValue = 0;
    }
    else
    {
        uxValue = GPT_REG_MATCH(eChipId,ucGptIdx) - GPT_REG_COUNTER(eChipId,ucGptIdx);
    }

    return uxValue;
}
int32_t xGptStartWdg( eGptChipId eChipId,const xWdgParameter* pxParam)
{
    int32_t xRet;
    xGptChip *pxGptChip = pxGptChipList[eChipId];

    configASSERT( eChipId < eGptChipMax );
    configASSERT( pxGptChip );

    if ( false == IS_GPT_TIMER_STARTED( eChipId, GPT_WDG_TIMER ) )
    {
        #ifdef GPT_ENABLE_LOCK
        xSemaphoreTake( pxGptChip->xLock, portMAX_DELAY );
        #endif
        NVIC_ClearPendingIRQ( pxGptChip->pxHwInfo->ucIrq[GPT_WDG_TIMER] );
        GPT_REG_WATCHDOG_EN(eChipId) = 0;
        GPT_REG_CTRL(eChipId,GPT_WDG_TIMER)    = 0;
        GPT_REG_COUNTER(eChipId,GPT_WDG_TIMER) = 0;
        GPT_REG_MATCH(eChipId,GPT_WDG_TIMER) = pxParam->ux1stPeriod;

        GPT_REG_WATCHDOG_2ND_COUNTER(eChipId) = 0;
        GPT_REG_WATCHDOG_2ND_MATCH(eChipId) = pxParam->ux2ndPeriod;

        GPT_REG_WATCHDOG_CTRL(eChipId)      = ((uint32_t) pxParam->TIMER_DIV2 << BOF_TIMER_DIV);
        GPT_REG_CTRL(eChipId,GPT_WDG_TIMER) = ((uint32_t) pxParam->TIMER_DIV1 << BOF_TIMER_DIV) + (1 << BOF_INTR_EN) + (1<<BOF_COUNT_EN); /* INTR_EN=1 */
        GPT_REG_WATCHDOG_EN(eChipId) = 1;
        #ifdef GPT_ENABLE_LOCK
        xSemaphoreGive( pxGptChip->xLock );
        #endif
        xRet = 0; /* OK */
    }
    else
    {
        xRet = -EACCES;
    }

    GPT_DEBUG_MSG("  # xGptStartWdg(%d)=%d\r\n",eChipId,xRet);

    return xRet;
}
int32_t xGptFeedWdg( eGptChipId eChipId)
{
    int32_t xRet;
    xGptChip *pxGptChip = pxGptChipList[eChipId];

    configASSERT( eChipId < eGptChipMax );
    configASSERT( pxGptChip );

    if ( true == IS_GPT_TIMER_STARTED( eChipId, GPT_WDG_TIMER ) )
    {
        #ifdef GPT_ENABLE_LOCK
        xSemaphoreTake( pxGptChip->xLock, portMAX_DELAY );
        #endif
        GPT_REG_COUNTER(eChipId,GPT_WDG_TIMER) = 0;
        #ifdef GPT_ENABLE_LOCK
        xSemaphoreGive( pxGptChip->xLock );
        #endif
        xRet = 0; /* OK */
    }
    else
    {
        xRet = -EACCES;
    }

    GPT_DEBUG_MSG("  # xGptFeedWdg(%d)=%d\r\n",eChipId,xRet);

    return xRet;
}
void    vGptStopWdg( eGptChipId eChipId)
{
    xGptChip *pxGptChip = pxGptChipList[eChipId];

    configASSERT( eChipId < eGptChipMax );
    configASSERT( pxGptChip );

    #ifdef GPT_ENABLE_LOCK
    xSemaphoreTake( pxGptChip->xLock, portMAX_DELAY );
    #endif
    GPT_REG_WATCHDOG_EN(eChipId) = 0;
    GPT_REG_CTRL(eChipId,GPT_WDG_TIMER) = 0;
    GPT_REG_COUNTER(eChipId,GPT_WDG_TIMER) = 0;
    GPT_REG_MATCH(eChipId,GPT_WDG_TIMER) = 0;
    #ifdef GPT_ENABLE_LOCK
    xSemaphoreGive( pxGptChip->xLock );
    #endif

    GPT_DEBUG_MSG("  # vGptStopWdg(%d,%d)\r\n",eChipId);

}
/* ------------------------ ISR ------------------------------------------------------- */
GPT_ISR(0,eGptOsTimerA,0)
GPT_ISR(1,eGptOsTimerA,1)
GPT_ISR(2,eGptOsTimerA,2)
GPT_ISR(3,eGptOsTimerA,3)
GPT_ISR(4,eGptOsTimerA,4)
GPT_ISR(5,eGptOsTimerA,5)

GPT_ISR(6,eGptOsTimerB,0)
GPT_ISR(7,eGptOsTimerB,1)
GPT_ISR(8,eGptOsTimerB,2)
GPT_ISR(9,eGptOsTimerB,3)
GPT_ISR(10,eGptOsTimerB,4)
GPT_ISR(11,eGptOsTimerB,5)
