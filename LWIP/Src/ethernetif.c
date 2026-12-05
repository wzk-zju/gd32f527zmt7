/**
 * @file
 * Ethernet Interface for standalone applications (without RTOS)
 *
 */

/*
 * Copyright (c) 2001-2004 Swedish Institute of Computer Science.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * 3. The name of the author may not be used to endorse or promote products
 *    derived from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
 * SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT
 * OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
 * IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
 * OF SUCH DAMAGE.
 *
 * This file is part of the lwIP TCP/IP stack.
 *
 * Author: Adam Dunkels <adam@sics.se>
 *
 */
/* External Includes*/
#include "ethernetif.h"
/* user code [External Includes] begin */
#include "lwip/tcpip.h"
#include "lan8720.h"
/* user code [External Includes] end */

/* Private Type Definitions */
/* user code [Private Type Definitions] begin */

/* user code [Private Type Definitions] end */

/* Private Macros */
#define ETHERNETIF_INPUT_TASK_STACK_SIZE          (350)
#define ETHERNETIF_INPUT_TASK_PRIO                (configMAX_PRIORITIES - 1)
#define LOWLEVEL_OUTPUT_WAITING_TIME              (250)
/* The time to block waiting for input */
#define LOWLEVEL_INPUT_WAITING_TIME               ((portTickType )100)

/* network interface name */
#define IFNAME0 'G'
#define IFNAME1 '0'
/* user code [Private Macros] begin */
#define PHY_LINK_POLL_MS        200U
#define GD32F527_UID_BASE       0x1FFF7A10UL
/* user code [Private Macros] end */

/* Private Constants */
/* user code [Private Constants] begin */

/* user code [Private Constants] end */

/* Private Variables */
/*global transmit and receive descriptors pointers */
extern enet_descriptors_struct  *dma_current_txdesc;
extern enet_descriptors_struct  *dma_current_rxdesc;

static struct netif *low_netif = NULL;
xSemaphoreHandle g_rx_semaphore = NULL;
/* user code [Private Variables] begin */

/* user code [Private Variables] end */

/* Private Function Declaration */
/* user code [Private Function Declaration] begin */

/* user code [Private Function Declaration] end */

/* Extern Variables */
/* ENET RxDMA/TxDMA descriptor */
extern enet_descriptors_struct rxdesc_tab[ENET_RXBUF_NUM], txdesc_tab[ENET_TXBUF_NUM];
/* user code [Extern Variables] begin */
/* Read the factory-programmed 96-bit UID as three words, per GD32F527 UM 1.7.2. */
static void ethernetif_set_uid_mac(uint8_t mac[ETHARP_HWADDR_LEN])
{
    const volatile uint32_t *uid = (const volatile uint32_t *)GD32F527_UID_BASE;
    uint64_t hash = UINT64_C(14695981039346656037);

    for(uint32_t index = 0U; index < 3U; ++index) {
        const uint32_t word = uid[index];
        for(uint32_t shift = 0U; shift < 32U; shift += 8U) {
            hash ^= (word >> shift) & 0xFFU;
            hash *= UINT64_C(1099511628211);
        }
    }

    mac[0] = 0x02U; /* Locally administered unicast address. */
    for(uint32_t index = 1U; index < ETHARP_HWADDR_LEN; ++index) {
        mac[index] = (uint8_t)(hash >> (8U * (index - 1U)));
    }
}

