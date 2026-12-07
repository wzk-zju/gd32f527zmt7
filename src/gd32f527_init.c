/*
    \file  gd32f527_init.c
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

#include "gd32f527_init.h"
#include "gd32f527_it.h"

/* External Includes*/
/* user code [External Includes] begin */
#include "bsp/bsp_board.h"
#include "bsp/peripheral/bsp_timer.h"
#include "bsp/peripheral/lan8720.h"
/* user code [External Includes] end */

/* Private Type Definitions */
/* user code [Private Type Definitions] begin */

/* user code [Private Type Definitions] end */

/* Private Macros */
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
    \brief      SYSTEM initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_system_init(void)
{
    /* user code [system_init local 0] begin */

    /* user code [system_init local 0] end */

    rcu_periph_clock_enable(RCU_SYSCFG);

    nvic_priority_group_set(NVIC_PRIGROUP_PRE4_SUB0);

    nvic_exception_irq_enable(SVCall_IRQn, 0, 0);
    nvic_exception_irq_enable(PendSV_IRQn, 0, 0);
    nvic_exception_irq_enable(SysTick_IRQn, 15, 0);
    nvic_irq_enable(SYSCFG_SRAM_ECC_ER_IRQn, 0, 0);

    /* user code [system_init local 1] begin */

    /* user code [system_init local 1] end */
}

/*!
    \brief      CLOCK initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_clock_init(void)
{
    /* user code [clock_init local 0] begin */

    uint32_t saved_primask = __get_PRIMASK();
    __disable_irq();

    /* user code [clock_init local 0] end */

    rcu_osci_on(RCU_HXTAL);
    while (rcu_osci_stab_wait(RCU_HXTAL) != SUCCESS);

    rcu_osci_on(RCU_IRC32K);
    while (rcu_osci_stab_wait(RCU_IRC32K) != SUCCESS);

    RCU_APB1EN |= RCU_APB1EN_PMUEN;
    PMU_CTL |= PMU_CTL_LDOVS;

    rcu_ahb_clock_config(RCU_AHB_CKSYS_DIV1);
    rcu_apb1_clock_config(RCU_APB1_CKAHB_DIV4);
    rcu_apb2_clock_config(RCU_APB2_CKAHB_DIV4);

    rcu_pll_config(RCU_PLLSRC_HXTAL, (20U), (400U), (2U), (4U));
    rcu_osci_on(RCU_PLL_CK);
    while (rcu_osci_stab_wait(RCU_PLL_CK) != SUCCESS);

    /* Enable the high-drive */
    PMU_CTL |= PMU_CTL_HDEN;
    while (0U == (PMU_CS & PMU_CS_HDRF)) {}

    /* select the high-drive mode */
    PMU_CTL |= PMU_CTL_HDS;
    while (0U == (PMU_CS & PMU_CS_HDSRF)) {}

    rcu_system_clock_source_config(RCU_CKSYSSRC_PLLP);
    while (RCU_SCSS_PLLP != rcu_system_clock_source_get());

    /* update SystemCoreClock value */
    SystemCoreClockUpdate();

    /* setup systick timer for 1000Hz interrupts */
    if (SysTick_Config(SystemCoreClock / 1000U))
    {
        /* capture error */
        while (1);
    }

    systick_clksource_set(SYSTICK_CLKSOURCE_HCLK);

    /* user code [clock_init local 1] begin */

    /* Both APB buses run at 50 MHz, giving TIMER0/1/6 a 100 MHz clock. */
    rcu_timer_clock_prescaler_config(RCU_TIMER_PSC_MUL2);
    bsp_board_stop_boot_tick();
    __set_PRIMASK(saved_primask);

    /* user code [clock_init local 1] end */
}

/*!
    \brief      DMA initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_dma_init(void)
{
    /* user code [dma_init local 0] begin */

    /* user code [dma_init local 0] end */

    rcu_periph_clock_enable(RCU_DMA0);
    rcu_periph_clock_enable(RCU_DMA1);

    nvic_irq_enable(DMA0_Channel0_IRQn, 6, 0);
    nvic_irq_enable(DMA0_Channel2_IRQn, 6, 0);
    nvic_irq_enable(DMA0_Channel3_IRQn, 6, 0);
    nvic_irq_enable(DMA0_Channel4_IRQn, 6, 0);
    nvic_irq_enable(DMA0_Channel5_IRQn, 6, 0);
    nvic_irq_enable(DMA0_Channel6_IRQn, 6, 0);
    nvic_irq_enable(DMA1_Channel0_IRQn, 6, 0);
    nvic_irq_enable(DMA1_Channel1_IRQn, 6, 0);
    nvic_irq_enable(DMA1_Channel2_IRQn, 6, 0);
    nvic_irq_enable(DMA1_Channel3_IRQn, 6, 0);
    nvic_irq_enable(DMA1_Channel4_IRQn, 6, 0);
    nvic_irq_enable(DMA1_Channel5_IRQn, 6, 0);
    nvic_irq_enable(DMA1_Channel6_IRQn, 6, 0);
    nvic_irq_enable(DMA1_Channel7_IRQn, 6, 0);
    nvic_irq_enable(DMA0_Channel7_IRQn, 6, 0);

    /* user code [dma_init local 1] begin */

    /* user code [dma_init local 1] end */
}

/*!
    \brief      DMA deinitialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_dma_deinit(void)
{
    /* user code [dma_deinit local 0] begin */

    /* user code [dma_deinit local 0] end */

    rcu_periph_clock_disable(RCU_DMA0);
    rcu_periph_clock_disable(RCU_DMA1);

    /* user code [dma_deinit local 1] begin */

    /* user code [dma_deinit local 1] end */
}

