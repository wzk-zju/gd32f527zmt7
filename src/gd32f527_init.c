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

/* user code [External Includes] end */

/* Private Type Definitions */
/* user code [Private Type Definitions] begin */

/* user code [Private Type Definitions] end */

/* Private Macros */
/* user code [Private Macros] begin */

#define LAN8720_ID1_REG           2U
#define LAN8720_ID2_REG           3U
#define LAN8720_ID1               0x0007U
#define LAN8720_ID2               0xC0F0U
#define LAN8720_ID2_MODEL_MASK    0xFFF0U
#define LAN8720_PHYSCSR           31U
#define LAN8720_HCDSPEED_MASK     BITS(2, 4)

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

    /* user code [clock_init local 0] end */

    rcu_osci_on(RCU_HXTAL);
    while (rcu_osci_stab_wait(RCU_HXTAL) != SUCCESS);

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

    /* user code [clock_init local 1] begin */

    /* user code [clock_init local 1] end */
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

#if defined(BCU_DEBUG_DISABLE_EXTERNAL_WATCHDOG)
    /* STWD100 /EN is active low. Let the probe halt at breakpoints. */
    gpio_bit_set(MCU_WDT_EN_D9_GPIO_PORT, MCU_WDT_EN_D9_PIN);
#else
    gpio_bit_reset(MCU_WDT_EN_D9_GPIO_PORT, MCU_WDT_EN_D9_PIN);
#endif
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

    rcu_periph_clock_enable(RCU_ADC0);

    gpio_mode_set(PCB_ID2_A4_GPIO_PORT, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, PCB_ID2_A4_PIN);

    gpio_mode_set(PCB_ID1_A3_GPIO_PORT, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, PCB_ID1_A3_PIN);

    adc_sync_mode_config(ADC_SYNC_MODE_INDEPENDENT);
    adc_clock_config(ADC_ADCCK_PCLK2_DIV2);
    adc_data_alignment_config(ADC0, ADC_DATAALIGN_RIGHT);
    adc_resolution_config(ADC0, ADC_RESOLUTION_12B);
    adc_external_trigger_config(ADC0, ADC_ROUTINE_CHANNEL, EXTERNAL_TRIGGER_DISABLE);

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
    adc_external_trigger_config(ADC2, ADC_ROUTINE_CHANNEL, EXTERNAL_TRIGGER_DISABLE);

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
    can0_parameter.prescaler = 9;
    can0_parameter.resync_jump_width = CAN_BT_SJW_1TQ;
    can0_parameter.time_segment_1 = CAN_BT_BS1_3TQ;
    can0_parameter.time_segment_2 = CAN_BT_BS2_2TQ;
    can_init(CAN0, &can0_parameter);

    can1_filter_start_bank(14);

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
    can1_parameter.prescaler = 9;
    can1_parameter.resync_jump_width = CAN_BT_SJW_1TQ;
    can1_parameter.time_segment_1 = CAN_BT_BS1_3TQ;
    can1_parameter.time_segment_2 = CAN_BT_BS2_2TQ;
    can_init(CAN1, &can1_parameter);

    can1_filter_start_bank(14);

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

/* FreeRTOS starts the interrupting SysTick after board initialization. */
static void enet_startup_delay_us(uint32_t us)
{
    SysTick->LOAD = (SystemCoreClock / 1000000U) * us - 1U;
    SysTick->VAL = 0U;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
    while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0U) {}
    SysTick->CTRL = 0U;
}

/* PHYAD0 is strapped on the module. 0xFFFF means neither address matched. */
uint16_t g_enet_phy_addr = UINT16_MAX;

static ErrStatus lan8720_find(void)
{
    uint16_t id1, id2;

    g_enet_phy_addr = UINT16_MAX;
    for (uint16_t addr = 0U; addr <= 1U; ++addr) {
        if (enet_phy_write_read(ENET_PHY_READ, addr, LAN8720_ID1_REG, &id1) == SUCCESS &&
                enet_phy_write_read(ENET_PHY_READ, addr, LAN8720_ID2_REG, &id2) == SUCCESS &&
                id1 == LAN8720_ID1 && (id2 & LAN8720_ID2_MODEL_MASK) == LAN8720_ID2) {
            g_enet_phy_addr = addr;
            return SUCCESS;
        }
    }
    return ERROR;
}

ErrStatus msd_enet_link_mode_get(enet_mediamode_enum *mode)
{
    uint16_t status;
    const uint16_t link_ready = PHY_LINKED_STATUS | PHY_AUTONEGO_COMPLETE;

    /* BSR link is latch-low. Read twice to obtain its live state. */
    if (enet_phy_write_read(ENET_PHY_READ, g_enet_phy_addr, PHY_REG_BSR, &status) != SUCCESS ||
            enet_phy_write_read(ENET_PHY_READ, g_enet_phy_addr, PHY_REG_BSR, &status) != SUCCESS ||
            status == UINT16_MAX || (status & link_ready) != link_ready ||
            enet_phy_write_read(ENET_PHY_READ, g_enet_phy_addr, LAN8720_PHYSCSR, &status) != SUCCESS) {
        return ERROR;
    }

    switch ((status & LAN8720_HCDSPEED_MASK) >> 2U) {
    case 0x1U:
        *mode = ENET_10M_HALFDUPLEX;
        break;
    case 0x5U:
        *mode = ENET_10M_FULLDUPLEX;
        break;
    case 0x2U:
        *mode = ENET_100M_HALFDUPLEX;
        break;
    case 0x6U:
        *mode = ENET_100M_FULLDUPLEX;
        break;
    default:
        return ERROR;
    }
    return SUCCESS;
}