static err_t ethernetif_board_init(struct netif *netif)
{
    /* set MAC hardware address length */
    netif->hwaddr_len = ETHARP_HWADDR_LEN;

    ethernetif_set_uid_mac(netif->hwaddr);

    /* maximum transfer unit */
    netif->mtu = 1500;

    /* device capabilities */
    /* don't set NETIF_FLAG_ETHARP if this device is not an ethernet one */
    netif->flags = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP;

    low_netif =netif;

    /* create binary semaphore used for informing ethernetif of frame reception */
    g_rx_semaphore = xSemaphoreCreateBinary();
    if(g_rx_semaphore == NULL) {
        low_netif = NULL;
        return ERR_MEM;
    }

    /* initialize MAC address in ethernet MAC */
    enet_mac_address_set(ENET_MAC_ADDRESS0, netif->hwaddr);

    /* initialize descriptors list: chain/ring mode */
    enet_desc_select_normal_mode();
    enet_descriptors_chain_init(ENET_DMA_TX);
    enet_descriptors_chain_init(ENET_DMA_RX);

    /* enable ethernet Rx interrrupt */
    {
        int i;
        for(i = 0; i < ENET_RXBUF_NUM; i++) {
            enet_rx_desc_immediate_receive_complete_interrupt(&rxdesc_tab[i]);
        }
    }


    /* create the task that handles the ETH_MAC */
    if(xTaskCreate(ethernetif_input, "ETHERNETIF_INPUT", ETHERNETIF_INPUT_TASK_STACK_SIZE,
                   NULL, ETHERNETIF_INPUT_TASK_PRIO, NULL) != pdPASS) {
        vSemaphoreDelete(g_rx_semaphore);
        g_rx_semaphore = NULL;
        low_netif = NULL;
        return ERR_MEM;
    }

    /* The link timer starts MAC and DMA once negotiation completes. */
    return ERR_OK;
}

static err_t ethernetif_link_output(struct netif *netif, struct pbuf *p)
{
    struct pbuf *q;
    uint8_t *buffer;
    uint16_t framelength = 0U;

    if(!netif_is_link_up(netif)) {
        return ERR_IF;
    }
    if(p->tot_len > ENET_TXBUF_SIZE) {
        return ERR_BUF;
    }
    if((dma_current_txdesc->status & ENET_TDES0_DAV) != 0U) {
        /* Leave the TCP/IP thread free to run timers and link polling. */
        return ERR_MEM;
    }

    buffer = (uint8_t *)enet_desc_information_get(dma_current_txdesc, TXDESC_BUFFER_1_ADDR);
    for(q = p; q != NULL; q = q->next) {
        memcpy(&buffer[framelength], q->payload, q->len);
        framelength += q->len;
    }

    return (ENET_NOCOPY_FRAME_TRANSMIT(framelength) == SUCCESS) ? ERR_OK : ERR_IF;
}

err_t ethernetif_init(struct netif *netif)
{
    LWIP_ASSERT("netif != NULL", (netif != NULL));

#if LWIP_NETIF_HOSTNAME
    /* Initialize interface hostname */
    netif->hostname = "Gigadevice.COM_lwip";
#endif /* LWIP_NETIF_HOSTNAME */

    netif->name[0] = IFNAME0;
    netif->name[1] = IFNAME1;

    /* We directly use etharp_output() here to save a function call.
     * You can instead declare your own function an call etharp_output()
     * from it if you have to do some checks before sending (e.g. if link
     * is available...) */
    netif->output = etharp_output;
    netif->linkoutput = ethernetif_link_output;

    /* initialize the hardware */
    return ethernetif_board_init(netif);
}

/* Stop traffic on link loss and retain the GD32 DMA descriptor chains. */
static void ethernetif_link_down(struct netif *netif)
{
    if(netif_is_link_up(netif)) {
        netif_set_link_down(netif);
        enet_disable();
        ethernetif_notify_conn_changed(netif);
    }
}

/* Poll the LAN8720 every 200 ms with the lwIP core lock held. */
void ethernetif_set_link(void *argument)
{
    struct netif *netif = argument;
    const uint32_t mac_mode_mask = ENET_MAC_CFG_SPD | ENET_MAC_CFG_DPM;
    uint32_t mac_mode;

    if(LAN8720_ReadLinkMode(&mac_mode) != SUCCESS) {
        ethernetif_link_down(netif);
    } else {
        if(netif_is_link_up(netif) && ((ENET_MAC_CFG & mac_mode_mask) != mac_mode)) {
            ethernetif_link_down(netif);
        }
        if(!netif_is_link_up(netif)) {
            ENET_MAC_CFG = (ENET_MAC_CFG & ~mac_mode_mask) | mac_mode;
            enet_enable();
            netif_set_link_up(netif);
            ethernetif_notify_conn_changed(netif);
        }
    }

    sys_timeout(PHY_LINK_POLL_MS, ethernetif_set_link, netif);
}

