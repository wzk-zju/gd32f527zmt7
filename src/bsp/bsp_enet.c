/*!
    \file    bsp_enet.c
    \brief   ENET driver

    \version 2026-01-31, V1.4.0, firmware for GD32F527
*/

/*
    Copyright (c) 2026, GigaDevice Semiconductor Inc.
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

#include "bsp_enet.h"
#include "gd32f527_init.h"

#define LAN8720_ID1_REG           2U
#define LAN8720_ID2_REG           3U
#define LAN8720_ID1               0x0007U
#define LAN8720_ID2               0xC0F0U
#define LAN8720_ID2_MODEL_MASK    0xFFF0U
#define LAN8720_PHYSCSR           31U
#define LAN8720_HCDSPEED_MASK     BITS(2, 4)

volatile bsp_enet_status_t g_enet_status;

static ErrStatus bsp_enet_mdc_config(void)
{
    uint32_t ahbclk;
    uint32_t reg;

    /* clear the previous MDC clock */
    reg = ENET_MAC_PHY_CTL;
    reg &= ~ENET_MAC_PHY_CTL_CLR;

    /* get the HCLK frequency */
    ahbclk = rcu_clock_freq_get(CK_AHB);

    /* configure MDC clock according to HCLK frequency range */
    if(ENET_RANGE(ahbclk, 20000000U, 35000000U)) {
        reg |= ENET_MDC_HCLK_DIV16;
    } else if(ENET_RANGE(ahbclk, 35000000U, 60000000U)) {
        reg |= ENET_MDC_HCLK_DIV26;
    } else if(ENET_RANGE(ahbclk, 60000000U, 100000000U)) {
        reg |= ENET_MDC_HCLK_DIV42;
    } else if(ENET_RANGE(ahbclk, 100000000U, 150000000U)) {
        reg |= ENET_MDC_HCLK_DIV62;
    } else if((ENET_RANGE(ahbclk, 150000000U, 200000000U)) || (200000000U == ahbclk)) {
        reg |= ENET_MDC_HCLK_DIV102;
    } else {
        return ERROR;
    }
    ENET_MAC_PHY_CTL = reg;
    return SUCCESS;
}

