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
#include "bsp/peripheral/bsp_timer.h"
#include "i2c.h"
#include "spi.h"
#include "can.h"
#include "adc.h"
#include "usart.h"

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
    \brief      DMA0 Channel0 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void DMA0_Channel0_IRQHandler(void)
{
    /* user code [DMA0_Channel0_IRQn local 0] begin */
    MX_SPI_IRQHandler(MX_SPI_BUS_2);
    /* user code [DMA0_Channel0_IRQn local 0] end */

    /* user code [DMA0_Channel0_IRQn local 1] begin */

    /* user code [DMA0_Channel0_IRQn local 1] end */
}

/*!
    \brief      DMA0 Channel2 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void DMA0_Channel2_IRQHandler(void)
{
    /* user code [DMA0_Channel2_IRQn local 0] begin */

    /* user code [DMA0_Channel2_IRQn local 0] end */

    /* user code [DMA0_Channel2_IRQn local 1] begin */

    /* user code [DMA0_Channel2_IRQn local 1] end */
}

/*!
    \brief      DMA0 Channel3 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void DMA0_Channel3_IRQHandler(void)
{
    /* user code [DMA0_Channel3_IRQn local 0] begin */
    MX_SPI_IRQHandler(MX_SPI_BUS_1);
    /* user code [DMA0_Channel3_IRQn local 0] end */

    /* user code [DMA0_Channel3_IRQn local 1] begin */

    /* user code [DMA0_Channel3_IRQn local 1] end */
}

/*!
    \brief      DMA0 Channel4 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void DMA0_Channel4_IRQHandler(void)
{
    /* user code [DMA0_Channel4_IRQn local 0] begin */
    MX_SPI_IRQHandler(MX_SPI_BUS_1);
    /* user code [DMA0_Channel4_IRQn local 0] end */

    /* user code [DMA0_Channel4_IRQn local 1] begin */

    /* user code [DMA0_Channel4_IRQn local 1] end */
}

/*!
    \brief      DMA0 Channel5 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void DMA0_Channel5_IRQHandler(void)
{
    /* user code [DMA0_Channel5_IRQn local 0] begin */
    MX_I2C1_IRQHandler();
    /* user code [DMA0_Channel5_IRQn local 0] end */

    /* user code [DMA0_Channel5_IRQn local 1] begin */

    /* user code [DMA0_Channel5_IRQn local 1] end */
}

/*!
    \brief      DMA0 Channel6 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void DMA0_Channel6_IRQHandler(void)
{
    /* user code [DMA0_Channel6_IRQn local 0] begin */
    MX_I2C1_IRQHandler();
    /* user code [DMA0_Channel6_IRQn local 0] end */

    /* user code [DMA0_Channel6_IRQn local 1] begin */

    /* user code [DMA0_Channel6_IRQn local 1] end */
}

/*!
    \brief      ADC Global Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void ADC_IRQHandler(void)
{
    /* user code [ADC_IRQn local 0] begin */
    MX_ADC_IRQHandler(ADC0);
    MX_ADC_IRQHandler(ADC2);
    /* user code [ADC_IRQn local 0] end */

    /* user code [ADC_IRQn local 1] begin */

    /* user code [ADC_IRQn local 1] end */
}

/*!
    \brief      CAN0 TX Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void CAN0_TX_IRQHandler (void)
{
    /* user code [CAN0_TX_IRQn local 0] begin */
    MX_CAN1_TxIRQHandler();
    /* user code [CAN0_TX_IRQn local 0] end */

    /* user code [CAN0_TX_IRQn local 1] begin */

    /* user code [CAN0_TX_IRQn local 1] end */
}

/*!
    \brief      CAN0 RX0 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void CAN0_RX0_IRQHandler (void)
{
    /* user code [CAN0_RX0_IRQn local 0] begin */
    MX_CAN1_RxIRQHandler();
    /* user code [CAN0_RX0_IRQn local 0] end */

    /* user code [CAN0_RX0_IRQn local 1] begin */

    /* user code [CAN0_RX0_IRQn local 1] end */
}

