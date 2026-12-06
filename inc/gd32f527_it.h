/*
    \file  gd32f527_it.h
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

#ifndef GD32F527_IT_H
#define GD32F527_IT_H

#include "gd32f527.h"

#ifdef __cplusplus
extern "C" {
#endif

/* External Includes */
/* user code [External Includes] begin */

/* user code [External Includes] end */

/* Private Type Definitions */
/* user code [Type Definitions] begin */

/* user code [Type Definitions] end */

/* Shared Macros */
/* user code [Shared Macros] begin */

/* user code [Shared Macros] end */

/* External Constants  */
/* user code [External Constants] begin */

/* user code [External Constants] end */

/* External Variables */
/* user code [External Variables] begin */

/* user code [External Variables] end */

void nvic_exception_irq_enable(IRQn_Type nvic_irq, uint8_t nvic_irq_pre_priority, uint8_t nvic_irq_sub_priority);
void nvic_exception_irq_disable(IRQn_Type nvic_irq);

void NMI_Handler(void);

void SYSCFG_SINGLE_BIT_ECC_ER_IRQHandler(void);

void HardFault_Handler(void);

void DMA0_Channel0_IRQHandler(void);

void DMA0_Channel2_IRQHandler(void);

void DMA0_Channel3_IRQHandler(void);

void DMA0_Channel4_IRQHandler(void);

void DMA0_Channel5_IRQHandler(void);

void DMA0_Channel6_IRQHandler(void);

void ADC_IRQHandler(void);

void CAN0_TX_IRQHandler (void);

void CAN0_RX0_IRQHandler (void);

void CAN0_RX1_IRQHandler (void);

void CAN0_EWMC_IRQHandler (void);

void TIMER0_UP_TIMER9_IRQHandler(void);

void TIMER1_IRQHandler(void);

void I2C0_EV_IRQHandler(void);

void I2C0_ER_IRQHandler(void);

void I2C1_EV_IRQHandler(void);

void I2C1_ER_IRQHandler(void);

void SPI0_IRQHandler(void);

void SPI1_IRQHandler(void);

void USART0_IRQHandler(void);

void USART1_IRQHandler(void);

void DMA0_Channel7_IRQHandler(void);

void SPI2_IRQHandler(void);

void TIMER6_IRQHandler(void);

void DMA1_Channel0_IRQHandler(void);

void DMA1_Channel1_IRQHandler(void);

void DMA1_Channel2_IRQHandler(void);

void DMA1_Channel3_IRQHandler(void);

void DMA1_Channel4_IRQHandler(void);

void ENET_IRQHandler(void);

void CAN1_TX_IRQHandler (void);

void CAN1_RX0_IRQHandler (void);

void CAN1_RX1_IRQHandler (void);

void CAN1_EWMC_IRQHandler (void);

void DMA1_Channel5_IRQHandler(void);

void DMA1_Channel6_IRQHandler(void);

void DMA1_Channel7_IRQHandler(void);

void USART5_IRQHandler(void);

void I2C2_EV_IRQHandler (void);

void I2C2_ER_IRQHandler(void);

/* user code [Public Functions] begin */

/* user code [Public Functions] end */

#ifdef __cplusplus
}
#endif

#endif /*GD32F527_IT_H*/