/*!
    \brief      GPIO initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_gpio_init(void)
{
    /* user code [gpio_init local 0] begin */

    /* user code [gpio_init local 0] end */

    rcu_periph_clock_enable(RCU_GPIOG);
    rcu_periph_clock_enable(RCU_GPIOD);
    rcu_periph_clock_enable(RCU_GPIOC);
    rcu_periph_clock_enable(RCU_GPIOF);
    rcu_periph_clock_enable(RCU_GPIOE);
    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_GPIOA);

    gpio_mode_set(MCU_Fr_Act_B2_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_Fr_Act_B2_PIN);

    gpio_bit_reset(MCU_YLED_CTRL_G0_GPIO_PORT, MCU_YLED_CTRL_G0_PIN);
    gpio_mode_set(MCU_YLED_CTRL_G0_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_YLED_CTRL_G0_PIN);
    gpio_output_options_set(MCU_YLED_CTRL_G0_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_YLED_CTRL_G0_PIN);

    gpio_mode_set(MCU_FDCAN_INT_G2_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_FDCAN_INT_G2_PIN);

    gpio_bit_reset(MCU_GLED_CTRL_G1_GPIO_PORT, MCU_GLED_CTRL_G1_PIN);
    gpio_mode_set(MCU_GLED_CTRL_G1_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_GLED_CTRL_G1_PIN);
    gpio_output_options_set(MCU_GLED_CTRL_G1_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_GLED_CTRL_G1_PIN);

    gpio_bit_reset(MCU_HSD_IN6_G4_GPIO_PORT, MCU_HSD_IN6_G4_PIN);
    gpio_mode_set(MCU_HSD_IN6_G4_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_HSD_IN6_G4_PIN);
    gpio_output_options_set(MCU_HSD_IN6_G4_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_HSD_IN6_G4_PIN);

    gpio_bit_reset(MCU_HSD_IN5_G3_GPIO_PORT, MCU_HSD_IN5_G3_PIN);
    gpio_mode_set(MCU_HSD_IN5_G3_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_HSD_IN5_G3_PIN);
    gpio_output_options_set(MCU_HSD_IN5_G3_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_HSD_IN5_G3_PIN);

    gpio_bit_reset(MCU_HSD_DSEL3_G6_GPIO_PORT, MCU_HSD_DSEL3_G6_PIN);
    gpio_mode_set(MCU_HSD_DSEL3_G6_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_HSD_DSEL3_G6_PIN);
    gpio_output_options_set(MCU_HSD_DSEL3_G6_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_HSD_DSEL3_G6_PIN);

    gpio_bit_reset(MCU_HSD_DEN2_G5_GPIO_PORT, MCU_HSD_DEN2_G5_PIN);
    gpio_mode_set(MCU_HSD_DEN2_G5_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_HSD_DEN2_G5_PIN);
    gpio_output_options_set(MCU_HSD_DEN2_G5_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_HSD_DEN2_G5_PIN);

    gpio_bit_reset(MCU_HSD_IN8_G8_GPIO_PORT, MCU_HSD_IN8_G8_PIN);
    gpio_mode_set(MCU_HSD_IN8_G8_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_HSD_IN8_G8_PIN);
    gpio_output_options_set(MCU_HSD_IN8_G8_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_HSD_IN8_G8_PIN);

    gpio_bit_reset(MCU_HSD_IN7_G7_GPIO_PORT, MCU_HSD_IN7_G7_PIN);
    gpio_mode_set(MCU_HSD_IN7_G7_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_HSD_IN7_G7_PIN);
    gpio_output_options_set(MCU_HSD_IN7_G7_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_HSD_IN7_G7_PIN);

    gpio_mode_set(MCU_FAN_DI_G9_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_FAN_DI_G9_PIN);

    gpio_bit_reset(MCU_RS485_2ROE_C8_GPIO_PORT, MCU_RS485_2ROE_C8_PIN);
    gpio_mode_set(MCU_RS485_2ROE_C8_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_RS485_2ROE_C8_PIN);
    gpio_output_options_set(MCU_RS485_2ROE_C8_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_RS485_2ROE_C8_PIN);

    gpio_bit_reset(MCU_WDI_D12_GPIO_PORT, MCU_WDI_D12_PIN);
    gpio_mode_set(MCU_WDI_D12_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_WDI_D12_PIN);
    gpio_output_options_set(MCU_WDI_D12_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_WDI_D12_PIN);

    gpio_bit_reset(MCU_PESW_CTRL_D11_GPIO_PORT, MCU_PESW_CTRL_D11_PIN);
    gpio_mode_set(MCU_PESW_CTRL_D11_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_PESW_CTRL_D11_PIN);
    gpio_output_options_set(MCU_PESW_CTRL_D11_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_PESW_CTRL_D11_PIN);

    gpio_mode_set(MCU_Fr_Flt_F12_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_Fr_Flt_F12_PIN);

    gpio_bit_reset(MCU_RLY2_CTRL_D14_GPIO_PORT, MCU_RLY2_CTRL_D14_PIN);
    gpio_mode_set(MCU_RLY2_CTRL_D14_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_RLY2_CTRL_D14_PIN);
    gpio_output_options_set(MCU_RLY2_CTRL_D14_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_RLY2_CTRL_D14_PIN);

    gpio_mode_set(MCU_DI_RSV2_F11_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_DI_RSV2_F11_PIN);

    gpio_mode_set(MCU_P24VIN_RST_D13_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_P24VIN_RST_D13_PIN);

    gpio_bit_set(MCU_TF_CS_D10_GPIO_PORT, MCU_TF_CS_D10_PIN);
    gpio_mode_set(MCU_TF_CS_D10_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_TF_CS_D10_PIN);
    gpio_output_options_set(MCU_TF_CS_D10_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_TF_CS_D10_PIN);

    gpio_bit_set(EEP_WP_B11_GPIO_PORT, EEP_WP_B11_PIN);
    gpio_mode_set(EEP_WP_B11_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, EEP_WP_B11_PIN);
    gpio_output_options_set(EEP_WP_B11_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, EEP_WP_B11_PIN);

    gpio_mode_set(MCU_DI_ADDR_F14_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_DI_ADDR_F14_PIN);

    gpio_mode_set(MCU_NEG_RLY_DI_D1_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_NEG_RLY_DI_D1_PIN);

    gpio_mode_set(MCU_DR_IN_F13_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_DR_IN_F13_PIN);

    gpio_bit_reset(MCU_RLY1_CTRL_D15_GPIO_PORT, MCU_RLY1_CTRL_D15_PIN);
    gpio_mode_set(MCU_RLY1_CTRL_D15_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_RLY1_CTRL_D15_PIN);
    gpio_output_options_set(MCU_RLY1_CTRL_D15_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_RLY1_CTRL_D15_PIN);

    gpio_mode_set(MCU_POS_RLY_DI_D0_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_POS_RLY_DI_D0_PIN);

    gpio_mode_set(MCU_QS_DI_D3_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_QS_DI_D3_PIN);

    gpio_mode_set(MCU_EPO_F15_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_EPO_F15_PIN);

    gpio_mode_set(MCU_PCHG_RLY_DI_D2_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_PCHG_RLY_DI_D2_PIN);

    gpio_mode_set(MCU_FUSE_DI_D4_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_FUSE_DI_D4_PIN);

    gpio_bit_reset(INTRS485_DIR_D7_GPIO_PORT, INTRS485_DIR_D7_PIN);
    gpio_mode_set(INTRS485_DIR_D7_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, INTRS485_DIR_D7_PIN);
    gpio_output_options_set(INTRS485_DIR_D7_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, INTRS485_DIR_D7_PIN);

    gpio_bit_set(MCU_WDT_EN_D9_GPIO_PORT, MCU_WDT_EN_D9_PIN);
    gpio_mode_set(MCU_WDT_EN_D9_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_WDT_EN_D9_PIN);
    gpio_output_options_set(MCU_WDT_EN_D9_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_WDT_EN_D9_PIN);

    gpio_bit_set(MCU_Flash_CS_D8_GPIO_PORT, MCU_Flash_CS_D8_PIN);
    gpio_mode_set(MCU_Flash_CS_D8_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_Flash_CS_D8_PIN);
    gpio_output_options_set(MCU_Flash_CS_D8_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_Flash_CS_D8_PIN);

    gpio_bit_reset(MCU_HSD_DSEL2_E0_GPIO_PORT, MCU_HSD_DSEL2_E0_PIN);
    gpio_mode_set(MCU_HSD_DSEL2_E0_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_HSD_DSEL2_E0_PIN);
    gpio_output_options_set(MCU_HSD_DSEL2_E0_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_HSD_DSEL2_E0_PIN);

    gpio_bit_reset(MCU_HSD_IN4_E2_GPIO_PORT, MCU_HSD_IN4_E2_PIN);
    gpio_mode_set(MCU_HSD_IN4_E2_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_HSD_IN4_E2_PIN);
    gpio_output_options_set(MCU_HSD_IN4_E2_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_HSD_IN4_E2_PIN);

    gpio_bit_reset(MCU_HSD_DSEL1_E4_GPIO_PORT, MCU_HSD_DSEL1_E4_PIN);
    gpio_mode_set(MCU_HSD_DSEL1_E4_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_HSD_DSEL1_E4_PIN);
    gpio_output_options_set(MCU_HSD_DSEL1_E4_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_HSD_DSEL1_E4_PIN);

    gpio_bit_reset(MCU_HSD_IN3_E3_GPIO_PORT, MCU_HSD_IN3_E3_PIN);
    gpio_mode_set(MCU_HSD_IN3_E3_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_HSD_IN3_E3_PIN);
    gpio_output_options_set(MCU_HSD_IN3_E3_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_HSD_IN3_E3_PIN);

    gpio_bit_reset(MCU_HSD_IN2_E6_GPIO_PORT, MCU_HSD_IN2_E6_PIN);
    gpio_mode_set(MCU_HSD_IN2_E6_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_HSD_IN2_E6_PIN);
    gpio_output_options_set(MCU_HSD_IN2_E6_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_HSD_IN2_E6_PIN);

    gpio_bit_reset(MCU_HSD_DEN1_E5_GPIO_PORT, MCU_HSD_DEN1_E5_PIN);
    gpio_mode_set(MCU_HSD_DEN1_E5_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_HSD_DEN1_E5_PIN);
    gpio_output_options_set(MCU_HSD_DEN1_E5_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_HSD_DEN1_E5_PIN);

    gpio_bit_reset(MCU_HV_EN_E8_GPIO_PORT, MCU_HV_EN_E8_PIN);
    gpio_mode_set(MCU_HV_EN_E8_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_HV_EN_E8_PIN);
    gpio_output_options_set(MCU_HV_EN_E8_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_HV_EN_E8_PIN);

    gpio_bit_reset(MCU_RLED_CTRL_E7_GPIO_PORT, MCU_RLED_CTRL_E7_PIN);
    gpio_mode_set(MCU_RLED_CTRL_E7_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_RLED_CTRL_E7_PIN);
    gpio_output_options_set(MCU_RLED_CTRL_E7_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_RLED_CTRL_E7_PIN);

    gpio_mode_set(MCU_Fr_WRN_A6_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_Fr_WRN_A6_PIN);

    gpio_mode_set(MCU_FUSE2_DI_A5_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_FUSE2_DI_A5_PIN);

    gpio_mode_set(MCU_AFE_WAKE_E9_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_AFE_WAKE_E9_PIN);

    gpio_bit_reset(MCU_ADDR_DO_A9_GPIO_PORT, MCU_ADDR_DO_A9_PIN);
    gpio_mode_set(MCU_ADDR_DO_A9_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_ADDR_DO_A9_PIN);
    gpio_output_options_set(MCU_ADDR_DO_A9_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_ADDR_DO_A9_PIN);

    gpio_bit_reset(MCU_HSD_IN1_C13_GPIO_PORT, MCU_HSD_IN1_C13_PIN);
    gpio_mode_set(MCU_HSD_IN1_C13_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_HSD_IN1_C13_PIN);
    gpio_output_options_set(MCU_HSD_IN1_C13_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_HSD_IN1_C13_PIN);

    gpio_bit_set(MCU_AFE_CS1_E11_GPIO_PORT, MCU_AFE_CS1_E11_PIN);
    gpio_mode_set(MCU_AFE_CS1_E11_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_AFE_CS1_E11_PIN);
    gpio_output_options_set(MCU_AFE_CS1_E11_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_AFE_CS1_E11_PIN);

    gpio_bit_set(MCU_HV_SPI_CS_A15_GPIO_PORT, MCU_HV_SPI_CS_A15_PIN);
    gpio_mode_set(MCU_HV_SPI_CS_A15_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_HV_SPI_CS_A15_PIN);
    gpio_output_options_set(MCU_HV_SPI_CS_A15_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_HV_SPI_CS_A15_PIN);

    gpio_bit_set(MCU_AFE_CS2_E10_GPIO_PORT, MCU_AFE_CS2_E10_PIN);
    gpio_mode_set(MCU_AFE_CS2_E10_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_AFE_CS2_E10_PIN);
    gpio_output_options_set(MCU_AFE_CS2_E10_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_AFE_CS2_E10_PIN);

    gpio_bit_reset(MCU_VPOS_CTRL_E13_GPIO_PORT, MCU_VPOS_CTRL_E13_PIN);
    gpio_mode_set(MCU_VPOS_CTRL_E13_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_VPOS_CTRL_E13_PIN);
    gpio_output_options_set(MCU_VPOS_CTRL_E13_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_VPOS_CTRL_E13_PIN);

    gpio_mode_set(MCU_AFE_INTR_E12_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_AFE_INTR_E12_PIN);

    gpio_bit_reset(MCU_POSMOS_CTRL_G10_GPIO_PORT, MCU_POSMOS_CTRL_G10_PIN);
    gpio_mode_set(MCU_POSMOS_CTRL_G10_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_POSMOS_CTRL_G10_PIN);
    gpio_output_options_set(MCU_POSMOS_CTRL_G10_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_POSMOS_CTRL_G10_PIN);

    gpio_bit_reset(MCU_HSD_DSEL4_A10_GPIO_PORT, MCU_HSD_DSEL4_A10_PIN);
    gpio_mode_set(MCU_HSD_DSEL4_A10_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_HSD_DSEL4_A10_PIN);
    gpio_output_options_set(MCU_HSD_DSEL4_A10_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_HSD_DSEL4_A10_PIN);

    gpio_bit_reset(MCU_IsoSPI_SEL_E15_GPIO_PORT, MCU_IsoSPI_SEL_E15_PIN);
    gpio_mode_set(MCU_IsoSPI_SEL_E15_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_IsoSPI_SEL_E15_PIN);
    gpio_output_options_set(MCU_IsoSPI_SEL_E15_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_IsoSPI_SEL_E15_PIN);

    gpio_mode_set(MCU_RTC_INT_F2_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_RTC_INT_F2_PIN);

    gpio_mode_set(MCU_AFE_nFault_E14_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_AFE_nFault_E14_PIN);

    gpio_bit_reset(MCU_NEGMOS_CTRL_G12_GPIO_PORT, MCU_NEGMOS_CTRL_G12_PIN);
    gpio_mode_set(MCU_NEGMOS_CTRL_G12_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_NEGMOS_CTRL_G12_PIN);
    gpio_output_options_set(MCU_NEGMOS_CTRL_G12_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_NEGMOS_CTRL_G12_PIN);

    gpio_mode_set(MCU_DI_RSV1_B1_GPIO_PORT, GPIO_MODE_INPUT, GPIO_PUPD_NONE, MCU_DI_RSV1_B1_PIN);

    gpio_bit_set(MCU_FDCAN_CS_G15_GPIO_PORT, MCU_FDCAN_CS_G15_PIN);
    gpio_mode_set(MCU_FDCAN_CS_G15_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_FDCAN_CS_G15_PIN);
    gpio_output_options_set(MCU_FDCAN_CS_G15_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_FDCAN_CS_G15_PIN);

    gpio_bit_reset(MCU_RMII_RESET_B0_GPIO_PORT, MCU_RMII_RESET_B0_PIN);
    gpio_mode_set(MCU_RMII_RESET_B0_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, MCU_RMII_RESET_B0_PIN);
    gpio_output_options_set(MCU_RMII_RESET_B0_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_RMII_RESET_B0_PIN);

    /* user code [gpio_init local 1] begin */

    /* user code [gpio_init local 1] end */
}