/*!
    \brief      CAN0 RX1 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void CAN0_RX1_IRQHandler (void)
{
    /* user code [CAN0_RX1_IRQn local 0] begin */

    /* user code [CAN0_RX1_IRQn local 0] end */

    /* user code [CAN0_RX1_IRQn local 1] begin */

    /* user code [CAN0_RX1_IRQn local 1] end */
}

/*!
    \brief      CAN0 EWMC Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void CAN0_EWMC_IRQHandler (void)
{
    /* user code [CAN0_EWMC_IRQn local 0] begin */

    /* user code [CAN0_EWMC_IRQn local 0] end */

    /* user code [CAN0_EWMC_IRQn local 1] begin */

    /* user code [CAN0_EWMC_IRQn local 1] end */
}

/*!
    \brief      TIMER0 Update And TIMER9 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void TIMER0_UP_TIMER9_IRQHandler(void)
{
    /* user code [TIMER0_UP_TIMER9_IRQn local 0] begin */

    MX_TIM_IRQHandler(TIMER0);
    /* user code [TIMER0_UP_TIMER9_IRQn local 0] end */

    /* user code [TIMER0_UP_TIMER9_IRQn local 1] begin */

    /* user code [TIMER0_UP_TIMER9_IRQn local 1] end */
}

/*!
    \brief      TIMER1 Global Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void TIMER1_IRQHandler(void)
{
    /* user code [TIMER1_IRQn local 0] begin */

    MX_TIM_IRQHandler(TIMER1);
    /* user code [TIMER1_IRQn local 0] end */

    /* user code [TIMER1_IRQn local 1] begin */

    /* user code [TIMER1_IRQn local 1] end */
}

/*!
    \brief      I2C0 Event From EXTI Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void I2C0_EV_IRQHandler(void)
{
    /* user code [I2C0_EV_IRQn local 0] begin */
    MX_I2C1_IRQHandler();
    /* user code [I2C0_EV_IRQn local 0] end */

    /* user code [I2C0_EV_IRQn local 1] begin */

    /* user code [I2C0_EV_IRQn local 1] end */
}

/*!
    \brief      I2C0 Error Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void I2C0_ER_IRQHandler(void)
{
    /* user code [I2C0_ER_IRQn local 0] begin */
    MX_I2C1_IRQHandler();
    /* user code [I2C0_ER_IRQn local 0] end */

    /* user code [I2C0_ER_IRQn local 1] begin */

    /* user code [I2C0_ER_IRQn local 1] end */
}

/*!
    \brief      I2C1 Event From EXTI Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void I2C1_EV_IRQHandler(void)
{
    /* user code [I2C1_EV_IRQn local 0] begin */

    /* user code [I2C1_EV_IRQn local 0] end */

    /* user code [I2C1_EV_IRQn local 1] begin */

    /* user code [I2C1_EV_IRQn local 1] end */
}

/*!
    \brief      I2C1 Error Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void I2C1_ER_IRQHandler(void)
{
    /* user code [I2C1_ER_IRQn local 0] begin */

    /* user code [I2C1_ER_IRQn local 0] end */

    /* user code [I2C1_ER_IRQn local 1] begin */

    /* user code [I2C1_ER_IRQn local 1] end */
}

/*!
    \brief      SPI0 Global Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void SPI0_IRQHandler(void)
{
    /* user code [SPI0_IRQn local 0] begin */
    MX_SPI_IRQHandler(MX_SPI_BUS_0);
    /* user code [SPI0_IRQn local 0] end */

    /* user code [SPI0_IRQn local 1] begin */

    /* user code [SPI0_IRQn local 1] end */
}

/*!
    \brief      SPI1 Global Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void SPI1_IRQHandler(void)
{
    /* user code [SPI1_IRQn local 0] begin */
    MX_SPI_IRQHandler(MX_SPI_BUS_1);
    /* user code [SPI1_IRQn local 0] end */

    /* user code [SPI1_IRQn local 1] begin */

    /* user code [SPI1_IRQn local 1] end */
}

/*!
    \brief      USART0 Global Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void USART0_IRQHandler(void)
{
    /* user code [USART0_IRQn local 0] begin */
    MX_USART_IRQHandler(USART0);
    /* user code [USART0_IRQn local 0] end */

    /* user code [USART0_IRQn local 1] begin */

    /* user code [USART0_IRQn local 1] end */
}

