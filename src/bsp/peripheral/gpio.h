/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef BSP_PERIPHERAL_GPIO_H
#define BSP_PERIPHERAL_GPIO_H
#ifdef __cplusplus
 extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>
#include "IoIf_Type.h"

void MX_RS485_DIR_DoOut(eDoIf_LevelType level);
void MX_IntRS485_DIR_DoOut(eDoIf_LevelType level);
void MX_EEPROM_WP_DoOut(eDoIf_LevelType level);
void MX_HV_COM_POW_DoOut(eDoIf_LevelType level);
void MX_HV_CS_DoOut(eDoIf_LevelType level);
void MX_FLASH_CS_DoOut(eDoIf_LevelType level);
void MX_ISO_CS_DoOut(eDoIf_LevelType level);
void MX_ISO_N_CTRL_DoOut(eDoIf_LevelType level);
void MX_ISO_P_CTRL_DoOut(eDoIf_LevelType level);
void MX_AFE_CS1_DoOut(eDoIf_LevelType level);
void MX_AFE_CS2_DoOut(eDoIf_LevelType level);
void MX_Local_AddrDo(eDoIf_LevelType level);
void MX_Rack_AddrDo(eDoIf_LevelType level);
uint16_t MX_Rack_AddrDi(void);

#ifdef __cplusplus
}
#endif
#endif /* BSP_PERIPHERAL_GPIO_H */
