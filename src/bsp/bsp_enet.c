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
#include "FreeRTOS.h"
#include "lwip/timeouts.h"
#include "lwip/netif.h"

#define LAN8720_ID1_REG 2U
#define LAN8720_ID2_REG 3U
#define LAN8720_ID1 0x0007U
#define LAN8720_ID2 0xC0F0U
#define LAN8720_ID2_MODEL_MASK 0xFFF0U
#define LAN8720_PHYSCSR 31U
#define LAN8720_HCDSPEED_MASK BITS(2, 4)

volatile bsp_enet_status_t g_enet_status;
uint16_t g_enet_phy_addr = UINT16_MAX;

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

static void enet_startup_delay_us(uint32_t us)
{
    SysTick->LOAD = (SystemCoreClock / 1000000U) * us - 1U;
    SysTick->VAL = 0U;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
    while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0U) {}
    SysTick->CTRL = 0U;
}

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

void bsp_lan8720_reset(void)
{
    NVIC_DisableIRQ(ENET_IRQn);
    gpio_bit_reset(MCU_RMII_RESET_B0_GPIO_PORT, MCU_RMII_RESET_B0_PIN);
    enet_startup_delay_us(30000U);
    gpio_bit_set(MCU_RMII_RESET_B0_GPIO_PORT, MCU_RMII_RESET_B0_PIN);
    enet_startup_delay_us(20000U);
}

ErrStatus bsp_lan8720_mac_init(enet_mediamode_enum media,
                             enet_chksumconf_enum checksum,
                             enet_frmrecept_enum reception)
{
    /* EB already configured clocks, RMII pins, interface and DMA software reset. */
    gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_PULLUP, GPIO_PIN_2);
    if (bsp_enet_mdc_config() != SUCCESS || lan8720_find() != SUCCESS) {
        g_enet_status = MSD_ENET_PHY_ID_FAILED;
        return ERROR;
    }
    /* Use the SDK MAC/DMA implementation, with PHY_ADDRESS supplied by bsp_port.h.
       Seed a fixed MAC mode so missing network cable never blocks PHY negotiation. */
    if (enet_init(media == ENET_AUTO_NEGOTIATION ? ENET_100M_FULLDUPLEX : media,
                  checksum, reception) != SUCCESS) {
        g_enet_status = MSD_ENET_PHY_CONFIG_FAILED;
        return ERROR;
    }
    uint16_t control = PHY_AUTONEGOTIATION | PHY_RESTART_AUTONEGOTIATION;
    if (enet_phy_write_read(ENET_PHY_WRITE, g_enet_phy_addr, PHY_REG_BCR, &control) != SUCCESS) {
        g_enet_status = MSD_ENET_PHY_CONFIG_FAILED;
        return ERROR;
    }
    g_enet_status = MSD_ENET_MAC_READY;
    return SUCCESS;
}

void bsp_lan8720_rx_irq_enable(void)
{
    enet_interrupt_flag_clear(ENET_DMA_INT_FLAG_RS_CLR);
    enet_interrupt_flag_clear(ENET_DMA_INT_FLAG_NI_CLR);
    NVIC_ClearPendingIRQ(ENET_IRQn);
    enet_interrupt_enable(ENET_DMA_INT_NIE | ENET_DMA_INT_RIE);
    nvic_irq_enable(ENET_IRQn, configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY, 0U);
}

static void lan8720_poll(void *arg)
{
    struct netif *netif = arg;
    enet_mediamode_enum mode;
    if (bsp_enet_link_mode_get(&mode) != SUCCESS) {
        if (netif_is_link_up(netif)) {
            netif_set_link_down(netif);
            enet_disable();
        }
        g_enet_status = MSD_ENET_LINK_DOWN;
    } else {
        uint32_t bits = ENET_MAC_CFG_SPD | ENET_MAC_CFG_DPM;
        if (!netif_is_link_up(netif) || (ENET_MAC_CFG & bits) != (uint32_t)mode) {
            enet_disable();
            ENET_MAC_CFG = (ENET_MAC_CFG & ~bits) | (uint32_t)mode;
            enet_enable();
            if (!netif_is_link_up(netif)) netif_set_link_up(netif);
        }
        g_enet_status = MSD_ENET_RUNNING;
    }
    sys_timeout(250U, lan8720_poll, netif);
}

void bsp_lan8720_attach(struct netif *netif)
{
    netif_set_link_down(netif);
    enet_disable();
    if (g_enet_status == MSD_ENET_MAC_READY) lan8720_poll(netif);
}
