/*
    \file  gd32f527_init.h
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

#ifndef GD32F527_INIT_H
#define GD32F527_INIT_H

#include "gd32f527.h"

#ifdef __cplusplus
extern "C" {
 #endif

/* External Includes*/
/* user code [External Includes] begin */

/* user code [External Includes] end */

/* Private Type Definitions */
/* user code [Type Definitions] begin */

/* user code [Type Definitions] end */

/* Shared Macros */
#define MCU_HSD_IN5_G3_PIN GPIO_PIN_3
#define MCU_FDCAN_CS_G15_GPIO_PORT GPIOG
#define MCU_RMII_RESET_B0_PIN GPIO_PIN_0
#define MCU_DI_ADDR_F14_PIN GPIO_PIN_14
#define MCU_PCHG_RLY_DI_D2_PIN GPIO_PIN_2
#define EEP_WP_B11_GPIO_PORT GPIOB
#define MCU_RLY1_CTRL_D15_PIN GPIO_PIN_15
#define INTRS485_DIR_D7_PIN GPIO_PIN_7
#define MCU_AIN3_C3_PIN GPIO_PIN_3
#define MCU_HV_SPI_MISO_C11_GPIO_PORT GPIOC
#define MCU_NEG_RLY_DI_D1_GPIO_PORT GPIOD
#define MCU_HV_SPI_SCLK_C10_PIN GPIO_PIN_10
#define INTRS485_TX_D5_PIN GPIO_PIN_5
#define MCU_RS485_2RX_C7_GPIO_PORT GPIOC
#define MCU_HSD_AN_IS1_F5_GPIO_PORT GPIOF
#define INTRS485_RX_D6_PIN GPIO_PIN_6
#define MCU_Fr_Flt_F12_GPIO_PORT GPIOF
#define MCU_PCHG_RLY_DI_D2_GPIO_PORT GPIOD
#define RTC_SCL_F1_GPIO_PORT GPIOF
#define MCU_I2C1_SCL_B8_PIN GPIO_PIN_8
#define MCU_AFE_INTR_E12_GPIO_PORT GPIOE
#define MCU_ADC_SDA_C9_PIN GPIO_PIN_9
#define MCU_DI_RSV1_B1_PIN GPIO_PIN_1
#define MCU_ADC_SCL_A8_PIN GPIO_PIN_8
#define MCU_AFE_CS1_E11_GPIO_PORT GPIOE
#define EEP_WP_B11_PIN GPIO_PIN_11
#define MCU_RKCAN_RX_A11_PIN GPIO_PIN_11
#define MCU_INTCAN_RX_B12_PIN GPIO_PIN_12
#define MCU_GLED_CTRL_G1_PIN GPIO_PIN_1
#define MCU_ADDR_DO_A9_GPIO_PORT GPIOA
#define MCU_ADC_SCL_A8_GPIO_PORT GPIOA
#define MCU_POS_RLY_DI_D0_GPIO_PORT GPIOD
#define MCU_YLED_FBK_F7_GPIO_PORT GPIOF
#define MCU_IsoSPI_SEL_E15_GPIO_PORT GPIOE
#define MCU_AIN4_A0_PIN GPIO_PIN_0
#define MCU_EPO_F15_GPIO_PORT GPIOF
#define MCU_FDCAN_INT_G2_PIN GPIO_PIN_2
#define MCU_HSD_IN8_G8_PIN GPIO_PIN_8
#define MCU_FUSE_DI_D4_PIN GPIO_PIN_4
#define MCU_AIN1_C0_GPIO_PORT GPIOC
#define MCU_ADC_SDA_C9_GPIO_PORT GPIOC
#define MCU_FAN_DI_G9_GPIO_PORT GPIOG
#define MCU_AFE_CS2_E10_PIN GPIO_PIN_10
#define MCU_RLED_FBK_F9_GPIO_PORT GPIOF
#define MCU_FDCAN_CS_G15_PIN GPIO_PIN_15
#define MCU_RLED_CTRL_E7_PIN GPIO_PIN_7
#define INTRS485_DIR_D7_GPIO_PORT GPIOD
#define MCU_RTC_INT_F2_PIN GPIO_PIN_2
#define MCU_NEGMOS_CTRL_G12_PIN GPIO_PIN_12
#define MCU_Fr_WRN_A6_GPIO_PORT GPIOA
#define MCU_AIN_P24V_F3_GPIO_PORT GPIOF
#define MCU_HSD_DSEL3_G6_GPIO_PORT GPIOG
#define MCU_IsoSPI_SEL_E15_PIN GPIO_PIN_15
#define MCU_HSD_DSEL2_E0_PIN GPIO_PIN_0
#define MCU_AI_NTC_POS_F10_PIN GPIO_PIN_10
#define MCU_I2C1_SDA_B9_GPIO_PORT GPIOB
#define MCU_HSD_IN3_E3_GPIO_PORT GPIOE
#define MCU_HSD_IN6_G4_GPIO_PORT GPIOG
#define PCB_ID1_A3_GPIO_PORT GPIOA
#define PCB_ID2_A4_PIN GPIO_PIN_4
#define MCU_RKCAN_TX_A12_GPIO_PORT GPIOA
#define MCU_HV_SPI_CS_A15_GPIO_PORT GPIOA
#define MCU_HSD_DEN1_E5_GPIO_PORT GPIOE
#define MCU_FDCAN_INT_G2_GPIO_PORT GPIOG
#define MCU_GLED_CTRL_G1_GPIO_PORT GPIOG
#define MCU_RS485_2ROE_C8_PIN GPIO_PIN_8
#define MCU_AFE_TX_B6_GPIO_PORT GPIOB
#define MCU_AIN4_A0_GPIO_PORT GPIOA
#define MCU_AFE_INTR_E12_PIN GPIO_PIN_12
#define MCU_GLED_FBK_F8_PIN GPIO_PIN_8
#define MCU_SPI2_SCLK_B10_GPIO_PORT GPIOB
#define MCU_WDT_EN_D9_PIN GPIO_PIN_9
#define MCU_I2C1_SDA_B9_PIN GPIO_PIN_9
#define RTC_SDA_F0_PIN GPIO_PIN_0
#define MCU_HSD_IN6_G4_PIN GPIO_PIN_4
#define MCU_SPI2_MOSI_B15_GPIO_PORT GPIOB
#define MCU_POS_RLY_DI_D0_PIN GPIO_PIN_0
#define MCU_INTCAN_TX_B13_GPIO_PORT GPIOB
#define MCU_AFE_CS1_E11_PIN GPIO_PIN_11
#define MCU_RLY1_CTRL_D15_GPIO_PORT GPIOD
#define MCU_SPI2_MISO_B14_GPIO_PORT GPIOB
#define MCU_HV_SPI_CS_A15_PIN GPIO_PIN_15
#define MCU_RKCAN_TX_A12_PIN GPIO_PIN_12
#define MCU_HSD_IN5_G3_GPIO_PORT GPIOG
#define MCU_HSD_AN_IS1_F5_PIN GPIO_PIN_5
#define MCU_YLED_CTRL_G0_PIN GPIO_PIN_0
#define MCU_PESW_CTRL_D11_GPIO_PORT GPIOD
#define MCU_RS485_2TX_C6_GPIO_PORT GPIOC
#define MCU_FUSE2_DI_A5_PIN GPIO_PIN_5
#define MCU_YLED_CTRL_G0_GPIO_PORT GPIOG
#define MCU_HSD_DSEL2_E0_GPIO_PORT GPIOE
#define MCU_SPI2_SCLK_B10_PIN GPIO_PIN_10
#define MCU_P24VIN_RST_D13_PIN GPIO_PIN_13
#define MCU_AIN_P12V_F4_GPIO_PORT GPIOF
#define MCU_DI_RSV2_F11_PIN GPIO_PIN_11
#define MCU_QS_DI_D3_PIN GPIO_PIN_3
#define MCU_HV_SPI_MOSI_C12_GPIO_PORT GPIOC
#define MCU_RLED_CTRL_E7_GPIO_PORT GPIOE
#define MCU_HSD_AN_IS2_F6_PIN GPIO_PIN_6
#define MCU_HV_EN_E8_GPIO_PORT GPIOE
#define MCU_HSD_DEN1_E5_PIN GPIO_PIN_5
#define MCU_HSD_IN1_C13_PIN GPIO_PIN_13
#define MCU_HSD_IN2_E6_PIN GPIO_PIN_6
#define MCU_FUSE2_DI_A5_GPIO_PORT GPIOA
#define MCU_WDT_EN_D9_GPIO_PORT GPIOD
#define MCU_P24VIN_RST_D13_GPIO_PORT GPIOD
#define PCB_ID1_A3_PIN GPIO_PIN_3
#define MCU_HV_SPI_MOSI_C12_PIN GPIO_PIN_12
#define MCU_POSMOS_CTRL_G10_GPIO_PORT GPIOG
#define MCU_RTC_INT_F2_GPIO_PORT GPIOF
#define MCU_AIN2_C2_PIN GPIO_PIN_2
#define MCU_Fr_Act_B2_PIN GPIO_PIN_2
#define MCU_HSD_DSEL1_E4_PIN GPIO_PIN_4
#define MCU_TF_CS_D10_PIN GPIO_PIN_10
#define MCU_Fr_WRN_A6_PIN GPIO_PIN_6
#define MCU_AFE_WAKE_E9_GPIO_PORT GPIOE
#define MCU_HSD_IN2_E6_GPIO_PORT GPIOE
#define MCU_AFE_WAKE_E9_PIN GPIO_PIN_9
#define MCU_ADDR_DO_A9_PIN GPIO_PIN_9
#define MCU_TF_CS_D10_GPIO_PORT GPIOD
#define MCU_RLED_FBK_F9_PIN GPIO_PIN_9
#define MCU_WDI_D12_GPIO_PORT GPIOD
#define MCU_VPOS_CTRL_E13_GPIO_PORT GPIOE
#define MCU_Fr_Flt_F12_PIN GPIO_PIN_12
#define INTRS485_TX_D5_GPIO_PORT GPIOD
#define MCU_Flash_CS_D8_PIN GPIO_PIN_8
#define MCU_HSD_AN_IS2_F6_GPIO_PORT GPIOF
#define MCU_I2C1_SCL_B8_GPIO_PORT GPIOB
#define MCU_AIN1_C0_PIN GPIO_PIN_0
#define MCU_HSD_IN4_E2_GPIO_PORT GPIOE
#define MCU_AFE_nFault_E14_PIN GPIO_PIN_14
#define MCU_AFE_nFault_E14_GPIO_PORT GPIOE
#define PCB_ID2_A4_GPIO_PORT GPIOA
#define MCU_AIN_P12V_F4_PIN GPIO_PIN_4
#define MCU_AFE_TX_B6_PIN GPIO_PIN_6
#define MCU_SPI2_MOSI_B15_PIN GPIO_PIN_15
#define MCU_WDI_D12_PIN GPIO_PIN_12
#define MCU_Fr_Act_B2_GPIO_PORT GPIOB
#define MCU_PESW_CTRL_D11_PIN GPIO_PIN_11
#define MCU_EPO_F15_PIN GPIO_PIN_15
#define MCU_HSD_DSEL4_A10_PIN GPIO_PIN_10
#define MCU_AFE_RX_B7_PIN GPIO_PIN_7
#define MCU_HSD_DEN2_G5_GPIO_PORT GPIOG
#define MCU_VPOS_CTRL_E13_PIN GPIO_PIN_13
#define MCU_AI_NTC_POS_F10_GPIO_PORT GPIOF
#define MCU_AIN3_C3_GPIO_PORT GPIOC
#define MCU_DI_ADDR_F14_GPIO_PORT GPIOF
#define MCU_HSD_IN4_E2_PIN GPIO_PIN_2
#define MCU_HSD_IN7_G7_PIN GPIO_PIN_7
#define MCU_DR_IN_F13_GPIO_PORT GPIOF
#define MCU_HSD_IN8_G8_GPIO_PORT GPIOG
#define MCU_HSD_DSEL3_G6_PIN GPIO_PIN_6
#define MCU_Flash_CS_D8_GPIO_PORT GPIOD
#define MCU_HSD_DSEL1_E4_GPIO_PORT GPIOE
#define MCU_HSD_DSEL4_A10_GPIO_PORT GPIOA
#define MCU_RLY2_CTRL_D14_GPIO_PORT GPIOD
#define MCU_HV_SPI_SCLK_C10_GPIO_PORT GPIOC
#define MCU_QS_DI_D3_GPIO_PORT GPIOD
#define MCU_RLY2_CTRL_D14_PIN GPIO_PIN_14
#define MCU_RS485_2TX_C6_PIN GPIO_PIN_6
#define MCU_AFE_RX_B7_GPIO_PORT GPIOB
#define MCU_AIN_P24V_F3_PIN GPIO_PIN_3
#define MCU_RS485_2RX_C7_PIN GPIO_PIN_7
#define MCU_NEGMOS_CTRL_G12_GPIO_PORT GPIOG
#define MCU_FUSE_DI_D4_GPIO_PORT GPIOD
#define MCU_RKCAN_RX_A11_GPIO_PORT GPIOA
#define MCU_FAN_DI_G9_PIN GPIO_PIN_9
#define MCU_AFE_CS2_E10_GPIO_PORT GPIOE
#define MCU_GLED_FBK_F8_GPIO_PORT GPIOF
#define MCU_HV_SPI_MISO_C11_PIN GPIO_PIN_11
#define MCU_RMII_RESET_B0_GPIO_PORT GPIOB
#define MCU_HSD_DEN2_G5_PIN GPIO_PIN_5
#define MCU_AIN2_C2_GPIO_PORT GPIOC
#define MCU_POSMOS_CTRL_G10_PIN GPIO_PIN_10
#define INTRS485_RX_D6_GPIO_PORT GPIOD
#define MCU_SPI2_MISO_B14_PIN GPIO_PIN_14
#define MCU_HSD_IN7_G7_GPIO_PORT GPIOG
#define MCU_NEG_RLY_DI_D1_PIN GPIO_PIN_1
#define MCU_HSD_IN3_E3_PIN GPIO_PIN_3
#define MCU_DR_IN_F13_PIN GPIO_PIN_13
#define RTC_SDA_F0_GPIO_PORT GPIOF
#define MCU_HV_EN_E8_PIN GPIO_PIN_8
#define MCU_RS485_2ROE_C8_GPIO_PORT GPIOC
#define MCU_DI_RSV1_B1_GPIO_PORT GPIOB
#define MCU_YLED_FBK_F7_PIN GPIO_PIN_7
#define MCU_INTCAN_TX_B13_PIN GPIO_PIN_13
#define MCU_DI_RSV2_F11_GPIO_PORT GPIOF
#define RTC_SCL_F1_PIN GPIO_PIN_1
#define MCU_HSD_IN1_C13_GPIO_PORT GPIOC
#define MCU_INTCAN_RX_B12_GPIO_PORT GPIOB
/* user code [Shared Macros] begin */

