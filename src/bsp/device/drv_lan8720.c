/*!
    \file    drv_lan8720.c
    \brief   LAN8720 PHY driver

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

#include "drv_lan8720.h"
#include "gd32f527_init.h"

#define LAN8720_ID1_REG              2U
#define LAN8720_ID2_REG              3U
#define LAN8720_ID1                  0x0007U
#define LAN8720_ID2                  0xC0F0U
#define LAN8720_ID2_MODEL_MASK       0xFFF0U
#define LAN8720_SPECIAL_STATUS_REG   31U
#define LAN8720_LINK_MODE_MASK       BITS(2, 4)
#define LAN8720_SPEED_10M            0x1U
#define LAN8720_SPEED_100M           0x2U
#define LAN8720_SPEED_MASK           0x3U
#define LAN8720_FULL_DUPLEX          0x4U

/* Also used by the SDK PHY_ADDRESS compatibility macro. */
uint16_t g_enet_phy_addr = UINT16_MAX;

static void delay_us(uint32_t us)
{
    SysTick->LOAD = (SystemCoreClock / 1000000U) * us - 1U;
    SysTick->VAL = 0U;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
    while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0U) {}
    SysTick->CTRL = 0U;
}

void drv_lan8720_reset(void)
{
    gpio_bit_reset(MCU_RMII_RESET_B0_GPIO_PORT, MCU_RMII_RESET_B0_PIN);
    delay_us(30000U);
    gpio_bit_set(MCU_RMII_RESET_B0_GPIO_PORT, MCU_RMII_RESET_B0_PIN);
    delay_us(20000U);
}

ErrStatus drv_lan8720_probe(void)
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

ErrStatus drv_lan8720_restart_autonegotiation(void)
{
    uint16_t control = PHY_AUTONEGOTIATION | PHY_RESTART_AUTONEGOTIATION;
    return enet_phy_write_read(ENET_PHY_WRITE, g_enet_phy_addr, PHY_REG_BCR, &control);
}

ErrStatus drv_lan8720_read_link(drv_lan8720_link_t *link)
{
    uint16_t status;
    const uint16_t link_ready = PHY_LINKED_STATUS | PHY_AUTONEGO_COMPLETE;

    /* BSR link is latch-low. Read twice to obtain its live state. */
    if (enet_phy_write_read(ENET_PHY_READ, g_enet_phy_addr, PHY_REG_BSR, &status) != SUCCESS ||
            enet_phy_write_read(ENET_PHY_READ, g_enet_phy_addr, PHY_REG_BSR, &status) != SUCCESS ||
            status == UINT16_MAX || (status & link_ready) != link_ready ||
            enet_phy_write_read(ENET_PHY_READ, g_enet_phy_addr, LAN8720_SPECIAL_STATUS_REG, &status) != SUCCESS) {
        return ERROR;
    }

    uint16_t mode = (status & LAN8720_LINK_MODE_MASK) >> 2U;
    uint16_t speed = mode & LAN8720_SPEED_MASK;
    if (speed != LAN8720_SPEED_10M && speed != LAN8720_SPEED_100M) {
        return ERROR;
    }

    link->speed_100m = (speed == LAN8720_SPEED_100M);
    link->full_duplex = ((mode & LAN8720_FULL_DUPLEX) != 0U);
    return SUCCESS;
}