/*!
    \brief      GPIO deinitialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_gpio_deinit(void)
{
    /* user code [gpio_deinit local 0] begin */

    /* user code [gpio_deinit local 0] end */

    rcu_periph_clock_disable(RCU_GPIOG);
    rcu_periph_clock_disable(RCU_GPIOD);
    rcu_periph_clock_disable(RCU_GPIOC);
    rcu_periph_clock_disable(RCU_GPIOF);
    rcu_periph_clock_disable(RCU_GPIOE);
    rcu_periph_clock_disable(RCU_GPIOB);
    rcu_periph_clock_disable(RCU_GPIOA);

    /* user code [gpio_deinit local 1] begin */

    /* user code [gpio_deinit local 1] end */
}

/*!
    \brief      ADC0 initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_adc0_init(void)
{
    /* user code [adc0_init local 0] begin */

    /* user code [adc0_init local 0] end */

    dma_single_data_parameter_struct adc0_dma_single_data_parameter;

    rcu_periph_clock_enable(RCU_ADC0);

    gpio_mode_set(PCB_ID2_A4_GPIO_PORT, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, PCB_ID2_A4_PIN);

    gpio_mode_set(PCB_ID1_A3_GPIO_PORT, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, PCB_ID1_A3_PIN);

    adc_sync_mode_config(ADC_SYNC_MODE_INDEPENDENT);
    adc_clock_config(ADC_ADCCK_PCLK2_DIV2);
    adc_data_alignment_config(ADC0, ADC_DATAALIGN_RIGHT);
    adc_resolution_config(ADC0, ADC_RESOLUTION_12B);
    adc_channel_length_config(ADC0, ADC_ROUTINE_CHANNEL, 2);
    adc_special_function_config(ADC0, ADC_SCAN_MODE, ENABLE);
    adc_routine_channel_config(ADC0, 0, ADC_CHANNEL_3, ADC_SAMPLETIME_3);
    adc_routine_channel_config(ADC0, 1, ADC_CHANNEL_4, ADC_SAMPLETIME_3);
    adc_external_trigger_config(ADC0, ADC_ROUTINE_CHANNEL, EXTERNAL_TRIGGER_DISABLE);

    dma_single_data_para_struct_init(&adc0_dma_single_data_parameter);

    adc0_dma_single_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    adc0_dma_single_data_parameter.memory0_addr = 0x00000000;
    adc0_dma_single_data_parameter.periph_addr = 0x4001204C;
    adc0_dma_single_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    adc0_dma_single_data_parameter.periph_memory_width = DMA_PERIPH_WIDTH_16BIT;
    adc0_dma_single_data_parameter.direction = DMA_PERIPH_TO_MEMORY;
    adc0_dma_single_data_parameter.number = 0;
    adc0_dma_single_data_parameter.priority = DMA_PRIORITY_HIGH;
    dma_single_data_mode_init(DMA1, DMA_CH4, &adc0_dma_single_data_parameter);

    dma_circulation_enable(DMA1, DMA_CH4);
    dma_channel_subperipheral_select(DMA1, DMA_CH4, DMA_SUBPERI0);
    dma_switch_buffer_mode_enable(DMA1, DMA_CH4, DISABLE);

    nvic_irq_enable(ADC_IRQn, 6, 0);

    /* user code [adc0_init local 1] begin */

    /* user code [adc0_init local 1] end */
}

/*!
    \brief      ADC0 deinitialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_adc0_deinit(void)
{
    /* user code [adc0_deinit local 0] begin */

    /* user code [adc0_deinit local 0] end */
    adc_deinit();

    rcu_periph_clock_disable(RCU_ADC0);

    dma_deinit(DMA1, DMA_CH4);

    /* user code [adc0_deinit local 1] begin */

    /* user code [adc0_deinit local 1] end */
}

/*!
    \brief      ADC2 initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_adc2_init(void)
{
    /* user code [adc2_init local 0] begin */

    /* user code [adc2_init local 0] end */

    dma_single_data_parameter_struct adc2_dma_single_data_parameter;

    rcu_periph_clock_enable(RCU_ADC2);

    gpio_mode_set(MCU_YLED_FBK_F7_GPIO_PORT, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, MCU_YLED_FBK_F7_PIN);

    gpio_mode_set(MCU_AI_NTC_POS_F10_GPIO_PORT, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, MCU_AI_NTC_POS_F10_PIN);

    gpio_mode_set(MCU_HSD_AN_IS2_F6_GPIO_PORT, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, MCU_HSD_AN_IS2_F6_PIN);

    gpio_mode_set(MCU_AIN3_C3_GPIO_PORT, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, MCU_AIN3_C3_PIN);

    gpio_mode_set(MCU_RLED_FBK_F9_GPIO_PORT, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, MCU_RLED_FBK_F9_PIN);

    gpio_mode_set(MCU_GLED_FBK_F8_GPIO_PORT, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, MCU_GLED_FBK_F8_PIN);

    gpio_mode_set(MCU_AIN_P24V_F3_GPIO_PORT, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, MCU_AIN_P24V_F3_PIN);

    gpio_mode_set(MCU_AIN1_C0_GPIO_PORT, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, MCU_AIN1_C0_PIN);

    gpio_mode_set(MCU_HSD_AN_IS1_F5_GPIO_PORT, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, MCU_HSD_AN_IS1_F5_PIN);

    gpio_mode_set(MCU_AIN2_C2_GPIO_PORT, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, MCU_AIN2_C2_PIN);

    gpio_mode_set(MCU_AIN4_A0_GPIO_PORT, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, MCU_AIN4_A0_PIN);

    gpio_mode_set(MCU_AIN_P12V_F4_GPIO_PORT, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, MCU_AIN_P12V_F4_PIN);

    adc_sync_mode_config(ADC_SYNC_MODE_INDEPENDENT);
    adc_clock_config(ADC_ADCCK_PCLK2_DIV2);
    adc_data_alignment_config(ADC2, ADC_DATAALIGN_RIGHT);
    adc_resolution_config(ADC2, ADC_RESOLUTION_12B);
    adc_channel_length_config(ADC2, ADC_ROUTINE_CHANNEL, 12);
    adc_special_function_config(ADC2, ADC_SCAN_MODE, ENABLE);
    adc_routine_channel_config(ADC2, 0, ADC_CHANNEL_0, ADC_SAMPLETIME_3);
    adc_routine_channel_config(ADC2, 1, ADC_CHANNEL_4, ADC_SAMPLETIME_3);
    adc_routine_channel_config(ADC2, 2, ADC_CHANNEL_5, ADC_SAMPLETIME_3);
    adc_routine_channel_config(ADC2, 3, ADC_CHANNEL_6, ADC_SAMPLETIME_3);
    adc_routine_channel_config(ADC2, 4, ADC_CHANNEL_7, ADC_SAMPLETIME_3);
    adc_routine_channel_config(ADC2, 5, ADC_CHANNEL_8, ADC_SAMPLETIME_3);
    adc_routine_channel_config(ADC2, 6, ADC_CHANNEL_9, ADC_SAMPLETIME_3);
    adc_routine_channel_config(ADC2, 7, ADC_CHANNEL_10, ADC_SAMPLETIME_3);
    adc_routine_channel_config(ADC2, 8, ADC_CHANNEL_12, ADC_SAMPLETIME_3);
    adc_routine_channel_config(ADC2, 9, ADC_CHANNEL_13, ADC_SAMPLETIME_3);
    adc_routine_channel_config(ADC2, 10, ADC_CHANNEL_14, ADC_SAMPLETIME_3);
    adc_routine_channel_config(ADC2, 11, ADC_CHANNEL_15, ADC_SAMPLETIME_3);
    adc_external_trigger_config(ADC2, ADC_ROUTINE_CHANNEL, EXTERNAL_TRIGGER_DISABLE);

    dma_single_data_para_struct_init(&adc2_dma_single_data_parameter);

    adc2_dma_single_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    adc2_dma_single_data_parameter.memory0_addr = 0x00000000;
    adc2_dma_single_data_parameter.periph_addr = 0x4001224C;
    adc2_dma_single_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    adc2_dma_single_data_parameter.periph_memory_width = DMA_PERIPH_WIDTH_16BIT;
    adc2_dma_single_data_parameter.direction = DMA_PERIPH_TO_MEMORY;
    adc2_dma_single_data_parameter.number = 0;
    adc2_dma_single_data_parameter.priority = DMA_PRIORITY_HIGH;
    dma_single_data_mode_init(DMA1, DMA_CH1, &adc2_dma_single_data_parameter);

    dma_circulation_enable(DMA1, DMA_CH1);
    dma_channel_subperipheral_select(DMA1, DMA_CH1, DMA_SUBPERI2);
    dma_switch_buffer_mode_enable(DMA1, DMA_CH1, DISABLE);

    nvic_irq_enable(ADC_IRQn, 6, 0);

    /* user code [adc2_init local 1] begin */

    /* user code [adc2_init local 1] end */
}

/*!
    \brief      ADC2 deinitialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_adc2_deinit(void)
{
    /* user code [adc2_deinit local 0] begin */

    /* user code [adc2_deinit local 0] end */
    adc_deinit();

    rcu_periph_clock_disable(RCU_ADC2);

    dma_deinit(DMA1, DMA_CH1);

    /* user code [adc2_deinit local 1] begin */

    /* user code [adc2_deinit local 1] end */
}

/*!
    \brief      CAN0 initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_can0_init(void)
{
    /* user code [can0_init local 0] begin */

    /* user code [can0_init local 0] end */

    can_parameter_struct can0_parameter;

    rcu_periph_clock_enable(RCU_CAN0);

    gpio_af_set(MCU_RKCAN_RX_A11_GPIO_PORT, GPIO_AF_9, MCU_RKCAN_RX_A11_PIN);
    gpio_mode_set(MCU_RKCAN_RX_A11_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, MCU_RKCAN_RX_A11_PIN);
    gpio_output_options_set(MCU_RKCAN_RX_A11_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_RKCAN_RX_A11_PIN);

    gpio_af_set(MCU_RKCAN_TX_A12_GPIO_PORT, GPIO_AF_9, MCU_RKCAN_TX_A12_PIN);
    gpio_mode_set(MCU_RKCAN_TX_A12_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, MCU_RKCAN_TX_A12_PIN);
    gpio_output_options_set(MCU_RKCAN_TX_A12_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_RKCAN_TX_A12_PIN);

    can_struct_para_init(CAN_INIT_STRUCT, &can0_parameter);

    can0_parameter.working_mode = CAN_NORMAL_MODE;
    can0_parameter.time_triggered = DISABLE;
    can0_parameter.auto_bus_off_recovery = DISABLE;
    can0_parameter.auto_wake_up = DISABLE;
    can0_parameter.auto_retrans = DISABLE;
    can0_parameter.rec_fifo_overwrite = DISABLE;
    can0_parameter.trans_fifo_order = DISABLE;
    can0_parameter.prescaler = 5;
    can0_parameter.resync_jump_width = CAN_BT_SJW_1TQ;
    can0_parameter.time_segment_1 = CAN_BT_BS1_16TQ;
    can0_parameter.time_segment_2 = CAN_BT_BS2_3TQ;
    can_init(CAN0, &can0_parameter);

    can1_filter_start_bank(14);

    nvic_irq_enable(CAN0_TX_IRQn, 6, 0);
    nvic_irq_enable(CAN0_RX0_IRQn, 6, 0);
    nvic_irq_enable(CAN0_RX1_IRQn, 6, 0);
    nvic_irq_enable(CAN0_EWMC_IRQn, 6, 0);

    /* user code [can0_init local 1] begin */

    /* user code [can0_init local 1] end */
}