msd_enet_status_t msd_enet_init(void)
{
    /* user code [enet_init local 0] begin */

    /* user code [enet_init local 0] end */

    rcu_periph_clock_enable(RCU_ENET);
    rcu_periph_clock_enable(RCU_ENETTX);
    rcu_periph_clock_enable(RCU_ENETRX);

    gpio_af_set(GPIOA, GPIO_AF_11, GPIO_PIN_2);
    gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_PULLUP, GPIO_PIN_2);
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_MAX, GPIO_PIN_2);

    gpio_af_set(GPIOC, GPIO_AF_11, GPIO_PIN_1);
    gpio_mode_set(GPIOC, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_1);
    gpio_output_options_set(GPIOC, GPIO_OTYPE_PP, GPIO_OSPEED_MAX, GPIO_PIN_1);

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

    gpio_af_set(GPIOG, GPIO_AF_11, GPIO_PIN_14);
    gpio_mode_set(GPIOG, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_14);
    gpio_output_options_set(GPIOG, GPIO_OTYPE_PP, GPIO_OSPEED_MAX, GPIO_PIN_14);

    syscfg_enet_phy_interface_config(SYSCFG_ENET_PHY_RMII);

    /* If the plug-in routes nRST to PB0, meet the LAN8720 power-on reset delay. */
    gpio_bit_reset(MCU_RMII_RESET_B0_GPIO_PORT, MCU_RMII_RESET_B0_PIN);
    enet_startup_delay_us(30000U);
    gpio_bit_set(MCU_RMII_RESET_B0_GPIO_PORT, MCU_RMII_RESET_B0_PIN);
    enet_startup_delay_us(20000U);

    enet_deinit();
    if (enet_software_reset() != SUCCESS) {
        return MSD_ENET_DMA_RESET_FAILED;
    }

    if (enet_mdc_config() != SUCCESS) {
        return MSD_ENET_PHY_CONFIG_FAILED;
    }
    if (lan8720_find() != SUCCESS) {
        return MSD_ENET_PHY_ID_FAILED;
    }

    uint16_t control = PHY_AUTONEGOTIATION | PHY_RESTART_AUTONEGOTIATION;
    if (enet_phy_write_read(ENET_PHY_WRITE, g_enet_phy_addr, PHY_REG_BCR, &control) != SUCCESS ||
            enet_phy_write_read(ENET_PHY_READ, g_enet_phy_addr, PHY_REG_BCR, &control) != SUCCESS ||
            control == UINT16_MAX || (control & PHY_AUTONEGOTIATION) == 0U) {
        return MSD_ENET_PHY_CONFIG_FAILED;
    }

    /* Program DMA defaults. The negotiated MAC mode is applied when link goes up. */
    enet_mac_init(ENET_10M_HALFDUPLEX, ENET_NO_AUTOCHECKSUM, ENET_BROADCAST_FRAMES_PASS);

    /* user code [enet_init local 1] begin */

    /* user code [enet_init local 1] end */
    return MSD_ENET_MAC_READY;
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

    NVIC_DisableIRQ(ENET_IRQn);
    NVIC_ClearPendingIRQ(ENET_IRQn);
    rcu_periph_clock_disable(RCU_ENET);
    rcu_periph_clock_disable(RCU_ENETTX);
    rcu_periph_clock_disable(RCU_ENETRX);

    /* user code [enet_deinit local 1] begin */

    /* user code [enet_deinit local 1] end */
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
    \brief      SPI0 initialization function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void msd_spi0_init(void)
{
    /* user code [spi0_init local 0] begin */

    /* user code [spi0_init local 0] end */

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
    spi0_parameter.clock_polarity_phase = SPI_CK_PL_LOW_PH_1EDGE;
    spi0_parameter.frame_size = SPI_FRAMESIZE_8BIT;
    spi0_parameter.prescale = SPI_PSC_2;
    spi_init(SPI0, &spi0_parameter);

    /* user code [spi0_init local 1] begin */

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
    spi1_parameter.clock_polarity_phase = SPI_CK_PL_LOW_PH_1EDGE;
    spi1_parameter.frame_size = SPI_FRAMESIZE_8BIT;
    spi1_parameter.prescale = SPI_PSC_2;
    spi_init(SPI1, &spi1_parameter);

    /* user code [spi1_init local 1] begin */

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
    spi2_parameter.clock_polarity_phase = SPI_CK_PL_LOW_PH_1EDGE;
    spi2_parameter.frame_size = SPI_FRAMESIZE_8BIT;
    spi2_parameter.prescale = SPI_PSC_2;
    spi_init(SPI2, &spi2_parameter);

    /* user code [spi2_init local 1] begin */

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

    /* user code [spi2_deinit local 1] begin */

    /* user code [spi2_deinit local 1] end */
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

/* user code [Public Functions Implementations] begin */

/* user code [Public Functions Implementations] end */

/* user code [Private Functions Implementations] begin */

/* user code [Private Functions Implementations] end */
