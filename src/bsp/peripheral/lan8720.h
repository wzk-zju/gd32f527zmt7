#ifndef BSP_LAN8720_H
#define BSP_LAN8720_H

#include "gd32f527_enet.h"

#define LAN8720_REG_ID1          2U
#define LAN8720_REG_ID2          3U
#define LAN8720_REG_ANAR         4U
#define LAN8720_REG_ANLPAR       5U
#define LAN8720_REG_ANER         6U
#define LAN8720_REG_MCR          17U
#define LAN8720_REG_SM           18U
#define LAN8720_REG_SECR         26U
#define LAN8720_REG_CSIR         27U
#define LAN8720_REG_ISR          29U
#define LAN8720_REG_IMR          30U
#define LAN8720_REG_SR           31U

void LAN8720_HardwareReset(void);
ErrStatus LAN8720_ENET_Init(enet_mediamode_enum media, enet_chksumconf_enum checksum,
                            enet_frmrecept_enum reception);
ErrStatus LAN8720_ReadRegister(uint16_t reg, uint16_t *value);
ErrStatus LAN8720_WriteRegister(uint16_t reg, uint16_t value);
ErrStatus LAN8720_ReadLinkMode(uint32_t *mac_mode);

#endif