/* Application hook for link changes. */
__attribute__((weak)) void ethernetif_notify_conn_changed(struct netif *netif)
{
    (void)netif;
}

/* Request a PHY reset from task context. Link polling resumes traffic. */
err_t ethernetif_PHY_Reset(void)
{
    err_t result = ERR_IF;

    if(low_netif != NULL) {
        LOCK_TCPIP_CORE();
        if(LAN8720_WriteRegister(PHY_REG_BCR, PHY_RESET) == SUCCESS) {
            ethernetif_link_down(low_netif);
            result = ERR_OK;
        }
        UNLOCK_TCPIP_CORE();
    }
    return result;
}

/* Read a PHY diagnostic register. Return zero if the read is unavailable. */
static void ethernetif_get_phy_register(uint16_t reg, uint32_t *value)
{
    uint16_t data;

    *value = 0U;
    if(low_netif != NULL) {
        LOCK_TCPIP_CORE();
        if(LAN8720_ReadRegister(reg, &data) == SUCCESS) {
            *value = data;
        }
        UNLOCK_TCPIP_CORE();
    }
}

void ethernetif_get_PHY_BCR(uint32_t *value)
{
    ethernetif_get_phy_register(PHY_REG_BCR, value);
}

void ethernetif_get_PHY_BSR(uint32_t *value)
{
    ethernetif_get_phy_register(PHY_REG_BSR, value);
}

void ethernetif_get_PHY_SR(uint32_t *value)
{
    ethernetif_get_phy_register(LAN8720_REG_SR, value);
}

void ethernetif_get_PHY_ID1(uint32_t *value)
{
    ethernetif_get_phy_register(LAN8720_REG_ID1, value);
}

void ethernetif_get_PHY_ID2(uint32_t *value)
{
    ethernetif_get_phy_register(LAN8720_REG_ID2, value);
}

void ethernetif_get_PHY_ANAR(uint32_t *value)
{
    ethernetif_get_phy_register(LAN8720_REG_ANAR, value);
}

void ethernetif_get_PHY_ANLR(uint32_t *value)
{
    ethernetif_get_phy_register(LAN8720_REG_ANLPAR, value);
}

void ethernetif_get_PHY_ANER(uint32_t *value)
{
    ethernetif_get_phy_register(LAN8720_REG_ANER, value);
}

/* LAN8720 extended registers used in legacy diagnostics. */
void ethernetif_get_PHY_MCR(uint32_t *value)
{
    ethernetif_get_phy_register(LAN8720_REG_MCR, value);
}

void ethernetif_get_PHY_SM(uint32_t *value)
{
    ethernetif_get_phy_register(LAN8720_REG_SM, value);
}

void ethernetif_get_PHY_SECR(uint32_t *value)
{
    ethernetif_get_phy_register(LAN8720_REG_SECR, value);
}

void ethernetif_get_PHY_CSIR(uint32_t *value)
{
    ethernetif_get_phy_register(LAN8720_REG_CSIR, value);
}

/* Reading the LAN8720 interrupt source register clears it. */
void ethernetif_get_PHY_ISR(uint32_t *value)
{
    ethernetif_get_phy_register(LAN8720_REG_ISR, value);
}

void ethernetif_get_PHY_IMR(uint32_t *value)
{
    ethernetif_get_phy_register(LAN8720_REG_IMR, value);
}

/* Read the lwIP netif flags for diagnostics. */
void ethernetif_get_netif_flags(uint32_t *value)
{
    *value = 0U;
    if(low_netif != NULL) {
        LOCK_TCPIP_CORE();
        *value = low_netif->flags;
        UNLOCK_TCPIP_CORE();
    }
}

/* Give the generated entry a separate symbol. The board entry reuses its RX task. */
#define ethernetif_init eb_ethernetif_init
/* user code [Extern Variables] end */

