#include "bsp_board.h"
#include "gd32f527_init.h"

volatile uint32_t g_reset_flags;

void bsp_board_capture_reset_flags(void)
{
    g_reset_flags = RCU_RSTSCK & (RCU_RSTSCK_BORRSTF | RCU_RSTSCK_EPRSTF |
                    RCU_RSTSCK_PORRSTF | RCU_RSTSCK_SWRSTF | RCU_RSTSCK_FWDGTRSTF |
                    RCU_RSTSCK_WWDGTRSTF | RCU_RSTSCK_LPRSTF);
    rcu_all_reset_flag_clear();
}

void bsp_board_stop_boot_tick(void)
{
    /* EB enables SysTick during clock initialization; FreeRTOS starts its own tick. */
    SysTick->CTRL = 0U;
    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk;
}

void bsp_board_configure_watchdog(void)
{
    /* STWD100 /EN is active low. Debug starts with /EN high from EB's GPIO config. */
#if !defined(BCU_DEBUG_DISABLE_EXTERNAL_WATCHDOG)
    gpio_bit_reset(MCU_WDT_EN_D9_GPIO_PORT, MCU_WDT_EN_D9_PIN);
#endif
}
