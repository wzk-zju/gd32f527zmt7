/*!
    \file    app_network.c
    \brief   network connection configuration

    \version 2025-10-15, V1.0.0, firmware for GD32F5xx
*/

/*
    Copyright (c) 2025, GigaDevice Semiconductor Inc.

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

#include "app_net_config.h"
#include "../bsp/bsp_enet.h"
#include "../bsp/bsp_ethernetif.h"
#include "lwip/dhcp.h"
#include "lwip/tcpip.h"
#include "lwip/timeouts.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdbool.h>
#include <stdio.h>

#define DHCP_TRIES_MAX_TIMES 4U
#define LINK_POLL_MS         250U

struct netif g_mynetif;
static bool dhcp_pending;
static enet_mediamode_enum active_link_mode;
static bsp_ethernetif_config_t ethernet_config = {
    .mac_address = {
        BOARD_MAC_ADDR0, BOARD_MAC_ADDR1, BOARD_MAC_ADDR2,
        BOARD_MAC_ADDR3, BOARD_MAC_ADDR4, BOARD_MAC_ADDR5
    }
};

static void use_static_address(struct netif *netif)
{
    ip4_addr_t ipaddr, netmask, gw;

    IP4_ADDR(&ipaddr, BOARD_IP_ADDR0, BOARD_IP_ADDR1, BOARD_IP_ADDR2, BOARD_IP_ADDR3);
    IP4_ADDR(&netmask, BOARD_NETMASK_ADDR0, BOARD_NETMASK_ADDR1, BOARD_NETMASK_ADDR2, BOARD_NETMASK_ADDR3);
    IP4_ADDR(&gw, BOARD_GW_ADDR0, BOARD_GW_ADDR1, BOARD_GW_ADDR2, BOARD_GW_ADDR3);
    netif_set_addr(netif, &ipaddr, &netmask, &gw);
}

static void dhcp_check(struct netif *netif)
{
    const ip4_addr_t *ipaddr = netif_ip4_addr(netif);

    if (!ip4_addr_isany(ipaddr)) {
        dhcp_pending = false;
        printf("\r\nDHCP -- eval board ip address: %d.%d.%d.%d \r\n",
               ip4_addr1_16(ipaddr), ip4_addr2_16(ipaddr),
               ip4_addr3_16(ipaddr), ip4_addr4_16(ipaddr));
        return;
    }

    if (netif_dhcp_data(netif)->tries > DHCP_TRIES_MAX_TIMES) {
        dhcp_pending = false;
        dhcp_stop(netif);
        use_static_address(netif);
    }
}

static void phy_link_poll(void *arg)
{
    struct netif *netif = arg;
    enet_mediamode_enum mode;
    if (bsp_enet_link_mode_get(&mode) != SUCCESS) {
        if (netif_is_link_up(netif)) {
            netif_set_link_down(netif);
            bsp_enet_link_stop();
        }
        g_enet_status = MSD_ENET_LINK_DOWN;
    } else {
        if (!netif_is_link_up(netif) || active_link_mode != mode) {
            if (netif_is_link_up(netif)) {
                netif_set_link_down(netif);
                bsp_enet_link_stop();
            }
            bsp_enet_link_start(mode);
            active_link_mode = mode;
            netif_set_link_up(netif);
        }
        g_enet_status = MSD_ENET_RUNNING;
        if (dhcp_pending) {
            dhcp_check(netif);
        }
    }
    sys_timeout(LINK_POLL_MS, phy_link_poll, netif);
}

static void lwip_netif_setup(void *arg)
{
    struct netif *netif = arg;

    /* Set up the interface from the lwIP TCP/IP thread. */
    if (netif_add(netif, IP4_ADDR_ANY4, IP4_ADDR_ANY4, IP4_ADDR_ANY4,
                  &ethernet_config, bsp_ethernetif_init, tcpip_input) == NULL) {
        g_enet_status = MSD_ENET_NETIF_FAILED;
        return;
    }

    netif_set_default(netif);
    netif_set_up(netif);
    phy_link_poll(netif);
}

static void start_dhcp_on_core(void *arg)
{
    struct netif *netif = arg;

    if (g_enet_status == MSD_ENET_NETIF_FAILED) {
        return;
    }
    dhcp_pending = (dhcp_start(netif) == ERR_OK);
    if (!dhcp_pending) {
        use_static_address(netif);
    }
}

/* These entry points are called by the EB-generated default task. */
void lwip_stack_init(void)
{
    if (g_enet_status == MSD_ENET_MAC_READY) {
        tcpip_init(lwip_netif_setup, &g_mynetif);
    }
}

void dhcp_task(void *arg)
{
    (void)arg;
    if (g_enet_status == MSD_ENET_MAC_READY || g_enet_status == MSD_ENET_LINK_DOWN ||
            g_enet_status == MSD_ENET_RUNNING) {
        if (tcpip_callback(start_dhcp_on_core, &g_mynetif) != ERR_OK) {
            printf("Could not start DHCP on the TCP/IP thread\r\n");
        }
    }
    vTaskDelete(NULL);
}