/*!
    \brief      CAN0 deinitialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_can0_deinit(void)
{
    /* user code [can0_deinit local 0] begin */

    /* user code [can0_deinit local 0] end */
    can_deinit(CAN0);

    rcu_periph_clock_disable(RCU_CAN0);

    /* user code [can0_deinit local 1] begin */

    /* user code [can0_deinit local 1] end */
}

/*!
    \brief      CAN1 initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_can1_init(void)
{
    /* user code [can1_init local 0] begin */

    /* user code [can1_init local 0] end */

    can_parameter_struct can1_parameter;

    rcu_periph_clock_enable(RCU_CAN1);

    gpio_af_set(MCU_INTCAN_TX_B13_GPIO_PORT, GPIO_AF_9, MCU_INTCAN_TX_B13_PIN);
    gpio_mode_set(MCU_INTCAN_TX_B13_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, MCU_INTCAN_TX_B13_PIN);
    gpio_output_options_set(MCU_INTCAN_TX_B13_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_INTCAN_TX_B13_PIN);

    gpio_af_set(MCU_INTCAN_RX_B12_GPIO_PORT, GPIO_AF_9, MCU_INTCAN_RX_B12_PIN);
    gpio_mode_set(MCU_INTCAN_RX_B12_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, MCU_INTCAN_RX_B12_PIN);
    gpio_output_options_set(MCU_INTCAN_RX_B12_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_INTCAN_RX_B12_PIN);

    can_struct_para_init(CAN_INIT_STRUCT, &can1_parameter);

    can1_parameter.working_mode = CAN_NORMAL_MODE;
    can1_parameter.time_triggered = DISABLE;
    can1_parameter.auto_bus_off_recovery = DISABLE;
    can1_parameter.auto_wake_up = DISABLE;
    can1_parameter.auto_retrans = DISABLE;
    can1_parameter.rec_fifo_overwrite = DISABLE;
    can1_parameter.trans_fifo_order = DISABLE;
    can1_parameter.prescaler = 5;
    can1_parameter.resync_jump_width = CAN_BT_SJW_1TQ;
    can1_parameter.time_segment_1 = CAN_BT_BS1_16TQ;
    can1_parameter.time_segment_2 = CAN_BT_BS2_3TQ;
    can_init(CAN1, &can1_parameter);

    can1_filter_start_bank(14);

    nvic_irq_enable(CAN1_TX_IRQn, 6, 0);
    nvic_irq_enable(CAN1_RX0_IRQn, 6, 0);
    nvic_irq_enable(CAN1_RX1_IRQn, 6, 0);
    nvic_irq_enable(CAN1_EWMC_IRQn, 6, 0);

    /* user code [can1_init local 1] begin */

    /* user code [can1_init local 1] end */
}

/*!
    \brief      CAN1 deinitialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_can1_deinit(void)
{
    /* user code [can1_deinit local 0] begin */

    /* user code [can1_deinit local 0] end */
    can_deinit(CAN1);

    rcu_periph_clock_disable(RCU_CAN1);

    /* user code [can1_deinit local 1] begin */

    /* user code [can1_deinit local 1] end */
}

/*!
    \brief      ENET initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_enet_init(void)
{
    /* user code [enet_init local 0] begin */
    LAN8720_HardwareReset();
    /* Keep EB's RMII and DMA setup, and use the board's LAN8720 init. */
#define enet_init LAN8720_ENET_Init
    /* user code [enet_init local 0] end */

    rcu_periph_clock_enable(RCU_ENET);
    rcu_periph_clock_enable(RCU_ENETTX);
    rcu_periph_clock_enable(RCU_ENETRX);

    gpio_af_set(GPIOA, GPIO_AF_11, GPIO_PIN_2);
    gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_2);
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_MAX, GPIO_PIN_2);

    gpio_af_set(GPIOC, GPIO_AF_11, GPIO_PIN_4);
    gpio_mode_set(GPIOC, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_4);
    gpio_output_options_set(GPIOC, GPIO_OTYPE_PP, GPIO_OSPEED_MAX, GPIO_PIN_4);

    gpio_af_set(GPIOA, GPIO_AF_11, GPIO_PIN_1);
    gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_1);
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_MAX, GPIO_PIN_1);

    gpio_af_set(GPIOG, GPIO_AF_11, GPIO_PIN_11);
    gpio_mode_set(GPIOG, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_11);
    gpio_output_options_set(GPIOG, GPIO_OTYPE_PP, GPIO_OSPEED_MAX, GPIO_PIN_11);

    gpio_af_set(GPIOC, GPIO_AF_11, GPIO_PIN_5);
    gpio_mode_set(GPIOC, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_5);
    gpio_output_options_set(GPIOC, GPIO_OTYPE_PP, GPIO_OSPEED_MAX, GPIO_PIN_5);

    gpio_af_set(GPIOA, GPIO_AF_11, GPIO_PIN_7);
    gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_7);
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_MAX, GPIO_PIN_7);

    gpio_af_set(GPIOG, GPIO_AF_11, GPIO_PIN_13);
    gpio_mode_set(GPIOG, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_13);
    gpio_output_options_set(GPIOG, GPIO_OTYPE_PP, GPIO_OSPEED_MAX, GPIO_PIN_13);

    gpio_af_set(GPIOC, GPIO_AF_11, GPIO_PIN_1);
    gpio_mode_set(GPIOC, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_1);
    gpio_output_options_set(GPIOC, GPIO_OTYPE_PP, GPIO_OSPEED_MAX, GPIO_PIN_1);

    gpio_af_set(GPIOG, GPIO_AF_11, GPIO_PIN_14);
    gpio_mode_set(GPIOG, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_14);
    gpio_output_options_set(GPIOG, GPIO_OTYPE_PP, GPIO_OSPEED_MAX, GPIO_PIN_14);

    syscfg_enet_phy_interface_config(SYSCFG_ENET_PHY_RMII);

    enet_deinit();

    if (ERROR == enet_software_reset())
    {
        while (1) {}
    }

    enet_init(ENET_100M_FULLDUPLEX, ENET_NO_AUTOCHECKSUM, ENET_BROADCAST_FRAMES_PASS);

    enet_interrupt_enable(ENET_DMA_INT_NIE);
    enet_interrupt_enable(ENET_DMA_INT_RIE);

    nvic_irq_enable(ENET_IRQn, 5, 0);

    /* user code [enet_init local 1] begin */
#undef enet_init
    /* user code [enet_init local 1] end */
}

/*!
    \brief      ENET deinitialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_enet_deinit(void)
{
    /* user code [enet_deinit local 0] begin */

    /* user code [enet_deinit local 0] end */

    rcu_periph_clock_disable(RCU_ENET);
    rcu_periph_clock_disable(RCU_ENETTX);
    rcu_periph_clock_disable(RCU_ENETRX);

    /* user code [enet_deinit local 1] begin */

    /* user code [enet_deinit local 1] end */
}

/*!
    \brief      FWDGT initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_fwdgt_init(void)
{
    /* user code [fwdgt_init local 0] begin */

    /* user code [fwdgt_init local 0] end */

    fwdgt_prescaler_value_config(FWDGT_PSC_DIV64);
    fwdgt_reload_value_config(4095);

    /* user code [fwdgt_init local 1] begin */

    fwdgt_write_disable();

    /* user code [fwdgt_init local 1] end */
}

/*!
    \brief      I2C0 initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_i2c0_init(void)
{
    /* user code [i2c0_init local 0] begin */

    /* user code [i2c0_init local 0] end */

    dma_single_data_parameter_struct i2c0_tx_dma_single_data_parameter;

    dma_single_data_parameter_struct i2c0_rx_dma_single_data_parameter;

    rcu_periph_clock_enable(RCU_I2C0);

    gpio_af_set(MCU_I2C1_SDA_B9_GPIO_PORT, GPIO_AF_4, MCU_I2C1_SDA_B9_PIN);
    gpio_mode_set(MCU_I2C1_SDA_B9_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_PULLUP, MCU_I2C1_SDA_B9_PIN);
    gpio_output_options_set(MCU_I2C1_SDA_B9_GPIO_PORT, GPIO_OTYPE_OD, GPIO_OSPEED_50MHZ, MCU_I2C1_SDA_B9_PIN);

    gpio_af_set(MCU_I2C1_SCL_B8_GPIO_PORT, GPIO_AF_4, MCU_I2C1_SCL_B8_PIN);
    gpio_mode_set(MCU_I2C1_SCL_B8_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_PULLUP, MCU_I2C1_SCL_B8_PIN);
    gpio_output_options_set(MCU_I2C1_SCL_B8_GPIO_PORT, GPIO_OTYPE_OD, GPIO_OSPEED_50MHZ, MCU_I2C1_SCL_B8_PIN);

    i2c_digital_noise_filter_config(I2C0, I2C_DF_DISABLE);
    i2c_analog_noise_filter_enable(I2C0);
    i2c_clock_config(I2C0, 100000, I2C_DTCY_2);
    i2c_stretch_scl_low_config(I2C0, I2C_SCLSTRETCH_ENABLE);
    i2c_mode_addr_config(I2C0, I2C_I2CMODE_ENABLE, I2C_ADDFORMAT_7BITS, 0x0);
    i2c_dualaddr_disable(I2C0);
    i2c_slave_response_to_gcall_config(I2C0, I2C_GCEN_DISABLE);
    i2c_enable(I2C0);
    i2c_ack_config(I2C0, I2C_ACK_DISABLE);

    dma_single_data_para_struct_init(&i2c0_tx_dma_single_data_parameter);

    dma_single_data_para_struct_init(&i2c0_rx_dma_single_data_parameter);

    i2c0_tx_dma_single_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    i2c0_tx_dma_single_data_parameter.memory0_addr = 0x00000000;
    i2c0_tx_dma_single_data_parameter.periph_addr = 0x40005410;
    i2c0_tx_dma_single_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    i2c0_tx_dma_single_data_parameter.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    i2c0_tx_dma_single_data_parameter.direction = DMA_MEMORY_TO_PERIPH;
    i2c0_tx_dma_single_data_parameter.number = 0;
    i2c0_tx_dma_single_data_parameter.priority = DMA_PRIORITY_MEDIUM;
    dma_single_data_mode_init(DMA0, DMA_CH6, &i2c0_tx_dma_single_data_parameter);

    dma_circulation_disable(DMA0, DMA_CH6);
    dma_channel_subperipheral_select(DMA0, DMA_CH6, DMA_SUBPERI1);
    dma_switch_buffer_mode_enable(DMA0, DMA_CH6, DISABLE);

    i2c0_rx_dma_single_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    i2c0_rx_dma_single_data_parameter.memory0_addr = 0x00000000;
    i2c0_rx_dma_single_data_parameter.periph_addr = 0x40005410;
    i2c0_rx_dma_single_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    i2c0_rx_dma_single_data_parameter.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    i2c0_rx_dma_single_data_parameter.direction = DMA_PERIPH_TO_MEMORY;
    i2c0_rx_dma_single_data_parameter.number = 0;
    i2c0_rx_dma_single_data_parameter.priority = DMA_PRIORITY_MEDIUM;
    dma_single_data_mode_init(DMA0, DMA_CH5, &i2c0_rx_dma_single_data_parameter);

    dma_circulation_disable(DMA0, DMA_CH5);
    dma_channel_subperipheral_select(DMA0, DMA_CH5, DMA_SUBPERI1);
    dma_switch_buffer_mode_enable(DMA0, DMA_CH5, DISABLE);

    nvic_irq_enable(I2C0_EV_IRQn, 7, 0);
    nvic_irq_enable(I2C0_ER_IRQn, 7, 0);

    /* user code [i2c0_init local 1] begin */

    /* user code [i2c0_init local 1] end */
}

