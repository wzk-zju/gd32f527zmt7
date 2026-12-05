#ifndef __ETHERNETIF_H__
#define __ETHERNETIF_H__

/* External Includes*/
#include "lwip/err.h"
#include "lwip/netif.h"
#include "lwip/opt.h"
#include "lwip/def.h"
#include "lwip/mem.h"
#include "lwip/pbuf.h"
#include "lwip/timeouts.h"
#include "netif/etharp.h"
#include "err.h"
#include "ethernetif.h"

#include "main.h"
#include "gd32f527_enet.h"
#include <string.h>
#include "semphr.h"
#include "FreeRTOS.h"
/* user code [External Includes] begin */

/* user code [External Includes] end */

/* Private Type Definitions */
/* user code [Private Type Definitions] begin */

/* user code [Private Type Definitions] end */

/* Shared Macros */
/* user code [Shared Macros] begin */

/* user code [Shared Macros] end */

/* External Constants  */
/* user code [External Constants] begin */

/* user code [External Constants] end */

/* External Variables */
extern xSemaphoreHandle g_rx_semaphore;
/* user code [External Variables] begin */

/* user code [External Variables] end */

err_t ethernetif_init(struct netif *netif);
void ethernetif_input( void * pvParameters );

/* user code [Public Functions] begin */
void ethernetif_set_link(void *argument);
void ethernetif_notify_conn_changed(struct netif *netif);
err_t ethernetif_PHY_Reset(void);
void ethernetif_get_PHY_BCR(uint32_t *value);
void ethernetif_get_PHY_BSR(uint32_t *value);
void ethernetif_get_PHY_SR(uint32_t *value);
void ethernetif_get_PHY_ID1(uint32_t *value);
void ethernetif_get_PHY_ID2(uint32_t *value);
void ethernetif_get_PHY_ANAR(uint32_t *value);
void ethernetif_get_PHY_ANLR(uint32_t *value);
void ethernetif_get_PHY_ANER(uint32_t *value);
void ethernetif_get_PHY_MCR(uint32_t *value);
void ethernetif_get_PHY_SM(uint32_t *value);
void ethernetif_get_PHY_SECR(uint32_t *value);
void ethernetif_get_PHY_CSIR(uint32_t *value);
void ethernetif_get_PHY_ISR(uint32_t *value);
void ethernetif_get_PHY_IMR(uint32_t *value);
void ethernetif_get_netif_flags(uint32_t *value);
/* user code [Public Functions] end */

#endif /* __ETHERNETIF_H__ */