/*!
    \brief      USART1 Global Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void USART1_IRQHandler(void)
{
    /* user code [USART1_IRQn local 0] begin */
    MX_USART_IRQHandler(USART1);
    /* user code [USART1_IRQn local 0] end */

    /* user code [USART1_IRQn local 1] begin */

    /* user code [USART1_IRQn local 1] end */
}

/*!
    \brief      DMA0 Channel7 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void DMA0_Channel7_IRQHandler(void)
{
    /* user code [DMA0_Channel7_IRQn local 0] begin */
    MX_SPI_IRQHandler(MX_SPI_BUS_2);
    /* user code [DMA0_Channel7_IRQn local 0] end */

    /* user code [DMA0_Channel7_IRQn local 1] begin */

    /* user code [DMA0_Channel7_IRQn local 1] end */
}

/*!
    \brief      SPI2 Global Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void SPI2_IRQHandler(void)
{
    /* user code [SPI2_IRQn local 0] begin */
    MX_SPI_IRQHandler(MX_SPI_BUS_2);
    /* user code [SPI2_IRQn local 0] end */

    /* user code [SPI2_IRQn local 1] begin */

    /* user code [SPI2_IRQn local 1] end */
}

/*!
    \brief      TIMER6 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void TIMER6_IRQHandler(void)
{
    /* user code [TIMER6_IRQn local 0] begin */

    MX_TIM_IRQHandler(TIMER6);
    /* user code [TIMER6_IRQn local 0] end */

    /* user code [TIMER6_IRQn local 1] begin */

    /* user code [TIMER6_IRQn local 1] end */
}

/*!
    \brief      DMA1 Channel0 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void DMA1_Channel0_IRQHandler(void)
{
    /* user code [DMA1_Channel0_IRQn local 0] begin */
    MX_SPI_IRQHandler(MX_SPI_BUS_0);
    /* user code [DMA1_Channel0_IRQn local 0] end */

    /* user code [DMA1_Channel0_IRQn local 1] begin */

    /* user code [DMA1_Channel0_IRQn local 1] end */
}

/*!
    \brief      DMA1 Channel1 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void DMA1_Channel1_IRQHandler(void)
{
    /* user code [DMA1_Channel1_IRQn local 0] begin */
    MX_ADC_IRQHandler(ADC2);
    /* user code [DMA1_Channel1_IRQn local 0] end */

    /* user code [DMA1_Channel1_IRQn local 1] begin */

    /* user code [DMA1_Channel1_IRQn local 1] end */
}

/*!
    \brief      DMA1 Channel2 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void DMA1_Channel2_IRQHandler(void)
{
    /* user code [DMA1_Channel2_IRQn local 0] begin */
    MX_USART_RxDMA_IRQHandler(USART5);
    /* user code [DMA1_Channel2_IRQn local 0] end */

    /* user code [DMA1_Channel2_IRQn local 1] begin */

    /* user code [DMA1_Channel2_IRQn local 1] end */
}

/*!
    \brief      DMA1 Channel3 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void DMA1_Channel3_IRQHandler(void)
{
    /* user code [DMA1_Channel3_IRQn local 0] begin */
    MX_SPI_IRQHandler(MX_SPI_BUS_0);
    /* user code [DMA1_Channel3_IRQn local 0] end */

    /* user code [DMA1_Channel3_IRQn local 1] begin */

    /* user code [DMA1_Channel3_IRQn local 1] end */
}

/*!
    \brief      DMA1 Channel4 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void DMA1_Channel4_IRQHandler(void)
{
    /* user code [DMA1_Channel4_IRQn local 0] begin */
    MX_ADC_IRQHandler(ADC0);
    /* user code [DMA1_Channel4_IRQn local 0] end */

    /* user code [DMA1_Channel4_IRQn local 1] begin */

    /* user code [DMA1_Channel4_IRQn local 1] end */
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

    portBASE_TYPE xHigherPriorityTaskWoken = pdFALSE;

    /* frame received */
    if(SET == enet_interrupt_flag_get(ENET_DMA_INT_FLAG_RS)) {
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

/*!
    \brief      CAN1 TX Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void CAN1_TX_IRQHandler (void)
{
    /* user code [CAN1_TX_IRQn local 0] begin */
    MX_CAN2_TxIRQHandler();
    /* user code [CAN1_TX_IRQn local 0] end */

    /* user code [CAN1_TX_IRQn local 1] begin */

    /* user code [CAN1_TX_IRQn local 1] end */
}