/*!
    \brief      I2C0 deinitialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_i2c0_deinit(void)
{
    /* user code [i2c0_deinit local 0] begin */

    /* user code [i2c0_deinit local 0] end */
    i2c_deinit(I2C0);

    rcu_periph_clock_disable(RCU_I2C0);

    dma_deinit(DMA0, DMA_CH6);

    dma_deinit(DMA0, DMA_CH5);

    /* user code [i2c0_deinit local 1] begin */

    /* user code [i2c0_deinit local 1] end */
}

/*!
    \brief      I2C1 initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_i2c1_init(void)
{
    /* user code [i2c1_init local 0] begin */

    /* user code [i2c1_init local 0] end */

    rcu_periph_clock_enable(RCU_I2C1);

    gpio_af_set(RTC_SCL_F1_GPIO_PORT, GPIO_AF_4, RTC_SCL_F1_PIN);
    gpio_mode_set(RTC_SCL_F1_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_PULLUP, RTC_SCL_F1_PIN);
    gpio_output_options_set(RTC_SCL_F1_GPIO_PORT, GPIO_OTYPE_OD, GPIO_OSPEED_50MHZ, RTC_SCL_F1_PIN);

    gpio_af_set(RTC_SDA_F0_GPIO_PORT, GPIO_AF_4, RTC_SDA_F0_PIN);
    gpio_mode_set(RTC_SDA_F0_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_PULLUP, RTC_SDA_F0_PIN);
    gpio_output_options_set(RTC_SDA_F0_GPIO_PORT, GPIO_OTYPE_OD, GPIO_OSPEED_50MHZ, RTC_SDA_F0_PIN);

    i2c_digital_noise_filter_config(I2C1, I2C_DF_DISABLE);
    i2c_analog_noise_filter_enable(I2C1);
    i2c_clock_config(I2C1, 100000, I2C_DTCY_2);
    i2c_stretch_scl_low_config(I2C1, I2C_SCLSTRETCH_ENABLE);
    i2c_mode_addr_config(I2C1, I2C_I2CMODE_ENABLE, I2C_ADDFORMAT_7BITS, 0x0);
    i2c_dualaddr_disable(I2C1);
    i2c_slave_response_to_gcall_config(I2C1, I2C_GCEN_DISABLE);
    i2c_enable(I2C1);
    i2c_ack_config(I2C1, I2C_ACK_DISABLE);

    nvic_irq_enable(I2C1_ER_IRQn, 7, 0);
    nvic_irq_enable(I2C1_EV_IRQn, 7, 0);

    /* user code [i2c1_init local 1] begin */

    /* user code [i2c1_init local 1] end */
}

/*!
    \brief      I2C1 deinitialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_i2c1_deinit(void)
{
    /* user code [i2c1_deinit local 0] begin */

    /* user code [i2c1_deinit local 0] end */
    i2c_deinit(I2C1);

    rcu_periph_clock_disable(RCU_I2C1);

    /* user code [i2c1_deinit local 1] begin */

    /* user code [i2c1_deinit local 1] end */
}

/*!
    \brief      I2C2 initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_i2c2_init(void)
{
    /* user code [i2c2_init local 0] begin */

    /* user code [i2c2_init local 0] end */

    dma_single_data_parameter_struct i2c2_rx_dma_single_data_parameter;

    rcu_periph_clock_enable(RCU_I2C2);

    gpio_af_set(MCU_ADC_SCL_A8_GPIO_PORT, GPIO_AF_4, MCU_ADC_SCL_A8_PIN);
    gpio_mode_set(MCU_ADC_SCL_A8_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, MCU_ADC_SCL_A8_PIN);
    gpio_output_options_set(MCU_ADC_SCL_A8_GPIO_PORT, GPIO_OTYPE_OD, GPIO_OSPEED_50MHZ, MCU_ADC_SCL_A8_PIN);

    gpio_af_set(MCU_ADC_SDA_C9_GPIO_PORT, GPIO_AF_4, MCU_ADC_SDA_C9_PIN);
    gpio_mode_set(MCU_ADC_SDA_C9_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, MCU_ADC_SDA_C9_PIN);
    gpio_output_options_set(MCU_ADC_SDA_C9_GPIO_PORT, GPIO_OTYPE_OD, GPIO_OSPEED_50MHZ, MCU_ADC_SDA_C9_PIN);

    i2c_digital_noise_filter_config(I2C2, I2C_DF_DISABLE);
    i2c_analog_noise_filter_enable(I2C2);
    i2c_clock_config(I2C2, 100000, I2C_DTCY_2);
    i2c_smbus_type_config(I2C2, I2C_SMBUS_DEVICE);
    i2c_pec_config(I2C2, I2C_PEC_DISABLE);
    i2c_pec_transfer_config(I2C2, I2C_PECTRANS_DISABLE);
    i2c_stretch_scl_low_config(I2C2, I2C_SCLSTRETCH_ENABLE);
    i2c_mode_addr_config(I2C2, I2C_I2CMODE_ENABLE, I2C_ADDFORMAT_7BITS, 0x0);
    i2c_dualaddr_disable(I2C2);
    i2c_slave_response_to_gcall_config(I2C2, I2C_GCEN_DISABLE);
    i2c_sam_timeout_disable(I2C2);
    i2c_enable(I2C2);
    i2c_ack_config(I2C2, I2C_ACK_DISABLE);

    dma_single_data_para_struct_init(&i2c2_rx_dma_single_data_parameter);

    i2c2_rx_dma_single_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    i2c2_rx_dma_single_data_parameter.memory0_addr = 0x00000000;
    i2c2_rx_dma_single_data_parameter.periph_addr = 0x40005C10;
    i2c2_rx_dma_single_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    i2c2_rx_dma_single_data_parameter.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    i2c2_rx_dma_single_data_parameter.direction = DMA_PERIPH_TO_MEMORY;
    i2c2_rx_dma_single_data_parameter.number = 0;
    i2c2_rx_dma_single_data_parameter.priority = DMA_PRIORITY_MEDIUM;
    dma_single_data_mode_init(DMA0, DMA_CH2, &i2c2_rx_dma_single_data_parameter);

    dma_circulation_disable(DMA0, DMA_CH2);
    dma_channel_subperipheral_select(DMA0, DMA_CH2, DMA_SUBPERI3);
    dma_switch_buffer_mode_enable(DMA0, DMA_CH2, DISABLE);

    nvic_irq_enable(I2C2_EV_IRQn, 7, 0);
    nvic_irq_enable(I2C2_ER_IRQn, 7, 0);

    /* user code [i2c2_init local 1] begin */

    /* user code [i2c2_init local 1] end */
}

/*!
    \brief      I2C2 deinitialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_i2c2_deinit(void)
{
    /* user code [i2c2_deinit local 0] begin */

    /* user code [i2c2_deinit local 0] end */
    i2c_deinit(I2C2);

    rcu_periph_clock_disable(RCU_I2C2);

    dma_deinit(DMA0, DMA_CH2);

    /* user code [i2c2_deinit local 1] begin */

    /* user code [i2c2_deinit local 1] end */
}

/*!
    \brief      SPI0 initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_spi0_init(void)
{
    /* user code [spi0_init local 0] begin */

    /* user code [spi0_init local 0] end */

    dma_single_data_parameter_struct spi0_tx_dma_single_data_parameter;

    dma_single_data_parameter_struct spi0_rx_dma_single_data_parameter;

    spi_parameter_struct spi0_parameter;

    rcu_periph_clock_enable(RCU_SPI0);

    gpio_af_set(GPIOB, GPIO_AF_5, GPIO_PIN_3);
    gpio_mode_set(GPIOB, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_3);
    gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_3);

    gpio_af_set(GPIOB, GPIO_AF_5, GPIO_PIN_5);
    gpio_mode_set(GPIOB, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_5);
    gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_5);

    gpio_af_set(GPIOB, GPIO_AF_5, GPIO_PIN_4);
    gpio_mode_set(GPIOB, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_4);
    gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_4);

    spi_struct_para_init(&spi0_parameter);

    spi0_parameter.device_mode = SPI_MASTER;
    spi0_parameter.trans_mode = SPI_TRANSMODE_FULLDUPLEX;
    spi0_parameter.nss = SPI_NSS_SOFT;
    spi0_parameter.endian = SPI_ENDIAN_MSB;
    spi0_parameter.clock_polarity_phase = SPI_CK_PL_HIGH_PH_2EDGE;
    spi0_parameter.frame_size = SPI_FRAMESIZE_8BIT;
    spi0_parameter.prescale = SPI_PSC_64;
    spi_init(SPI0, &spi0_parameter);

    dma_single_data_para_struct_init(&spi0_tx_dma_single_data_parameter);

    dma_single_data_para_struct_init(&spi0_rx_dma_single_data_parameter);

    spi0_tx_dma_single_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    spi0_tx_dma_single_data_parameter.memory0_addr = 0x00000000;
    spi0_tx_dma_single_data_parameter.periph_addr = 0x4001300C;
    spi0_tx_dma_single_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    spi0_tx_dma_single_data_parameter.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    spi0_tx_dma_single_data_parameter.direction = DMA_MEMORY_TO_PERIPH;
    spi0_tx_dma_single_data_parameter.number = 0;
    spi0_tx_dma_single_data_parameter.priority = DMA_PRIORITY_MEDIUM;
    dma_single_data_mode_init(DMA1, DMA_CH3, &spi0_tx_dma_single_data_parameter);

    dma_circulation_disable(DMA1, DMA_CH3);
    dma_channel_subperipheral_select(DMA1, DMA_CH3, DMA_SUBPERI3);
    dma_switch_buffer_mode_enable(DMA1, DMA_CH3, DISABLE);

    spi0_rx_dma_single_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    spi0_rx_dma_single_data_parameter.memory0_addr = 0x00000000;
    spi0_rx_dma_single_data_parameter.periph_addr = 0x4001300C;
    spi0_rx_dma_single_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    spi0_rx_dma_single_data_parameter.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    spi0_rx_dma_single_data_parameter.direction = DMA_PERIPH_TO_MEMORY;
    spi0_rx_dma_single_data_parameter.number = 0;
    spi0_rx_dma_single_data_parameter.priority = DMA_PRIORITY_MEDIUM;
    dma_single_data_mode_init(DMA1, DMA_CH0, &spi0_rx_dma_single_data_parameter);

    dma_circulation_disable(DMA1, DMA_CH0);
    dma_channel_subperipheral_select(DMA1, DMA_CH0, DMA_SUBPERI3);
    dma_switch_buffer_mode_enable(DMA1, DMA_CH0, DISABLE);

    nvic_irq_enable(SPI0_IRQn, 6, 0);

    /* user code [spi0_init local 1] begin */
    spi_nss_internal_high(SPI0);
    spi_enable(SPI0);
    /* user code [spi0_init local 1] end */
}

