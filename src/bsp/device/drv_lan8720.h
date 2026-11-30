#ifndef DRV_LAN8720_H
#define DRV_LAN8720_H

#include <stdbool.h>
#include "gd32f527.h"

typedef struct {
    bool speed_100m;
    bool full_duplex;
} drv_lan8720_link_t;

extern uint16_t g_enet_phy_addr;

/* Reset runs before FreeRTOS starts. Other calls require a configured MDC. */
void drv_lan8720_reset(void);
ErrStatus drv_lan8720_probe(void);
ErrStatus drv_lan8720_restart_autonegotiation(void);
ErrStatus drv_lan8720_read_link(drv_lan8720_link_t *link);

#endif
