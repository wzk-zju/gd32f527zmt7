/* Includes ------------------------------------------------------------------*/
#include "gpio.h"
#include "gd32f527_init.h"

void MX_RS485_DIR_DoOut(eDoIf_LevelType level)
{
	if(DO_LEVEL_LOW == level)
	{
		 gpio_bit_reset(MCU_RS485_2ROE_C8_GPIO_PORT, MCU_RS485_2ROE_C8_PIN);
	}else if (DO_LEVEL_HIGH == level)
	{
		 gpio_bit_set(MCU_RS485_2ROE_C8_GPIO_PORT, MCU_RS485_2ROE_C8_PIN);
	}else{
		/* do nothing */
	}
}

void MX_IntRS485_DIR_DoOut(eDoIf_LevelType level)
{
	if(DO_LEVEL_LOW == level)
	{
		 gpio_bit_reset(INTRS485_DIR_D7_GPIO_PORT, INTRS485_DIR_D7_PIN);
	}else if (DO_LEVEL_HIGH == level)
	{
		 gpio_bit_set(INTRS485_DIR_D7_GPIO_PORT, INTRS485_DIR_D7_PIN);
	}else{
		/* do nothing */
	}
}


void MX_EEPROM_WP_DoOut(eDoIf_LevelType level)
{
	if(DO_LEVEL_LOW == level)
	{
		 gpio_bit_reset(EEP_WP_B11_GPIO_PORT, EEP_WP_B11_PIN);
	}else if (DO_LEVEL_HIGH == level)
	{
		 gpio_bit_set(EEP_WP_B11_GPIO_PORT, EEP_WP_B11_PIN);
	}else{
		/* do nothing */
	}
}

void MX_HV_COM_POW_DoOut(eDoIf_LevelType level)
{
	if(DO_LEVEL_LOW == level)
	{
		 gpio_bit_reset(MCU_HV_EN_E8_GPIO_PORT, MCU_HV_EN_E8_PIN);
	}else if (DO_LEVEL_HIGH == level)
	{
		 gpio_bit_set(MCU_HV_EN_E8_GPIO_PORT, MCU_HV_EN_E8_PIN);
	}else{
		/* do nothing */
	}
}

void MX_HV_CS_DoOut(eDoIf_LevelType level)
{
	if(DO_LEVEL_LOW == level)
	{
		 gpio_bit_reset(MCU_HV_SPI_CS_A15_GPIO_PORT, MCU_HV_SPI_CS_A15_PIN);
	}else if (DO_LEVEL_HIGH == level)
	{
		 gpio_bit_set(MCU_HV_SPI_CS_A15_GPIO_PORT, MCU_HV_SPI_CS_A15_PIN);
	}else{
		/* do nothing */
	}
}

void MX_AFE_CS1_DoOut(eDoIf_LevelType level)
{
	if(DO_LEVEL_LOW == level)
	{
		 gpio_bit_reset(MCU_AFE_CS1_E11_GPIO_PORT, MCU_AFE_CS1_E11_PIN);
	}else if (DO_LEVEL_HIGH == level)
	{
		 gpio_bit_set(MCU_AFE_CS1_E11_GPIO_PORT, MCU_AFE_CS1_E11_PIN);
	}else{
		/* do nothing */
	}
}

void MX_AFE_CS2_DoOut(eDoIf_LevelType level)
{
	if(DO_LEVEL_LOW == level)
	{
		 gpio_bit_reset(MCU_AFE_CS2_E10_GPIO_PORT, MCU_AFE_CS2_E10_PIN);
	}else if (DO_LEVEL_HIGH == level)
	{
		 gpio_bit_set(MCU_AFE_CS2_E10_GPIO_PORT, MCU_AFE_CS2_E10_PIN);
	}else{
		/* do nothing */
	}
}

void MX_FLASH_CS_DoOut(eDoIf_LevelType level)
{
	if(DO_LEVEL_LOW == level)
	{
		 gpio_bit_reset(MCU_Flash_CS_D8_GPIO_PORT, MCU_Flash_CS_D8_PIN);
	}else if (DO_LEVEL_HIGH == level)
	{
		 gpio_bit_set(MCU_Flash_CS_D8_GPIO_PORT, MCU_Flash_CS_D8_PIN);
	}else{
		/* do nothing */
	}
}

void MX_ISO_CS_DoOut(eDoIf_LevelType level)
{
	if(DO_LEVEL_LOW == level)
	{
		 gpio_bit_reset(MCU_IsoSPI_SEL_E15_GPIO_PORT, MCU_IsoSPI_SEL_E15_PIN);
	}else if (DO_LEVEL_HIGH == level)
	{
		 gpio_bit_set(MCU_IsoSPI_SEL_E15_GPIO_PORT, MCU_IsoSPI_SEL_E15_PIN);
	}else{
		/* do nothing */
	}
}


void MX_ISO_N_CTRL_DoOut(eDoIf_LevelType level)
{
	if(DO_LEVEL_LOW == level)
	{
		 gpio_bit_reset(MCU_NEGMOS_CTRL_G12_GPIO_PORT, MCU_NEGMOS_CTRL_G12_PIN);
	}else if (DO_LEVEL_HIGH == level)
	{
		 gpio_bit_set(MCU_NEGMOS_CTRL_G12_GPIO_PORT, MCU_NEGMOS_CTRL_G12_PIN);
	}else{
		/* do nothing */
	}
}

void MX_ISO_P_CTRL_DoOut(eDoIf_LevelType level)
{
	if(DO_LEVEL_LOW == level)
	{
		 gpio_bit_reset(MCU_POSMOS_CTRL_G10_GPIO_PORT, MCU_POSMOS_CTRL_G10_PIN);
	}else if (DO_LEVEL_HIGH == level)
	{
		 gpio_bit_set(MCU_POSMOS_CTRL_G10_GPIO_PORT, MCU_POSMOS_CTRL_G10_PIN);
	}else{
		/* do nothing */
	}
}

void MX_Local_AddrDo(eDoIf_LevelType level)
{
	if(DO_LEVEL_LOW == level)
	{
		 gpio_bit_reset(MCU_ADDR_DO_A9_GPIO_PORT, MCU_ADDR_DO_A9_PIN);
	}else if (DO_LEVEL_HIGH == level)
	{
		 gpio_bit_set(MCU_ADDR_DO_A9_GPIO_PORT, MCU_ADDR_DO_A9_PIN);
	}else{
		/* do nothing */
	}
}

void MX_Rack_AddrDo(eDoIf_LevelType level)
{
	/* Rack and local address outputs share PA9 on this board. */
	if(DO_LEVEL_LOW == level)
	{
		 gpio_bit_reset(MCU_ADDR_DO_A9_GPIO_PORT, MCU_ADDR_DO_A9_PIN);
	}else if (DO_LEVEL_HIGH == level)
	{
		 gpio_bit_set(MCU_ADDR_DO_A9_GPIO_PORT, MCU_ADDR_DO_A9_PIN);
	}else{
		/* do nothing */
	}
}

uint16_t MX_Rack_AddrDi(void)
{
	return gpio_input_bit_get(MCU_DI_ADDR_F14_GPIO_PORT, MCU_DI_ADDR_F14_PIN);
}