/*!
    \brief      SPI0 deinitialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_spi0_deinit(void)
{
    /* user code [spi0_deinit local 0] begin */

    /* user code [spi0_deinit local 0] end */
    spi_i2s_deinit(SPI0);

    rcu_periph_clock_disable(RCU_SPI0);

    dma_deinit(DMA1, DMA_CH3);

    dma_deinit(DMA1, DMA_CH0);

    /* user code [spi0_deinit local 1] begin */

    /* user code [spi0_deinit local 1] end */
}

/*!
    \brief      SPI1 initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_spi1_init(void)
{
    /* user code [spi1_init local 0] begin */

    /* user code [spi1_init local 0] end */

    dma_single_data_parameter_struct spi1_rx_dma_single_data_parameter;

    dma_single_data_parameter_struct spi1_tx_dma_single_data_parameter;

    spi_parameter_struct spi1_parameter;

    rcu_periph_clock_enable(RCU_SPI1);

    gpio_af_set(MCU_SPI2_MISO_B14_GPIO_PORT, GPIO_AF_5, MCU_SPI2_MISO_B14_PIN);
    gpio_mode_set(MCU_SPI2_MISO_B14_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, MCU_SPI2_MISO_B14_PIN);
    gpio_output_options_set(MCU_SPI2_MISO_B14_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_SPI2_MISO_B14_PIN);

    gpio_af_set(MCU_SPI2_MOSI_B15_GPIO_PORT, GPIO_AF_5, MCU_SPI2_MOSI_B15_PIN);
    gpio_mode_set(MCU_SPI2_MOSI_B15_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, MCU_SPI2_MOSI_B15_PIN);
    gpio_output_options_set(MCU_SPI2_MOSI_B15_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_SPI2_MOSI_B15_PIN);

    gpio_af_set(MCU_SPI2_SCLK_B10_GPIO_PORT, GPIO_AF_5, MCU_SPI2_SCLK_B10_PIN);
    gpio_mode_set(MCU_SPI2_SCLK_B10_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, MCU_SPI2_SCLK_B10_PIN);
    gpio_output_options_set(MCU_SPI2_SCLK_B10_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_SPI2_SCLK_B10_PIN);

    spi_struct_para_init(&spi1_parameter);

    spi1_parameter.device_mode = SPI_MASTER;
    spi1_parameter.trans_mode = SPI_TRANSMODE_FULLDUPLEX;
    spi1_parameter.nss = SPI_NSS_SOFT;
    spi1_parameter.endian = SPI_ENDIAN_MSB;
    spi1_parameter.clock_polarity_phase = SPI_CK_PL_HIGH_PH_2EDGE;
    spi1_parameter.frame_size = SPI_FRAMESIZE_8BIT;
    spi1_parameter.prescale = SPI_PSC_64;
    spi_init(SPI1, &spi1_parameter);

    dma_single_data_para_struct_init(&spi1_rx_dma_single_data_parameter);

    dma_single_data_para_struct_init(&spi1_tx_dma_single_data_parameter);

    spi1_rx_dma_single_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    spi1_rx_dma_single_data_parameter.memory0_addr = 0x00000000;
    spi1_rx_dma_single_data_parameter.periph_addr = 0x4000380C;
    spi1_rx_dma_single_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    spi1_rx_dma_single_data_parameter.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    spi1_rx_dma_single_data_parameter.direction = DMA_PERIPH_TO_MEMORY;
    spi1_rx_dma_single_data_parameter.number = 0;
    spi1_rx_dma_single_data_parameter.priority = DMA_PRIORITY_MEDIUM;
    dma_single_data_mode_init(DMA0, DMA_CH3, &spi1_rx_dma_single_data_parameter);

    dma_circulation_disable(DMA0, DMA_CH3);
    dma_channel_subperipheral_select(DMA0, DMA_CH3, DMA_SUBPERI0);
    dma_switch_buffer_mode_enable(DMA0, DMA_CH3, DISABLE);

    spi1_tx_dma_single_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    spi1_tx_dma_single_data_parameter.memory0_addr = 0x00000000;
    spi1_tx_dma_single_data_parameter.periph_addr = 0x4000380C;
    spi1_tx_dma_single_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    spi1_tx_dma_single_data_parameter.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    spi1_tx_dma_single_data_parameter.direction = DMA_MEMORY_TO_PERIPH;
    spi1_tx_dma_single_data_parameter.number = 0;
    spi1_tx_dma_single_data_parameter.priority = DMA_PRIORITY_MEDIUM;
    dma_single_data_mode_init(DMA0, DMA_CH4, &spi1_tx_dma_single_data_parameter);

    dma_circulation_disable(DMA0, DMA_CH4);
    dma_channel_subperipheral_select(DMA0, DMA_CH4, DMA_SUBPERI0);
    dma_switch_buffer_mode_enable(DMA0, DMA_CH4, DISABLE);

    nvic_irq_enable(SPI1_IRQn, 6, 0);

    /* user code [spi1_init local 1] begin */
    spi_nss_internal_high(SPI1);
    spi_enable(SPI1);
    /* user code [spi1_init local 1] end */
}

/*!
    \brief      SPI1 deinitialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_spi1_deinit(void)
{
    /* user code [spi1_deinit local 0] begin */

    /* user code [spi1_deinit local 0] end */
    spi_i2s_deinit(SPI1);

    rcu_periph_clock_disable(RCU_SPI1);

    dma_deinit(DMA0, DMA_CH3);

    dma_deinit(DMA0, DMA_CH4);

    /* user code [spi1_deinit local 1] begin */

    /* user code [spi1_deinit local 1] end */
}

/*!
    \brief      SPI2 initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_spi2_init(void)
{
    /* user code [spi2_init local 0] begin */

    /* user code [spi2_init local 0] end */

    dma_single_data_parameter_struct spi2_rx_dma_single_data_parameter;

    dma_single_data_parameter_struct spi2_tx_dma_single_data_parameter;

    spi_parameter_struct spi2_parameter;

    rcu_periph_clock_enable(RCU_SPI2);

    gpio_af_set(MCU_HV_SPI_MOSI_C12_GPIO_PORT, GPIO_AF_6, MCU_HV_SPI_MOSI_C12_PIN);
    gpio_mode_set(MCU_HV_SPI_MOSI_C12_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, MCU_HV_SPI_MOSI_C12_PIN);
    gpio_output_options_set(MCU_HV_SPI_MOSI_C12_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_HV_SPI_MOSI_C12_PIN);

    gpio_af_set(MCU_HV_SPI_MISO_C11_GPIO_PORT, GPIO_AF_6, MCU_HV_SPI_MISO_C11_PIN);
    gpio_mode_set(MCU_HV_SPI_MISO_C11_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, MCU_HV_SPI_MISO_C11_PIN);
    gpio_output_options_set(MCU_HV_SPI_MISO_C11_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_HV_SPI_MISO_C11_PIN);

    gpio_af_set(MCU_HV_SPI_SCLK_C10_GPIO_PORT, GPIO_AF_6, MCU_HV_SPI_SCLK_C10_PIN);
    gpio_mode_set(MCU_HV_SPI_SCLK_C10_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, MCU_HV_SPI_SCLK_C10_PIN);
    gpio_output_options_set(MCU_HV_SPI_SCLK_C10_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_HV_SPI_SCLK_C10_PIN);

    spi_struct_para_init(&spi2_parameter);

    spi2_parameter.device_mode = SPI_MASTER;
    spi2_parameter.trans_mode = SPI_TRANSMODE_FULLDUPLEX;
    spi2_parameter.nss = SPI_NSS_SOFT;
    spi2_parameter.endian = SPI_ENDIAN_MSB;
    spi2_parameter.clock_polarity_phase = SPI_CK_PL_LOW_PH_2EDGE;
    spi2_parameter.frame_size = SPI_FRAMESIZE_8BIT;
    spi2_parameter.prescale = SPI_PSC_256;
    spi_init(SPI2, &spi2_parameter);

    dma_single_data_para_struct_init(&spi2_rx_dma_single_data_parameter);

    dma_single_data_para_struct_init(&spi2_tx_dma_single_data_parameter);

    spi2_rx_dma_single_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    spi2_rx_dma_single_data_parameter.memory0_addr = 0x00000000;
    spi2_rx_dma_single_data_parameter.periph_addr = 0x40003C0C;
    spi2_rx_dma_single_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    spi2_rx_dma_single_data_parameter.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    spi2_rx_dma_single_data_parameter.direction = DMA_PERIPH_TO_MEMORY;
    spi2_rx_dma_single_data_parameter.number = 0;
    spi2_rx_dma_single_data_parameter.priority = DMA_PRIORITY_MEDIUM;
    dma_single_data_mode_init(DMA0, DMA_CH0, &spi2_rx_dma_single_data_parameter);

    dma_circulation_disable(DMA0, DMA_CH0);
    dma_channel_subperipheral_select(DMA0, DMA_CH0, DMA_SUBPERI0);
    dma_switch_buffer_mode_enable(DMA0, DMA_CH0, DISABLE);

    spi2_tx_dma_single_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    spi2_tx_dma_single_data_parameter.memory0_addr = 0x00000000;
    spi2_tx_dma_single_data_parameter.periph_addr = 0x40003C0C;
    spi2_tx_dma_single_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    spi2_tx_dma_single_data_parameter.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    spi2_tx_dma_single_data_parameter.direction = DMA_MEMORY_TO_PERIPH;
    spi2_tx_dma_single_data_parameter.number = 0;
    spi2_tx_dma_single_data_parameter.priority = DMA_PRIORITY_MEDIUM;
    dma_single_data_mode_init(DMA0, DMA_CH7, &spi2_tx_dma_single_data_parameter);

    dma_circulation_disable(DMA0, DMA_CH7);
    dma_channel_subperipheral_select(DMA0, DMA_CH7, DMA_SUBPERI0);
    dma_switch_buffer_mode_enable(DMA0, DMA_CH7, DISABLE);

    nvic_irq_enable(SPI2_IRQn, 6, 0);

    /* user code [spi2_init local 1] begin */
    spi_nss_internal_high(SPI2);
    spi_enable(SPI2);
    /* user code [spi2_init local 1] end */
}

/*!
    \brief      SPI2 deinitialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_spi2_deinit(void)
{
    /* user code [spi2_deinit local 0] begin */

    /* user code [spi2_deinit local 0] end */
    spi_i2s_deinit(SPI2);

    rcu_periph_clock_disable(RCU_SPI2);

    dma_deinit(DMA0, DMA_CH0);

    dma_deinit(DMA0, DMA_CH7);

    /* user code [spi2_deinit local 1] begin */

    /* user code [spi2_deinit local 1] end */
}

