/*
    \file  gd32f527_it.c
*/
/*
    Copyright (c) 2026, GigaDevice Semiconductor Inc.

    All rights reserved.

    Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this
       list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice,
       this list of conditions and the following disclaimer in the documentation
       and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors
       may be used to endorse or promote products derived from this software without
       specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
OF SUCH DAMAGE.
*/

#include "gd32f527_it.h"
#include "gd32f527.h"
#include "gd32f527_init.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "portmacrocommon.h"
#include "ethernetif.h"

/* External Includes*/
/* user code [External Includes] begin */

/* user code [External Includes] end */

/* Private Type Definitions */
/* user code [Private Type Definitions] begin */

/* user code [Private Type Definitions] end */

/* Private Macros */
#define MULTI_ECC_ERROR_HANDLE(s) \
    do {                          \
    } while(1)

#define SINGLE_ECC_ERROR_HANDLE(s) \
    do {                           \
    } while(1)
/* user code [Private Macros] begin */

/* user code [Private Macros] end */

/* Private Constants */
/* user code [Private Constants] begin */

/* user code [Private Constants] end */

/* Private Variables */
/* user code [Private Variables] begin */

/* user code [Private Variables] end */

/* Private Function Declaration */
/* user code [Private Function Declaration] begin */

/* user code [Private Function Declaration] end */

/* Extern Variables */
/* user code [Extern Variables] begin */

/* user code [Extern Variables] end */

/*!
    \brief enable core NVIC request and configures its priority.
    \param[in] nvic_irq: the NVIC interrupt request, detailed in IRQn_Type
    \param[in] nvic_irq_pre_priority:Pre-emption priority.
    \param[in] nvic_irq_sub_priority:Sub-priority.
    \retval    none
 */
void nvic_exception_irq_enable(IRQn_Type nvic_irq, uint8_t nvic_irq_pre_priority, uint8_t nvic_irq_sub_priority)
{
    uint32_t nvic_prigroup;
    uint32_t nvic_priority;

    /* check for nvic_irq values */
    if(nvic_irq < MemoryManagement_IRQn || nvic_irq > SysTick_IRQn){
        /* do not set priorities for these IRQs */
        return;
    }

    /* retrieve the current priority grouping */
    nvic_prigroup = NVIC_GetPriorityGrouping();

    /* encode pre-emption and sub-priority into a single priority value */
    nvic_priority = NVIC_EncodePriority(nvic_prigroup,(uint32_t)nvic_irq_pre_priority,(uint32_t)nvic_irq_sub_priority);

    /* set the encoded priority for the IRQ */
    NVIC_SetPriority(nvic_irq, nvic_priority);

    /* enable core exceptions */
    switch (nvic_irq){
        case MemoryManagement_IRQn:
            SCB->SHCSR |= SCB_SHCSR_MEMFAULTENA_Msk;        /* memory Management fault */
            break;
        case BusFault_IRQn:
            SCB->SHCSR |= SCB_SHCSR_BUSFAULTENA_Msk;        /* bus fault */
            break;
        case UsageFault_IRQn:
            SCB->SHCSR |= SCB_SHCSR_USGFAULTENA_Msk;        /* usage fault */
            break;
        case DebugMonitor_IRQn:
            CoreDebug->DEMCR |= CoreDebug_DEMCR_MON_EN_Msk; /* debug monitor interrupt */
            break;

        case NonMaskableInt_IRQn:
        case HardFault_IRQn:
        case SVCall_IRQn:
        case PendSV_IRQn:
            /* these core exceptions are fixed to be enabled */
            break;
        case SysTick_IRQn:
            /* should be configured by systick_config */
            break;

        default:
            /* no action required for unhandled core exceptions in this context */
            break;
    }
}

/*!
    \brief      disable NVIC interrupt request
    \param[in]  nvic_irq: the NVIC interrupt request, detailed in IRQn_Type
    \param[out] none
    \retval     none
*/
void nvic_exception_irq_disable(IRQn_Type nvic_irq)
{
    if((int32_t)(nvic_irq) <= SysTick_IRQn){
        /* disable core exceptions */
        switch (nvic_irq){
            case MemoryManagement_IRQn:
                SCB->SHCSR &= ~SCB_SHCSR_MEMFAULTENA_Msk;        /* memory management fault */
                break;
            case BusFault_IRQn:
                SCB->SHCSR &= ~SCB_SHCSR_BUSFAULTENA_Msk;        /* bus fault */
                break;
            case UsageFault_IRQn:
                SCB->SHCSR &= ~SCB_SHCSR_USGFAULTENA_Msk;        /* usage fault */
                break;
            case DebugMonitor_IRQn:
                CoreDebug->DEMCR &= ~CoreDebug_DEMCR_MON_EN_Msk; /* debug monitor interrupt */
                break;

            case NonMaskableInt_IRQn:
            case HardFault_IRQn:
            case SVCall_IRQn:
            case PendSV_IRQn:
                /* these core exceptions are fixed to be enabled */
                break;
            case SysTick_IRQn:
                /* should be configured by systick_config */
                break;

            default:
                /* no action required for unhandled core exceptions in this context */
                break;
        }
    }else{
        /* do nothing */
    }
}

