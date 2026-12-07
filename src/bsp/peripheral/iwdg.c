#include "iwdg.h"
#include "bsp_timer.h"
#include "gd32f527_fwdgt.h"
#include "gd32f527_rcu.h"

/* 使用 TIMER1 的两个毫秒刻度，确保两次写入之间至少经过一个完整毫秒。 */
#define IWDG_RELOAD_INTERVAL_MS  2U

static bool iwdg_started;
static uint32_t iwdg_last_reload_ms;

bool MX_IWDG_Init(void)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();

    /* EB 的配置函数没有返回状态，启动前检查时钟和寄存器回读值。 */
    if(!iwdg_started && (SET == rcu_flag_get(RCU_FLAG_IRC32KSTB)) &&
       (0U == (FWDGT_STAT & (FWDGT_STAT_PUD | FWDGT_STAT_RUD))) &&
       (FWDGT_PSC_DIV64 == (FWDGT_PSC & FWDGT_PSC_PSC)) &&
       (4095U == (FWDGT_RLD & FWDGT_RLD_RLD))) {
        fwdgt_enable();
        fwdgt_counter_reload();
        iwdg_last_reload_ms = bsp_timebase_millis();
        iwdg_started = true;
    }

    const bool started = iwdg_started;
    __set_PRIMASK(mask);
    return started;
}

void MX_IWDG_ReloadCounter(void)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();

    const uint32_t now = bsp_timebase_millis();
    if(iwdg_started && ((now - iwdg_last_reload_ms) >= IWDG_RELOAD_INTERVAL_MS)) {
        fwdgt_counter_reload();
        iwdg_last_reload_ms = now;
    }

    __set_PRIMASK(mask);
}