/**
 * In this function, the hardware should be initialized.
 * Called from ethernetif_init().
 *
 * @param netif the already initialized lwip network interface structure
 *        for this ethernetif
 */
static void low_level_init(struct netif *netif)
{
    uint32_t i;

    /* set MAC hardware address length */
    netif->hwaddr_len = ETHARP_HWADDR_LEN;

    /* set MAC hardware address */
    netif->hwaddr[0] =  BOARD_MAC_ADDR0;
    netif->hwaddr[1] =  BOARD_MAC_ADDR1;
    netif->hwaddr[2] =  BOARD_MAC_ADDR2;
    netif->hwaddr[3] =  BOARD_MAC_ADDR3;
    netif->hwaddr[4] =  BOARD_MAC_ADDR4;
    netif->hwaddr[5] =  BOARD_MAC_ADDR5;


    /* maximum transfer unit */
    netif->mtu = 1500;

    /* device capabilities */
    /* don't set NETIF_FLAG_ETHARP if this device is not an ethernet one */
    netif->flags = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP | NETIF_FLAG_LINK_UP;

    low_netif =netif;

    /* create binary semaphore used for informing ethernetif of frame reception */
    if (g_rx_semaphore == NULL){
        vSemaphoreCreateBinary(g_rx_semaphore);
        xSemaphoreTake(g_rx_semaphore, 0);
    }

    /* initialize MAC address in ethernet MAC */
    enet_mac_address_set(ENET_MAC_ADDRESS0, netif->hwaddr);

    /* initialize descriptors list: chain/ring mode */
    enet_desc_select_normal_mode();
    enet_descriptors_chain_init(ENET_DMA_TX);
    enet_descriptors_chain_init(ENET_DMA_RX);

    /* enable ethernet Rx interrrupt */
    {
        int i;
        for(i = 0; i < ENET_RXBUF_NUM; i++) {
            enet_rx_desc_immediate_receive_complete_interrupt(&rxdesc_tab[i]);
        }
    }


    /* create the task that handles the ETH_MAC */
    xTaskCreate(ethernetif_input, "ETHERNETIF_INPUT", ETHERNETIF_INPUT_TASK_STACK_SIZE, NULL,
                ETHERNETIF_INPUT_TASK_PRIO,NULL);

    /* note: TCP, UDP, ICMP checksum checking for received frame are enabled in DMA config */
    /* enable MAC and DMA transmission and reception */
    enet_enable();
}

/**
 * This function should do the actual transmission of the packet. The packet is
 * contained in the pbuf that is passed to the function. This pbuf
 * might be chained.
 *
 * @param netif the lwip network interface structure for this ethernetif
 * @param p the MAC packet to send (e.g. IP packet including MAC addresses and type)
 * @return ERR_OK if the packet could be sent
 *         an err_t value if the packet couldn't be sent
 *
 * @note Returning ERR_MEM here if a DMA queue of your MAC is full can lead to
 *       strange results. You might consider waiting for space in the DMA queue
 *       to become availale since the stack doesn't retry to send a packet
 *       dropped because of memory failure (except for the TCP timers).
 */

static err_t low_level_output(struct netif *netif, struct pbuf *p)
{
    static xSemaphoreHandle s_tx_semaphore = NULL;
    struct pbuf *q;
    uint8_t *buffer ;
    uint16_t framelength = 0;
    ErrStatus reval = ERROR;

    SYS_ARCH_DECL_PROTECT(sr);

    if (s_tx_semaphore == NULL){
        vSemaphoreCreateBinary (s_tx_semaphore);
    }

    if (xSemaphoreTake(s_tx_semaphore, LOWLEVEL_OUTPUT_WAITING_TIME)){
        SYS_ARCH_PROTECT(sr);

        while((uint32_t)RESET != (dma_current_txdesc->status & ENET_TDES0_DAV)){
        }
        buffer = (uint8_t *)(enet_desc_information_get(dma_current_txdesc, TXDESC_BUFFER_1_ADDR));

        for(q = p; q != NULL; q = q->next){
            memcpy((uint8_t *)&buffer[framelength], q->payload, q->len);
            framelength = framelength + q->len;
        }

       /* transmit descriptors to give to DMA */
        reval = ENET_NOCOPY_FRAME_TRANSMIT(framelength);
        SYS_ARCH_UNPROTECT(sr);

        /* give semaphore and exit */
        xSemaphoreGive(s_tx_semaphore);
    }

    if(SUCCESS == reval) {
        return ERR_OK;
    } else {
        while(1){
        }
    }
}