/*!
    \brief      TIMER0 initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_timer0_init(void)
{
    /* user code [timer0_init local 0] begin */

    /* user code [timer0_init local 0] end */

    timer_parameter_struct timer0_parameter;
    timer_break_parameter_struct timer0_break_parameter;

    rcu_periph_clock_enable(RCU_TIMER0);

    timer_struct_para_init(&timer0_parameter);
    timer_break_struct_para_init(&timer0_break_parameter);

    timer_auto_reload_shadow_disable(TIMER0);
    timer_master_slave_mode_config(TIMER0, TIMER_MASTER_SLAVE_MODE_DISABLE);
    timer_master_output_trigger_source_select(TIMER0, TIMER_TRI_OUT_SRC_RESET);

    timer0_parameter.prescaler = 9999;
    timer0_parameter.alignedmode = TIMER_COUNTER_EDGE;
    timer0_parameter.counterdirection = TIMER_COUNTER_UP;
    timer0_parameter.clockdivision = TIMER_CKDIV_DIV1;
    timer0_parameter.period = 65535;
    timer0_parameter.repetitioncounter = 0;
    timer_init(TIMER0, &timer0_parameter);

    timer_channel_output_mode_config(TIMER0, TIMER_CH_0, TIMER_OC_MODE_TIMING);
    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_0, 0);
    timer_channel_output_shadow_config(TIMER0, TIMER_CH_0, TIMER_OC_SHADOW_DISABLE);
    timer_channel_output_clear_config(TIMER0, TIMER_CH_0, TIMER_OC_CLEAR_DISABLE);
    timer_channel_output_fast_config(TIMER0, TIMER_CH_0, TIMER_OC_FAST_DISABLE);
    timer_channel_output_mode_config(TIMER0, TIMER_CH_1, TIMER_OC_MODE_TIMING);
    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_1, 0);
    timer_channel_output_shadow_config(TIMER0, TIMER_CH_1, TIMER_OC_SHADOW_DISABLE);
    timer_channel_output_clear_config(TIMER0, TIMER_CH_1, TIMER_OC_CLEAR_DISABLE);
    timer_channel_output_fast_config(TIMER0, TIMER_CH_1, TIMER_OC_FAST_DISABLE);
    timer_channel_output_mode_config(TIMER0, TIMER_CH_2, TIMER_OC_MODE_TIMING);
    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_2, 0);
    timer_channel_output_shadow_config(TIMER0, TIMER_CH_2, TIMER_OC_SHADOW_DISABLE);
    timer_channel_output_clear_config(TIMER0, TIMER_CH_2, TIMER_OC_CLEAR_DISABLE);
    timer_channel_output_fast_config(TIMER0, TIMER_CH_2, TIMER_OC_FAST_DISABLE);
    timer_channel_output_mode_config(TIMER0, TIMER_CH_3, TIMER_OC_MODE_TIMING);
    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_3, 0);
    timer_channel_output_shadow_config(TIMER0, TIMER_CH_3, TIMER_OC_SHADOW_DISABLE);
    timer_channel_output_clear_config(TIMER0, TIMER_CH_3, TIMER_OC_CLEAR_DISABLE);
    timer_channel_output_fast_config(TIMER0, TIMER_CH_3, TIMER_OC_FAST_DISABLE);

    timer0_break_parameter.runoffstate = TIMER_ROS_STATE_DISABLE;
    timer0_break_parameter.ideloffstate = TIMER_IOS_STATE_DISABLE;
    timer0_break_parameter.deadtime = 0;
    timer0_break_parameter.outputautostate = TIMER_OUTAUTO_DISABLE;
    timer0_break_parameter.protectmode = TIMER_CCHP_PROT_OFF;
    timer0_break_parameter.breakstate = TIMER_BREAK_DISABLE;
    timer0_break_parameter.breakpolarity = TIMER_BREAK_POLARITY_LOW;
    timer_break_config(TIMER0, &timer0_break_parameter);

    timer_internal_clock_config(TIMER0);
    timer_automatic_output_disable(TIMER0);
    timer_channel_composite_pwm_disable(TIMER0, TIMER_CH_0);
    timer_channel_composite_pwm_disable(TIMER0, TIMER_CH_1);
    timer_channel_composite_pwm_disable(TIMER0, TIMER_CH_2);
    timer_channel_composite_pwm_disable(TIMER0, TIMER_CH_3);

    nvic_irq_enable(TIMER0_UP_TIMER9_IRQn, 6, 0);

    /* user code [timer0_init local 1] begin */

    /* user code [timer0_init local 1] end */
}

/*!
    \brief      TIMER0 deinitialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_timer0_deinit(void)
{
    /* user code [timer0_deinit local 0] begin */

    /* user code [timer0_deinit local 0] end */
    timer_deinit(TIMER0);

    rcu_periph_clock_disable(RCU_TIMER0);

    /* user code [timer0_deinit local 1] begin */

    /* user code [timer0_deinit local 1] end */
}

/*!
    \brief      TIMER1 initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_timer1_init(void)
{
    /* user code [timer1_init local 0] begin */

    /* user code [timer1_init local 0] end */

    timer_parameter_struct timer1_parameter;

    rcu_periph_clock_enable(RCU_TIMER1);

    timer_struct_para_init(&timer1_parameter);

    timer_auto_reload_shadow_disable(TIMER1);
    timer_master_slave_mode_config(TIMER1, TIMER_MASTER_SLAVE_MODE_DISABLE);
    timer_master_output_trigger_source_select(TIMER1, TIMER_TRI_OUT_SRC_RESET);

    timer1_parameter.prescaler = 99;
    timer1_parameter.alignedmode = TIMER_COUNTER_EDGE;
    timer1_parameter.counterdirection = TIMER_COUNTER_UP;
    timer1_parameter.clockdivision = TIMER_CKDIV_DIV1;
    timer1_parameter.period = 0x000003E7;
    timer_init(TIMER1, &timer1_parameter);

    timer_channel_output_mode_config(TIMER1, TIMER_CH_0, TIMER_OC_MODE_TIMING);
    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_0, 0x00000000);
    timer_channel_output_shadow_config(TIMER1, TIMER_CH_0, TIMER_OC_SHADOW_DISABLE);
    timer_channel_output_clear_config(TIMER1, TIMER_CH_0, TIMER_OC_CLEAR_DISABLE);
    timer_channel_output_fast_config(TIMER1, TIMER_CH_0, TIMER_OC_FAST_DISABLE);
    timer_channel_output_mode_config(TIMER1, TIMER_CH_1, TIMER_OC_MODE_TIMING);
    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_1, 0x00000000);
    timer_channel_output_shadow_config(TIMER1, TIMER_CH_1, TIMER_OC_SHADOW_DISABLE);
    timer_channel_output_clear_config(TIMER1, TIMER_CH_1, TIMER_OC_CLEAR_DISABLE);
    timer_channel_output_fast_config(TIMER1, TIMER_CH_1, TIMER_OC_FAST_DISABLE);
    timer_channel_output_mode_config(TIMER1, TIMER_CH_2, TIMER_OC_MODE_TIMING);
    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_2, 0x00000000);
    timer_channel_output_shadow_config(TIMER1, TIMER_CH_2, TIMER_OC_SHADOW_DISABLE);
    timer_channel_output_clear_config(TIMER1, TIMER_CH_2, TIMER_OC_CLEAR_DISABLE);
    timer_channel_output_fast_config(TIMER1, TIMER_CH_2, TIMER_OC_FAST_DISABLE);
    timer_channel_output_mode_config(TIMER1, TIMER_CH_3, TIMER_OC_MODE_TIMING);
    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_3, 0x00000000);
    timer_channel_output_shadow_config(TIMER1, TIMER_CH_3, TIMER_OC_SHADOW_DISABLE);
    timer_channel_output_clear_config(TIMER1, TIMER_CH_3, TIMER_OC_CLEAR_DISABLE);
    timer_channel_output_fast_config(TIMER1, TIMER_CH_3, TIMER_OC_FAST_DISABLE);
    timer_internal_clock_config(TIMER1);
    timer_channel_remap_config(TIMER1, TIMER1_ITI1_RMP_TIMER7_TRGO);

    nvic_irq_enable(TIMER1_IRQn, 4, 0);

    /* user code [timer1_init local 1] begin */

    bsp_timebase_start();

    /* user code [timer1_init local 1] end */
}

/*!
    \brief      TIMER1 deinitialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_timer1_deinit(void)
{
    /* user code [timer1_deinit local 0] begin */

    /* user code [timer1_deinit local 0] end */
    timer_deinit(TIMER1);

    rcu_periph_clock_disable(RCU_TIMER1);

    /* user code [timer1_deinit local 1] begin */

    /* user code [timer1_deinit local 1] end */
}

/*!
    \brief      TIMER6 initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_timer6_init(void)
{
    /* user code [timer6_init local 0] begin */

    /* user code [timer6_init local 0] end */

    timer_parameter_struct timer6_parameter;

    rcu_periph_clock_enable(RCU_TIMER6);

    timer_struct_para_init(&timer6_parameter);

    timer_auto_reload_shadow_disable(TIMER6);

    timer6_parameter.prescaler = 4999;
    timer6_parameter.alignedmode = TIMER_COUNTER_EDGE;
    timer6_parameter.counterdirection = TIMER_COUNTER_UP;
    timer6_parameter.clockdivision = TIMER_CKDIV_DIV1;
    timer6_parameter.period = 65535;
    timer_init(TIMER6, &timer6_parameter);

    timer_master_output_trigger_source_select(TIMER6, TIMER_TRI_OUT_SRC_RESET);
    timer_single_pulse_mode_config(TIMER6, TIMER_SP_MODE_SINGLE);

    nvic_irq_enable(TIMER6_IRQn, 6, 0);

    /* user code [timer6_init local 1] begin */

    bsp_modbus_timer_init();

    /* user code [timer6_init local 1] end */
}

/*!
    \brief      TIMER6 deinitialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_timer6_deinit(void)
{
    /* user code [timer6_deinit local 0] begin */

    /* user code [timer6_deinit local 0] end */
    timer_deinit(TIMER6);

    rcu_periph_clock_disable(RCU_TIMER6);

    /* user code [timer6_deinit local 1] begin */

    /* user code [timer6_deinit local 1] end */
}

