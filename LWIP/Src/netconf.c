/*!
    \file    netconf.c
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

/* External Includes*/
#include "lwip/mem.h"
#include "lwip/memp.h"
#include "lwip/dhcp.h"
#include "ethernetif.h"
#include "main.h"
#include "netconf.h"
#include "tcpip.h"
#include <stdio.h>
#include "lwip/errno.h"
#include "queue.h"
#include "gd32f527_init.h"
/* user code [External Includes] begin */
#include <stdbool.h>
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
struct netif g_mynetif;

typedef enum
{
    DHCP_ADDR_NONE = 0U,
    DHCP_ADDR_BEGIN,
    DHCP_ADDR_GOT,
    DHCP_ADDR_FAIL
}dhcp_addr_status_enum;

int errno;
/* user code [Private Variables] begin */
uint8_t ugIP[4] = {BOARD_IP_ADDR0, BOARD_IP_ADDR1, BOARD_IP_ADDR2, BOARD_IP_ADDR3};
const uint8_t ugSetIPBase[4] = {BOARD_IP_ADDR0, BOARD_IP_ADDR1, BOARD_IP_ADDR2, 51U};

static bool lwip_started;
static bool netif_ready;
/* user code [Private Variables] end */

/* Private Function Declaration */
/* user code [Private Function Declaration] begin */

/* user code [Private Function Declaration] end */

/* Extern Variables */
/* user code [Extern Variables] begin */
/**
  * @brief  Start lwIP, register the GD32 netif and begin PHY link polling.
  * @note   Use the board defaults or the IP staged before initialization.
  */
void MX_LWIP_Init(void)
{
    ip_addr_t gd_ipaddr;
    ip_addr_t gd_netmask;
    ip_addr_t gd_gw;

    taskENTER_CRITICAL();
    if(lwip_started) {
        taskEXIT_CRITICAL();
        return;
    }
    lwip_started = true;
    taskEXIT_CRITICAL();

    tcpip_init(NULL, NULL);

    IP4_ADDR(&gd_netmask, BOARD_NETMASK_ADDR0, BOARD_NETMASK_ADDR1, BOARD_NETMASK_ADDR2, BOARD_NETMASK_ADDR3);
    IP4_ADDR(&gd_gw, BOARD_GW_ADDR0, BOARD_GW_ADDR1, BOARD_GW_ADDR2, BOARD_GW_ADDR3);

    LOCK_TCPIP_CORE();
    taskENTER_CRITICAL();
    IP4_ADDR(&gd_ipaddr, ugIP[0], ugIP[1], ugIP[2], ugIP[3]);
    taskEXIT_CRITICAL();

    if(netif_add(&g_mynetif, &gd_ipaddr, &gd_netmask, &gd_gw, NULL,
                 ethernetif_init, tcpip_input) == NULL) {
        UNLOCK_TCPIP_CORE();
        configASSERT(0);
        return;
    }
    netif_set_default(&g_mynetif);
    netif_set_status_callback(&g_mynetif, lwip_netif_status_callback);

    /* Use the latest IP if it changed during netif registration. */
    taskENTER_CRITICAL();
    netif_ready = true;
    IP4_ADDR(&gd_ipaddr, ugIP[0], ugIP[1], ugIP[2], ugIP[3]);
    taskEXIT_CRITICAL();
    netif_set_ipaddr(&g_mynetif, &gd_ipaddr);
    netif_set_up(&g_mynetif);
    ethernetif_set_link(&g_mynetif);
    UNLOCK_TCPIP_CORE();
}

/* Keep the entry called by the EB default task. */
void lwip_stack_init(void)
{
    MX_LWIP_Init();
}

/**
  * @brief  Set the IPv4 address from a BMS task.
  * @note   Stage it before startup or apply it while holding the lwIP core lock.
  */
void MX_SetIP(uint8_t ip0, uint8_t ip1, uint8_t ip2, uint8_t ip3)
{
    bool ready;
    ip_addr_t address;

    taskENTER_CRITICAL();
    ugIP[0] = ip0;
    ugIP[1] = ip1;
    ugIP[2] = ip2;
    ugIP[3] = ip3;
    ready = netif_ready;
    taskEXIT_CRITICAL();

    if(ready) {
        LOCK_TCPIP_CORE();
        taskENTER_CRITICAL();
        IP4_ADDR(&address, ugIP[0], ugIP[1], ugIP[2], ugIP[3]);
        taskEXIT_CRITICAL();
        netif_set_ipaddr(&g_mynetif, &address);
        UNLOCK_TCPIP_CORE();
    }
}
/* Give the generated implementation below a separate symbol. */
#define lwip_stack_init eb_lwip_stack_init
/* user code [Extern Variables] end */

/*!
    \brief      initializes the LwIP stack
    \param[in]  none
    \param[out] none
    \retval     none
*/
void lwip_stack_init(void)
{
    ip_addr_t gd_ipaddr;
    ip_addr_t gd_netmask;
    ip_addr_t gd_gw;

    /* create tcp_ip stack thread */
    tcpip_init(NULL, NULL);

    IP4_ADDR(&gd_ipaddr, BOARD_IP_ADDR0, BOARD_IP_ADDR1, BOARD_IP_ADDR2, BOARD_IP_ADDR3);
    IP4_ADDR(&gd_netmask, BOARD_NETMASK_ADDR0, BOARD_NETMASK_ADDR1, BOARD_NETMASK_ADDR2, BOARD_NETMASK_ADDR3);
    IP4_ADDR(&gd_gw, BOARD_GW_ADDR0, BOARD_GW_ADDR1, BOARD_GW_ADDR2, BOARD_GW_ADDR3);

    /* - netif_add(struct netif *netif, ip_addr_t *ipaddr,
                   ip_addr_t *netmask, ip_addr_t *gw,
                   void *state, err_t (* init)(struct netif *netif),
                   err_t (* input)(struct pbuf *p, struct netif *netif))

     Adds your network interface to the netif_list. Allocate a struct
    netif and pass a pointer to this structure as the first argument.
    Give pointers to cleared ip_addr structures when using DHCP,
    or fill them with sane numbers otherwise. The state pointer may be NULL.

    The init function pointer must point to a initialization function for
    your ethernet netif interface. The following code illustrates it's use.*/

    /* add a new network interface */
    netif_add(&g_mynetif, &gd_ipaddr, &gd_netmask, &gd_gw, NULL, &ethernetif_init, &tcpip_input);

    /* set a default network interface */
    netif_set_default(&g_mynetif);

    /* set a callback when interface is up/down */
    netif_set_status_callback(&g_mynetif, lwip_netif_status_callback);

    /* set the flag of netif as NETIF_FLAG_LINK_UP */
    netif_set_link_up(&g_mynetif);

    /* bring an interface up and set the flag of netif as NETIF_FLAG_UP */
    netif_set_up(&g_mynetif);
}


/*!
    \brief      after the netif is fully configured, it will be called to initialize the function of telnet, client and udp
    \param[in]  netif: the struct used for lwIP network interface
    \param[out] none
    \retval     none
*/
void lwip_netif_status_callback(struct netif *netif)
{
    /* user code [local 0] begin */
    if(((netif->flags & NETIF_FLAG_UP) != 0) && (0 != netif->ip_addr.addr)) {

    } else {

    }
    /* user code [local 0] end */
}