/*!
    \brief      Non Maskable Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void NMI_Handler(void)
{
    /* user code [NMI_IRQn local 0] begin */

    /* user code [NMI_IRQn local 0] end */

    if((SET == syscfg_interrupt_flag_get(SYSCFG_INT_FLAG_ECCME0)) ||
       (SET == syscfg_interrupt_flag_get(SYSCFG_INT_FLAG_ECCME1)) ||
       (SET == syscfg_interrupt_flag_get(SYSCFG_INT_FLAG_ECCME2)) ||
       (SET == syscfg_interrupt_flag_get(SYSCFG_INT_FLAG_ECCME3)) ||
       (SET == syscfg_interrupt_flag_get(SYSCFG_INT_FLAG_ECCME4)) ||
       (SET == syscfg_interrupt_flag_get(SYSCFG_INT_FLAG_ECCME5)) ||
       (SET == syscfg_interrupt_flag_get(SYSCFG_INT_FLAG_ECCME6))) {
        MULTI_ECC_ERROR_HANDLE("SRAM or FLASH multi-bits non-correction ECC error\r\n");
    } else {
        /* if NMI exception occurs, go to infinite loop */
        /* HXTAL clock monitor NMI error */
        while(1) {
            /* user code [NMI_IRQn local 1] begin */

            /* user code [NMI_IRQn local 1] end */
        }
    }

    /* user code [NMI_IRQn local 2] begin */

    /* user code [NMI_IRQn local 2] end */
}

/*!
    \brief      SRAM and Flash single bit ECC non-correction Exception Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void SYSCFG_SINGLE_BIT_ECC_ER_IRQHandler(void)
{
    /* user code [SYSCFG_SRAM_ECC_ER_IRQn local 0] begin */

    /* user code [SYSCFG_SRAM_ECC_ER_IRQn local 0] end */

    if((SET == syscfg_interrupt_flag_get(SYSCFG_INT_FLAG_ECCSE0)) ||
       (SET == syscfg_interrupt_flag_get(SYSCFG_INT_FLAG_ECCSE1)) ||
       (SET == syscfg_interrupt_flag_get(SYSCFG_INT_FLAG_ECCSE2)) ||
       (SET == syscfg_interrupt_flag_get(SYSCFG_INT_FLAG_ECCSE3)) ||
       (SET == syscfg_interrupt_flag_get(SYSCFG_INT_FLAG_ECCSE4)) ||
       (SET == syscfg_interrupt_flag_get(SYSCFG_INT_FLAG_ECCSE5)) ||
       (SET == syscfg_interrupt_flag_get(SYSCFG_INT_FLAG_ECCSE6))) {
        SINGLE_ECC_ERROR_HANDLE("SRAM or FLASH single bit ECC error\r\n");
    }

    /* user code [SYSCFG_SRAM_ECC_ER_IRQn local 1] begin */

    /* user code [SYSCFG_SRAM_ECC_ER_IRQn local 1] end */
}

/*!
    \brief      HardFault Exception Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void HardFault_Handler(void)
{
    /* user code [HardFault_IRQn local 0] begin */

    /* user code [HardFault_IRQn local 0] end */
    while(1) {
        /* user code [HardFault_IRQn local 1] begin */

        /* user code [HardFault_IRQn local 1] end */
    }
}


/*!
    \brief      ENET Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void ENET_IRQHandler(void)
{
    /* user code [ENET_IRQn local 0] begin */

    /* user code [ENET_IRQn local 0] end */

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    /* frame received */
    if(SET == enet_interrupt_flag_get(ENET_DMA_INT_FLAG_RS) && g_rx_semaphore != NULL) {
        /* give the semaphore to wakeup LwIP task */
        xSemaphoreGiveFromISR(g_rx_semaphore, &xHigherPriorityTaskWoken);
    }

    /* clear the enet DMA Rx interrupt pending bits */
    enet_interrupt_flag_clear(ENET_DMA_INT_FLAG_RS_CLR);
    enet_interrupt_flag_clear(ENET_DMA_INT_FLAG_NI_CLR);

    /* switch tasks if necessary */
    if(pdFALSE != xHigherPriorityTaskWoken) {
        portEND_SWITCHING_ISR(xHigherPriorityTaskWoken);
    }

    /* user code [ENET_IRQn local 1] begin */

    /* user code [ENET_IRQn local 1] end */
}
