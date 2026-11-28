#ifndef BSP_BOARD_H
#define BSP_BOARD_H

#include <stdint.h>

extern volatile uint32_t g_reset_flags;

void bsp_board_capture_reset_flags(void);
void bsp_board_stop_boot_tick(void);
void bsp_board_configure_watchdog(void);

#endif
