/*
    \file  main.c
*/
/*
    Copyright (c) 2026, GigaDevice Semiconductor Inc.

    All rights reserved.

    Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this
       list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice,
       this list of conditions and the following disclaimer in the documentation
       and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors
       may be used to endorse or promote products derived from this software without
       specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
OF SUCH DAMAGE.
*/

#include "gd32f527.h"
#include "gd32f527_init.h"

/* External Includes*/

#include "netconf.h"
#include "lwip/tcp.h"
#include "lwip/timeouts.h"
#include "FreeRTOS.h"
#include "task.h"
/* user code [External Includes] begin */

/* user code [External Includes] end */

/* Private Type Definitions */
/* user code [Private Type Definitions] begin */

/* user code [Private Type Definitions] end */

/* Private Macros */
#define DEFAULT_TASK_PRIO   ( tskIDLE_PRIORITY + 1 )
/* user code [Private Macros] begin */

/* user code [Private Macros] end */

/* Private Constants */
/* user code [Private Constants] begin */

/* user code [Private Constants] end */

/* Private Variables */
__IO uint32_t g_localtime = 0;
/* user code [Private Variables] begin */

volatile uint32_t g_reset_flags;
volatile msd_enet_status_t g_enet_status;

/* user code [Private Variables] end */

/* Private Function Declaration */
static void default_task(void *pvParameters);
/* user code [Private Function Declaration] begin */

/* user code [Private Function Declaration] end */

/* Extern Variables */
/* user code [Extern Variables] begin */

/* user code [Extern Variables] end */

/*!
    \brief      main function
    \param[in]  none
    \param[out] none
    \retval     none
*/
int main(void)
{
    /* user code [local 0] begin */

    g_reset_flags = RCU_RSTSCK & (RCU_RSTSCK_BORRSTF | RCU_RSTSCK_EPRSTF |
                    RCU_RSTSCK_PORRSTF | RCU_RSTSCK_SWRSTF | RCU_RSTSCK_FWDGTRSTF |
                    RCU_RSTSCK_WWDGTRSTF | RCU_RSTSCK_LPRSTF);
    rcu_all_reset_flag_clear();
    /* user code [local 0] end */

    msd_system_init();
    msd_clock_init();

    /* user code [local 1] begin */

    /* user code [local 1] end */

    msd_gpio_init();
    msd_adc0_init();
    msd_adc2_init();
    msd_can0_init();
    msd_can1_init();
    g_enet_status = msd_enet_init();
    msd_i2c0_init();
    msd_i2c1_init();
    msd_spi0_init();
    msd_spi1_init();
    msd_spi2_init();
    msd_usart0_init();
    msd_usart1_init();


    if (xTaskCreate(default_task, "default", configMINIMAL_STACK_SIZE * 2,
                    NULL, DEFAULT_TASK_PRIO, NULL) != pdPASS) {
        if (g_enet_status == MSD_ENET_MAC_READY) {
            g_enet_status = MSD_ENET_NETIF_FAILED;
        }
    }

    /* start scheduler */
    vTaskStartScheduler();
    /* user code [local 2] begin */

    /* user code [local 2] end */

    while(1){
        /* user code [local 3] begin */

        /* user code [local 3] end */
    }
}

/* user code [Public Functions Implementations] begin */

/* user code [Public Functions Implementations] end */

/*!
    \brief      default task
    \param[in]  pvParameters not used
    \param[out] none
    \retval     none
*/
static void default_task(void *pvParameters)
{
    if (g_enet_status == MSD_ENET_MAC_READY) {
        lwip_stack_init();
    }

    /* user code [local 4] begin */

    vTaskDelete(NULL);

    /* user code [local 4] end */
}
/* user code [Private Function Implementations] begin */

/* user code [Private Function Implementations] end */