/**
 * Should allocate a pbuf and transfer the bytes of the incoming
 * packet from the interface into the pbuf.
 *
 * @param netif the lwip network interface structure for this ethernetif
 * @return a pbuf filled with the received packet (including MAC header)
 *         NULL on memory error
 */
static struct pbuf *low_level_input(struct netif *netif)
{
    struct pbuf *p= NULL, *q;
    uint32_t l =0;
    u16_t len;
    uint8_t *buffer;

    /* obtain the size of the packet and put it into the "len" variable. */
    len = enet_desc_information_get(dma_current_rxdesc, RXDESC_FRAME_LENGTH);
    buffer = (uint8_t *)(enet_desc_information_get(dma_current_rxdesc, RXDESC_BUFFER_1_ADDR));

    if (len > 0) {
        /* We allocate a pbuf chain of pbufs from the Lwip buffer pool */
        p = pbuf_alloc(PBUF_RAW, len, PBUF_POOL);
    }
    /* copy received frame to pbuf chain */
    if(p != NULL) {
        for(q = p; q != NULL; q = q->next) {
            memcpy((uint8_t *)q->payload, (u8_t *)&buffer[l], q->len);
            l = l + q->len;
        }
    }

    ENET_NOCOPY_FRAME_RECEIVE();

    return p;
}

/**
* This function is the ethernetif_input task, it is processed when a packet
* is ready to be read from the interface. It uses the function low_level_input()
* that should handle the actual reception of bytes from the network
* interface. Then the type of the received packet is determined and
* the appropriate input function is called.
*
* @param netif the lwip network interface structure for this ethernetif
*/
void ethernetif_input( void * pvParameters )
{
    struct pbuf *p;
    SYS_ARCH_DECL_PROTECT(sr);

    for( ;; ){
        if(pdTRUE == xSemaphoreTake(g_rx_semaphore, LOWLEVEL_INPUT_WAITING_TIME)){
            TRY_GET_NEXT_FRAME:
            SYS_ARCH_PROTECT(sr);
            p = low_level_input(low_netif);
            SYS_ARCH_UNPROTECT(sr);

            if (p != NULL){
                if (ERR_OK != low_netif->input(p, low_netif)){
                    pbuf_free(p);
                }else{
                    goto TRY_GET_NEXT_FRAME;
                }
            }
        }
    }
}

/**
 * Should be called at the beginning of the program to set up the
 * network interface. It calls the function low_level_init() to do the
 * actual setup of the hardware.
 *
 * This function should be passed as a parameter to netif_add().
 *
 * @param netif the lwip network interface structure for this ethernetif
 * @return ERR_OK if the loopif is initialized
 *         ERR_MEM if private data couldn't be allocated
 *         any other err_t on error
 */
err_t ethernetif_init(struct netif *netif)
{
    LWIP_ASSERT("netif != NULL", (netif != NULL));

#if LWIP_NETIF_HOSTNAME
    /* Initialize interface hostname */
    netif->hostname = "Gigadevice.COM_lwip";
#endif /* LWIP_NETIF_HOSTNAME */

    netif->name[0] = IFNAME0;
    netif->name[1] = IFNAME1;

    /* We directly use etharp_output() here to save a function call.
     * You can instead declare your own function an call etharp_output()
     * from it if you have to do some checks before sending (e.g. if link
     * is available...) */
    netif->output = etharp_output;
    netif->linkoutput = low_level_output;

    /* initialize the hardware */
    low_level_init(netif);

    return ERR_OK;
}
