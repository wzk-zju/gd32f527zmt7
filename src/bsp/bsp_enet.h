#ifndef BSP_ENET_H
#define BSP_ENET_H

#include "gd32f527_enet.h"

typedef enum {
    MSD_ENET_NOT_STARTED = 0,
    MSD_ENET_DMA_RESET_FAILED,
    MSD_ENET_PHY_ID_FAILED,
    MSD_ENET_PHY_CONFIG_FAILED,
    MSD_ENET_MAC_READY,
    MSD_ENET_NETIF_FAILED,
    MSD_ENET_LINK_DOWN,
    MSD_ENET_RUNNING
} bsp_enet_status_t;

extern volatile bsp_enet_status_t g_enet_status;
extern uint16_t g_enet_phy_addr;
ErrStatus bsp_lan8720_mac_init(enet_mediamode_enum media, enet_chksumconf_enum checksum,
                             enet_frmrecept_enum reception);
void bsp_lan8720_reset(void);
void bsp_lan8720_rx_irq_enable(void);
struct netif;
void bsp_lan8720_attach(struct netif *netif);

#endif
