#ifndef BSP_ETHERNETIF_H
#define BSP_ETHERNETIF_H

#include <stdint.h>
#include "lwip/err.h"

typedef struct {
    uint8_t mac_address[6];
} bsp_ethernetif_config_t;

struct netif;
err_t bsp_ethernetif_init(struct netif *netif);

#endif
