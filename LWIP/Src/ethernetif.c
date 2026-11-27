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
#include "lwip/prot/ethernet.h"
/* user code [External Includes] begin */

/* user code [External Includes] end */

/* Private Type Definitions */
/* user code [Private Type Definitions] begin */

/* user code [Private Type Definitions] end */

/* Private Macros */
#define ETHERNETIF_INPUT_TASK_STACK_SIZE          (350)
#define ETHERNETIF_INPUT_TASK_PRIO                (TCPIP_THREAD_PRIO - 1)
#define LOWLEVEL_INPUT_WAITING_TIME               pdMS_TO_TICKS(100U)

/* network interface name */
#define IFNAME0 'G'
#define IFNAME1 '0'
/* user code [Private Macros] begin */

/* user code [Private Macros] end */

/* Private Constants */
/* user code [Private Constants] begin */

/* user code [Private Constants] end */

/* Private Variables */
/*global transmit and receive descriptors pointers */
extern enet_descriptors_struct  *dma_current_txdesc;
extern enet_descriptors_struct  *dma_current_rxdesc;

SemaphoreHandle_t g_rx_semaphore = NULL;
static void ethernetif_input(void *arg);
/* user code [Private Variables] begin */

/* user code [Private Variables] end */

/* Private Function Declaration */
/* user code [Private Function Declaration] begin */

/* user code [Private Function Declaration] end */

/* Extern Variables */
/* ENET RxDMA/TxDMA descriptor */
extern enet_descriptors_struct rxdesc_tab[ENET_RXBUF_NUM];
/* user code [Extern Variables] begin */

/* user code [Extern Variables] end */

/**
 * In this function, the hardware should be initialized.
 * Called from ethernetif_init().
 *
 * @param netif the already initialized lwip network interface structure
 *        for this ethernetif
 */
static err_t low_level_init(struct netif *netif)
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
    netif->flags = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP;

    g_rx_semaphore = xSemaphoreCreateBinary();
    if (g_rx_semaphore == NULL) {
        return ERR_MEM;
    }

    /* initialize MAC address in ethernet MAC */
    enet_mac_address_set(ENET_MAC_ADDRESS0, netif->hwaddr);

    /* initialize descriptors list: chain/ring mode */
    enet_desc_select_normal_mode();
    enet_descriptors_chain_init(ENET_DMA_TX);
    enet_descriptors_chain_init(ENET_DMA_RX);

    for (i = 0; i < ENET_RXBUF_NUM; i++) {
        enet_rx_desc_immediate_receive_complete_interrupt(&rxdesc_tab[i]);
    }

    if (xTaskCreate(ethernetif_input, "ETHERNETIF_INPUT", ETHERNETIF_INPUT_TASK_STACK_SIZE,
                    netif, ETHERNETIF_INPUT_TASK_PRIO, NULL) != pdPASS) {
        vSemaphoreDelete(g_rx_semaphore);
        g_rx_semaphore = NULL;
        return ERR_MEM;
    }

    /* The IRQ can use FreeRTOS APIs once the receive task and semaphore exist. */
    enet_interrupt_flag_clear(ENET_DMA_INT_FLAG_RS_CLR);
    enet_interrupt_flag_clear(ENET_DMA_INT_FLAG_NI_CLR);
    NVIC_ClearPendingIRQ(ENET_IRQn);
    enet_interrupt_enable(ENET_DMA_INT_NIE);
    enet_interrupt_enable(ENET_DMA_INT_RIE);
    nvic_irq_enable(ENET_IRQn, configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY, 0U);
    return ERR_OK;
}

/* With NO_SYS=0, lwIP calls linkoutput from its TCP/IP thread. */
static err_t low_level_output(struct netif *netif, struct pbuf *p)
{
    if (!netif_is_link_up(netif)) {
        return ERR_IF;
    }
    if (p->tot_len > ENET_TXBUF_SIZE) {
        return ERR_BUF;
    }
    if ((dma_current_txdesc->status & ENET_TDES0_DAV) != 0U) {
        return ERR_MEM;
    }
    __DMB();
    uint8_t *buffer = (uint8_t *)enet_desc_information_get(dma_current_txdesc,
                                                            TXDESC_BUFFER_1_ADDR);
    if (pbuf_copy_partial(p, buffer, p->tot_len, 0U) != p->tot_len) {
        return ERR_BUF;
    }
    __DMB();
    return ENET_NOCOPY_FRAME_TRANSMIT(p->tot_len) == SUCCESS ? ERR_OK : ERR_IF;
}

static struct pbuf *low_level_input(void)
{
    struct pbuf *p = NULL;
    const uint32_t frame_bits = ENET_RDES0_ERRS | ENET_RDES0_FDES | ENET_RDES0_LDES;

    /* The caller has confirmed that DMA released this descriptor. */
    __DMB();
    if ((dma_current_rxdesc->status & frame_bits) == (ENET_RDES0_FDES | ENET_RDES0_LDES)) {
        uint32_t len = enet_desc_information_get(dma_current_rxdesc, RXDESC_FRAME_LENGTH);
        if (len >= SIZEOF_ETH_HDR && len <= ENET_RXBUF_SIZE) {
            const void *buffer = (const void *)enet_desc_information_get(dma_current_rxdesc,
                                                                         RXDESC_BUFFER_1_ADDR);
            p = pbuf_alloc(PBUF_RAW, (u16_t)len, PBUF_POOL);
            if (p != NULL && pbuf_take(p, buffer, (u16_t)len) != ERR_OK) {
                pbuf_free(p);
                p = NULL;
            }
        }
    }
    __DMB();
    ENET_NOCOPY_FRAME_RECEIVE();
    return p;
}

static void ethernetif_input(void *arg)
{
    struct netif *netif = arg;

    for (;;) {
        xSemaphoreTake(g_rx_semaphore, LOWLEVEL_INPUT_WAITING_TIME);
        while ((dma_current_rxdesc->status & ENET_RDES0_DAV) == 0U) {
            struct pbuf *p = low_level_input();
            if (p != NULL && netif->input(p, netif) != ERR_OK) {
                pbuf_free(p);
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
    return low_level_init(netif);
}