/* Apply the MAC/DMA defaults used by this board before the PHY link comes up. */
static void bsp_enet_mac_config(void)
{
    uint32_t reg_value = 0U;

    /* MAC */
    /* configure ENET_MAC_CFG register */
    reg_value = ENET_MAC_CFG;
    reg_value &= MAC_CFG_MASK;
    reg_value |= ENET_WATCHDOG_ENABLE | ENET_JABBER_ENABLE | ENET_INTERFRAMEGAP_96BIT \
                 | ENET_SPEEDMODE_10M | ENET_MODE_HALFDUPLEX | ENET_LOOPBACKMODE_DISABLE \
                 | ENET_CARRIERSENSE_DISABLE | ENET_RECEIVEOWN_ENABLE \
                 | ENET_RETRYTRANSMISSION_ENABLE | ENET_BACKOFFLIMIT_10 \
                 | ENET_DEFERRALCHECK_DISABLE \
                 | ENET_TYPEFRAME_CRC_DROP_DISABLE \
                 | ENET_AUTO_PADCRC_DROP_DISABLE \
                 | ENET_CHECKSUMOFFLOAD_DISABLE;
    ENET_MAC_CFG = reg_value & ~(ENET_MAC_CFG_SPD | ENET_MAC_CFG_DPM | ENET_MAC_CFG_LBM);

    /* configure ENET_MAC_FRMF register */
    ENET_MAC_FRMF = ENET_SRC_FILTER_DISABLE | ENET_DEST_FILTER_INVERSE_DISABLE \
                    | ENET_MULTICAST_FILTER_PERFECT | ENET_UNICAST_FILTER_PERFECT \
                    | ENET_PCFRM_PREVENT_ALL | ENET_BROADCASTFRAMES_ENABLE \
                    | ENET_PROMISCUOUS_DISABLE | ENET_RX_FILTER_ENABLE;

    /* configure ENET_MAC_HLH, ENET_MAC_HLL register */
    ENET_MAC_HLH = 0x0U;

    ENET_MAC_HLL = 0x0U;

    /* configure ENET_MAC_FCTL, ENET_MAC_FCTH register */
    reg_value = ENET_MAC_FCTL;
    reg_value &= MAC_FCTL_MASK;
    reg_value |= MAC_FCTL_PTM(0) | ENET_ZERO_QUANTA_PAUSE_DISABLE \
                 | ENET_PAUSETIME_MINUS4 | ENET_UNIQUE_PAUSEDETECT \
                 | ENET_RX_FLOWCONTROL_DISABLE | ENET_TX_FLOWCONTROL_DISABLE;
    ENET_MAC_FCTL = reg_value;

    /* configure ENET_MAC_VLT register */
    ENET_MAC_VLT = ENET_VLANTAGCOMPARISON_16BIT | MAC_VLT_VLTI(0);

    /* disable MAC interrupt */
    ENET_MAC_INTMSK |= ENET_MAC_INTMSK_TMSTIM | ENET_MAC_INTMSK_WUMIM;

    /* MSC */
    /* disable MSC Rx interrupt */
    ENET_MSC_RINTMSK |= ENET_MSC_RINTMSK_RFAEIM | ENET_MSC_RINTMSK_RFCEIM \
                        | ENET_MSC_RINTMSK_RGUFIM;

    /* disable MSC Tx interrupt */
    ENET_MSC_TINTMSK |= ENET_MSC_TINTMSK_TGFIM | ENET_MSC_TINTMSK_TGFMSCIM \
                        | ENET_MSC_TINTMSK_TGFSCIM;

    /* DMA */
    /* configure ENET_DMA_CTL register */
    reg_value = ENET_DMA_CTL;
    reg_value &= DMA_CTL_MASK;
    reg_value |= ENET_TCPIP_CKSUMERROR_DROP | ENET_RX_MODE_STOREFORWARD \
                 | ENET_FLUSH_RXFRAME_ENABLE | ENET_TX_MODE_STOREFORWARD \
                 | ENET_TX_THRESHOLD_64BYTES | ENET_RX_THRESHOLD_64BYTES \
                 | ENET_SECONDFRAME_OPT_DISABLE;
    ENET_DMA_CTL = reg_value;

    /* configure ENET_DMA_BCTL register */
    reg_value = ENET_ADDRESS_ALIGN_ENABLE | ENET_ARBITRATION_RXTX_2_1 \
                | ENET_RXDP_32BEAT | ENET_PGBL_32BEAT | ENET_RXTX_DIFFERENT_PGBL \
                | ENET_FIXED_BURST_ENABLE | ENET_MIXED_BURST_DISABLE \
                | ENET_NORMAL_DESCRIPTOR;
    ENET_DMA_BCTL = reg_value;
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

ErrStatus bsp_enet_link_mode_get(enet_mediamode_enum *mode)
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

bsp_enet_status_t bsp_enet_init(void)
{
    NVIC_DisableIRQ(ENET_IRQn);
    NVIC_ClearPendingIRQ(ENET_IRQn);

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

    if (bsp_enet_mdc_config() != SUCCESS) {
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
    bsp_enet_mac_config();
    return MSD_ENET_MAC_READY;
}

void bsp_enet_link_start(enet_mediamode_enum mode)
{
    const uint32_t mac_mode_bits = ENET_MAC_CFG_SPD | ENET_MAC_CFG_DPM;

    ENET_MAC_CFG = (ENET_MAC_CFG & ~mac_mode_bits) | (uint32_t)mode;
    enet_enable();
}

void bsp_enet_link_stop(void)
{
    enet_disable();
}
