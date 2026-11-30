#ifndef BSP_PORT_H
#define BSP_PORT_H

/* Keep the SDK/lwIP headers intact. FreeRTOS sys_arch.h owns sys_prot_t. */
#define sys_prot_t gd32_unused_sys_prot_t
#include "../../MiddleWares/Third_Party/lwip-2.2.1/port/GD32F5xx/arch/cc.h"
#undef sys_prot_t

#include "gd32f527.h"

/* LAN8720 uses the LAN8700 status-register layout. The module straps PHYAD0. */
extern uint16_t g_enet_phy_addr;
#undef PHY_ADDRESS
#define PHY_ADDRESS g_enet_phy_addr
#undef PHY_SR
#define PHY_SR 31U
#undef PHY_SPEED_STATUS
#define PHY_SPEED_STATUS ((uint16_t)0x0004U)
#undef PHY_DUPLEX_STATUS
#define PHY_DUPLEX_STATUS ((uint16_t)0x0010U)

#endif