/*!
    \brief      CAN1 RX0 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void CAN1_RX0_IRQHandler (void)
{
    /* user code [CAN1_RX0_IRQn local 0] begin */

    /* user code [CAN1_RX0_IRQn local 0] end */

    /* user code [CAN1_RX0_IRQn local 1] begin */

    /* user code [CAN1_RX0_IRQn local 1] end */
}

/*!
    \brief      CAN1 RX1 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void CAN1_RX1_IRQHandler (void)
{
    /* user code [CAN1_RX1_IRQn local 0] begin */
    MX_CAN2_RxIRQHandler();
    /* user code [CAN1_RX1_IRQn local 0] end */

    /* user code [CAN1_RX1_IRQn local 1] begin */

    /* user code [CAN1_RX1_IRQn local 1] end */
}

/*!
    \brief      CAN1 EWMC Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void CAN1_EWMC_IRQHandler (void)
{
    /* user code [CAN1_EWMC_IRQn local 0] begin */

    /* user code [CAN1_EWMC_IRQn local 0] end */

    /* user code [CAN1_EWMC_IRQn local 1] begin */

    /* user code [CAN1_EWMC_IRQn local 1] end */
}

/*!
    \brief      DMA1 Channel5 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void DMA1_Channel5_IRQHandler(void)
{
    /* user code [DMA1_Channel5_IRQn local 0] begin */
    MX_USART_RxDMA_IRQHandler(USART0);
    /* user code [DMA1_Channel5_IRQn local 0] end */

    /* user code [DMA1_Channel5_IRQn local 1] begin */

    /* user code [DMA1_Channel5_IRQn local 1] end */
}

/*!
    \brief      DMA1 Channel6 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void DMA1_Channel6_IRQHandler(void)
{
    /* user code [DMA1_Channel6_IRQn local 0] begin */
    MX_USART_TxDMA_IRQHandler(USART5);
    /* user code [DMA1_Channel6_IRQn local 0] end */

    /* user code [DMA1_Channel6_IRQn local 1] begin */

    /* user code [DMA1_Channel6_IRQn local 1] end */
}

/*!
    \brief      DMA1 Channel7 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void DMA1_Channel7_IRQHandler(void)
{
    /* user code [DMA1_Channel7_IRQn local 0] begin */
    MX_USART_TxDMA_IRQHandler(USART0);
    /* user code [DMA1_Channel7_IRQn local 0] end */

    /* user code [DMA1_Channel7_IRQn local 1] begin */

    /* user code [DMA1_Channel7_IRQn local 1] end */
}

/*!
    \brief      USART5 Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void USART5_IRQHandler(void)
{
    /* user code [USART5_IRQn local 0] begin */
    MX_USART_IRQHandler(USART5);
    /* user code [USART5_IRQn local 0] end */

    /* user code [USART5_IRQn local 1] begin */

    /* user code [USART5_IRQn local 1] end */
}

/*!
    \brief      I2C2 Event From EXTI Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void I2C2_EV_IRQHandler (void)
{
    /* user code [I2C2_EV_IRQn local 0] begin */

    /* user code [I2C2_EV_IRQn local 0] end */

    /* user code [I2C2_EV_IRQn local 1] begin */

    /* user code [I2C2_EV_IRQn local 1] end */
}

/*!
    \brief      I2C2 Error Interrupt Handler
    \param[in]  none
    \param[out] none
    \retval     none
*/
void I2C2_ER_IRQHandler(void)
{
    /* user code [I2C2_ER_IRQn local 0] begin */

    /* user code [I2C2_ER_IRQn local 0] end */

    /* user code [I2C2_ER_IRQn local 1] begin */

    /* user code [I2C2_ER_IRQn local 1] end */
}