/* user code [Shared Macros] end */

/* External Constants  */
/* user code [External Constants] begin */

/* user code [External Constants] end */

/* External Variables */
/* user code [External Variables] begin */

/* user code [External Variables] end */

void msd_system_init(void);
void msd_clock_init(void);
void msd_dma_init(void);
void msd_dma_deinit(void);
void msd_gpio_init(void);
void msd_gpio_deinit(void);
void msd_adc0_init(void);
void msd_adc0_deinit(void);
void msd_adc2_init(void);
void msd_adc2_deinit(void);
void msd_can0_init(void);
void msd_can0_deinit(void);
void msd_can1_init(void);
void msd_can1_deinit(void);
void msd_enet_init(void);
void msd_enet_deinit(void);
void msd_fwdgt_init(void);
void msd_i2c0_init(void);
void msd_i2c0_deinit(void);
void msd_i2c1_init(void);
void msd_i2c1_deinit(void);
void msd_i2c2_init(void);
void msd_i2c2_deinit(void);
void msd_spi0_init(void);
void msd_spi0_deinit(void);
void msd_spi1_init(void);
void msd_spi1_deinit(void);
void msd_spi2_init(void);
void msd_spi2_deinit(void);
void msd_timer0_init(void);
void msd_timer0_deinit(void);
void msd_timer1_init(void);
void msd_timer1_deinit(void);
void msd_timer6_init(void);
void msd_timer6_deinit(void);
void msd_usart0_init(void);
void msd_usart0_deinit(void);
void msd_usart1_init(void);
void msd_usart1_deinit(void);
void msd_usart5_init(void);
void msd_usart5_deinit(void);

/* user code [Public Functions] begin */

/* user code [Public Functions] end */

#ifdef __cplusplus
}
 #endif

#endif /*GD32F527_INIT_H */
