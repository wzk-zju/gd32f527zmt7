#include "bsp_board.h"
#include "gd32f527_init.h"

void bsp_board_stop_boot_tick(void)
{
    /* EB enables SysTick during clock initialization; FreeRTOS starts its own tick. */
    SysTick->CTRL = 0U;
    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk;
}

/* No console driver has been requested. Keep the SDK weak I/O hooks callable.
   A future board console can override these weak definitions. */
__attribute__((weak)) int __io_putchar(int ch) { return ch; }
__attribute__((weak)) int __io_getchar(void) { return -1; }