/*!
    \brief      USART0 initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_usart0_init(void)
{
    /* user code [usart0_init local 0] begin */

    /* user code [usart0_init local 0] end */

    dma_single_data_parameter_struct usart0_tx_dma_single_data_parameter;

    dma_single_data_parameter_struct usart0_rx_dma_single_data_parameter;

    rcu_periph_clock_enable(RCU_USART0);

    gpio_af_set(MCU_AFE_RX_B7_GPIO_PORT, GPIO_AF_7, MCU_AFE_RX_B7_PIN);
    gpio_mode_set(MCU_AFE_RX_B7_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, MCU_AFE_RX_B7_PIN);
    gpio_output_options_set(MCU_AFE_RX_B7_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_AFE_RX_B7_PIN);

    gpio_af_set(MCU_AFE_TX_B6_GPIO_PORT, GPIO_AF_7, MCU_AFE_TX_B6_PIN);
    gpio_mode_set(MCU_AFE_TX_B6_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, MCU_AFE_TX_B6_PIN);
    gpio_output_options_set(MCU_AFE_TX_B6_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_AFE_TX_B6_PIN);

    usart_baudrate_set(USART0, 115200);
    usart_word_length_set(USART0, USART_WL_8BIT);
    usart_parity_config(USART0, USART_PM_NONE);
    usart_stop_bit_set(USART0, USART_STB_1BIT);
    usart_receive_config(USART0, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART0, USART_TRANSMIT_ENABLE);
    usart_oversample_config(USART0, USART_OVSMOD_16);
    usart_sample_bit_config(USART0, USART_OSB_3BIT);
    usart_data_first_config(USART0, USART_MSBF_LSB);
    usart_invert_config(USART0, USART_TXPIN_DISABLE);
    usart_invert_config(USART0, USART_RXPIN_DISABLE);
    usart_invert_config(USART0, USART_DINV_DISABLE);
    usart_enable(USART0);

    dma_single_data_para_struct_init(&usart0_tx_dma_single_data_parameter);

    dma_single_data_para_struct_init(&usart0_rx_dma_single_data_parameter);

    usart0_tx_dma_single_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    usart0_tx_dma_single_data_parameter.memory0_addr = 0x00000000;
    usart0_tx_dma_single_data_parameter.periph_addr = 0x40011004;
    usart0_tx_dma_single_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    usart0_tx_dma_single_data_parameter.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    usart0_tx_dma_single_data_parameter.direction = DMA_MEMORY_TO_PERIPH;
    usart0_tx_dma_single_data_parameter.number = 0;
    usart0_tx_dma_single_data_parameter.priority = DMA_PRIORITY_MEDIUM;
    dma_single_data_mode_init(DMA1, DMA_CH7, &usart0_tx_dma_single_data_parameter);

    dma_circulation_disable(DMA1, DMA_CH7);
    dma_channel_subperipheral_select(DMA1, DMA_CH7, DMA_SUBPERI4);
    dma_switch_buffer_mode_enable(DMA1, DMA_CH7, DISABLE);

    usart0_rx_dma_single_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    usart0_rx_dma_single_data_parameter.memory0_addr = 0x00000000;
    usart0_rx_dma_single_data_parameter.periph_addr = 0x40011004;
    usart0_rx_dma_single_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    usart0_rx_dma_single_data_parameter.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    usart0_rx_dma_single_data_parameter.direction = DMA_PERIPH_TO_MEMORY;
    usart0_rx_dma_single_data_parameter.number = 0;
    usart0_rx_dma_single_data_parameter.priority = DMA_PRIORITY_MEDIUM;
    dma_single_data_mode_init(DMA1, DMA_CH5, &usart0_rx_dma_single_data_parameter);

    dma_circulation_disable(DMA1, DMA_CH5);
    dma_channel_subperipheral_select(DMA1, DMA_CH5, DMA_SUBPERI4);
    dma_switch_buffer_mode_enable(DMA1, DMA_CH5, DISABLE);

    nvic_irq_enable(USART0_IRQn, 6, 0);

    /* user code [usart0_init local 1] begin */

    /* user code [usart0_init local 1] end */
}

/*!
    \brief      USART0 deinitialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_usart0_deinit(void)
{
    /* user code [usart0_deinit local 0] begin */

    /* user code [usart0_deinit local 0] end */
    usart_deinit(USART0);

    rcu_periph_clock_disable(RCU_USART0);

    dma_deinit(DMA1, DMA_CH7);

    dma_deinit(DMA1, DMA_CH5);

    /* user code [usart0_deinit local 1] begin */

    /* user code [usart0_deinit local 1] end */
}

/*!
    \brief      USART1 initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_usart1_init(void)
{
    /* user code [usart1_init local 0] begin */

    /* user code [usart1_init local 0] end */

    rcu_periph_clock_enable(RCU_USART1);

    gpio_af_set(INTRS485_TX_D5_GPIO_PORT, GPIO_AF_7, INTRS485_TX_D5_PIN);
    gpio_mode_set(INTRS485_TX_D5_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, INTRS485_TX_D5_PIN);
    gpio_output_options_set(INTRS485_TX_D5_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, INTRS485_TX_D5_PIN);

    gpio_af_set(INTRS485_RX_D6_GPIO_PORT, GPIO_AF_7, INTRS485_RX_D6_PIN);
    gpio_mode_set(INTRS485_RX_D6_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, INTRS485_RX_D6_PIN);
    gpio_output_options_set(INTRS485_RX_D6_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, INTRS485_RX_D6_PIN);

    usart_baudrate_set(USART1, 115200);
    usart_word_length_set(USART1, USART_WL_8BIT);
    usart_parity_config(USART1, USART_PM_NONE);
    usart_stop_bit_set(USART1, USART_STB_1BIT);
    usart_receive_config(USART1, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART1, USART_TRANSMIT_ENABLE);
    usart_oversample_config(USART1, USART_OVSMOD_16);
    usart_sample_bit_config(USART1, USART_OSB_3BIT);
    usart_data_first_config(USART1, USART_MSBF_LSB);
    usart_invert_config(USART1, USART_TXPIN_DISABLE);
    usart_invert_config(USART1, USART_RXPIN_DISABLE);
    usart_invert_config(USART1, USART_DINV_DISABLE);
    usart_enable(USART1);

    nvic_irq_enable(USART1_IRQn, 6, 0);

    /* user code [usart1_init local 1] begin */

    /* user code [usart1_init local 1] end */
}

/*!
    \brief      USART1 deinitialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_usart1_deinit(void)
{
    /* user code [usart1_deinit local 0] begin */

    /* user code [usart1_deinit local 0] end */
    usart_deinit(USART1);

    rcu_periph_clock_disable(RCU_USART1);

    /* user code [usart1_deinit local 1] begin */

    /* user code [usart1_deinit local 1] end */
}

/*!
    \brief      USART5 initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_usart5_init(void)
{
    /* user code [usart5_init local 0] begin */

    /* user code [usart5_init local 0] end */

    dma_single_data_parameter_struct usart5_rx_dma_single_data_parameter;

    dma_single_data_parameter_struct usart5_tx_dma_single_data_parameter;

    rcu_periph_clock_enable(RCU_USART5);

    gpio_af_set(MCU_RS485_2TX_C6_GPIO_PORT, GPIO_AF_8, MCU_RS485_2TX_C6_PIN);
    gpio_mode_set(MCU_RS485_2TX_C6_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, MCU_RS485_2TX_C6_PIN);
    gpio_output_options_set(MCU_RS485_2TX_C6_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_RS485_2TX_C6_PIN);

    gpio_af_set(MCU_RS485_2RX_C7_GPIO_PORT, GPIO_AF_8, MCU_RS485_2RX_C7_PIN);
    gpio_mode_set(MCU_RS485_2RX_C7_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, MCU_RS485_2RX_C7_PIN);
    gpio_output_options_set(MCU_RS485_2RX_C7_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, MCU_RS485_2RX_C7_PIN);

    usart_baudrate_set(USART5, 115200);
    usart_word_length_set(USART5, USART_WL_8BIT);
    usart_parity_config(USART5, USART_PM_NONE);
    usart_stop_bit_set(USART5, USART_STB_1BIT);
    usart_receive_config(USART5, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART5, USART_TRANSMIT_ENABLE);
    usart_irda_lowpower_config(USART5, USART_IRLP_NORMAL);
    usart_guard_time_config(USART5, 0);
    usart_receiver_timeout_threshold_config(USART5, 0);
    usart_block_length_config(USART5, 0);
    usart_smartcard_autoretry_config(USART5, 0);
    usart_oversample_config(USART5, USART_OVSMOD_16);
    usart_sample_bit_config(USART5, USART_OSB_3BIT);
    usart_mute_mode_wakeup_config(USART5, USART_WM_IDLE);
    usart_address_config(USART5, 0);
    usart_lin_break_detection_length_config(USART5, USART_LBLEN_10B);
    usart_prescaler_config(USART5, 1);
    usart_prescaler_config(USART5, 1);
    usart_synchronous_clock_config(USART5, USART_CLEN_NONE, USART_CPH_1CK, USART_CPL_LOW);
    usart_data_first_config(USART5, USART_MSBF_LSB);
    usart_invert_config(USART5, USART_TXPIN_DISABLE);
    usart_invert_config(USART5, USART_RXPIN_DISABLE);
    usart_invert_config(USART5, USART_DINV_DISABLE);
    usart_enable(USART5);

    dma_single_data_para_struct_init(&usart5_rx_dma_single_data_parameter);

    dma_single_data_para_struct_init(&usart5_tx_dma_single_data_parameter);

    usart5_rx_dma_single_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    usart5_rx_dma_single_data_parameter.memory0_addr = 0x00000000;
    usart5_rx_dma_single_data_parameter.periph_addr = 0x40011404;
    usart5_rx_dma_single_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    usart5_rx_dma_single_data_parameter.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    usart5_rx_dma_single_data_parameter.direction = DMA_PERIPH_TO_MEMORY;
    usart5_rx_dma_single_data_parameter.number = 0;
    usart5_rx_dma_single_data_parameter.priority = DMA_PRIORITY_MEDIUM;
    dma_single_data_mode_init(DMA1, DMA_CH2, &usart5_rx_dma_single_data_parameter);

    dma_circulation_disable(DMA1, DMA_CH2);
    dma_channel_subperipheral_select(DMA1, DMA_CH2, DMA_SUBPERI5);
    dma_switch_buffer_mode_enable(DMA1, DMA_CH2, DISABLE);

    usart5_tx_dma_single_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    usart5_tx_dma_single_data_parameter.memory0_addr = 0x00000000;
    usart5_tx_dma_single_data_parameter.periph_addr = 0x40011404;
    usart5_tx_dma_single_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    usart5_tx_dma_single_data_parameter.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    usart5_tx_dma_single_data_parameter.direction = DMA_MEMORY_TO_PERIPH;
    usart5_tx_dma_single_data_parameter.number = 0;
    usart5_tx_dma_single_data_parameter.priority = DMA_PRIORITY_MEDIUM;
    dma_single_data_mode_init(DMA1, DMA_CH6, &usart5_tx_dma_single_data_parameter);

    dma_circulation_disable(DMA1, DMA_CH6);
    dma_channel_subperipheral_select(DMA1, DMA_CH6, DMA_SUBPERI5);
    dma_switch_buffer_mode_enable(DMA1, DMA_CH6, DISABLE);

    nvic_irq_enable(USART5_IRQn, 6, 0);

    /* user code [usart5_init local 1] begin */

    /* user code [usart5_init local 1] end */
}

/*!
    \brief      USART5 deinitialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_usart5_deinit(void)
{
    /* user code [usart5_deinit local 0] begin */

    /* user code [usart5_deinit local 0] end */
    usart_deinit(USART5);

    rcu_periph_clock_disable(RCU_USART5);

    dma_deinit(DMA1, DMA_CH2);

    dma_deinit(DMA1, DMA_CH6);

    /* user code [usart5_deinit local 1] begin */

    /* user code [usart5_deinit local 1] end */
}

/* user code [Public Functions Implementations] begin */

/* user code [Public Functions Implementations] end */

/* user code [Private Functions Implementations] begin */

/* user code [Private Functions Implementations] end */
