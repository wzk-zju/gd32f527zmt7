#include "bsp_timer.h"
#include "gd32f527_timer.h"

#define TIMER16_COUNTS (UINT32_C(1) << 16)

static volatile uint64_t runtime_timer_base;
static volatile uint32_t timebase_millis;

static void timer_prepare_update_irq(uint32_t timer, IRQn_Type irq)
{
    timer_update_source_config(timer, TIMER_UPDATE_SRC_REGULAR);
    timer_interrupt_flag_clear(timer, TIMER_INT_FLAG_UP);
    NVIC_ClearPendingIRQ(irq);
    timer_interrupt_enable(timer, TIMER_INT_UP);
}

void bsp_runtime_timer_start(void)
{
    uint32_t interrupt_mask = __get_PRIMASK();
    __disable_irq();

    timer_disable(TIMER0);
    runtime_timer_base = 0U;
    timer_event_software_generate(TIMER0, TIMER_EVENT_SRC_UPG);
    timer_prepare_update_irq(TIMER0, TIMER0_UP_TIMER9_IRQn);
    timer_enable(TIMER0);

    __set_PRIMASK(interrupt_mask);
}

uint64_t bsp_runtime_timer_ticks(void)
{
    uint32_t interrupt_mask = __get_PRIMASK();
    __disable_irq();

    uint64_t base = runtime_timer_base;
    uint32_t count = timer_counter_read(TIMER0);
    /* FreeRTOS can sample while the overflow interrupt is masked. */
    if(SET == timer_flag_get(TIMER0, TIMER_FLAG_UP)) {
        base += TIMER16_COUNTS;
        count = timer_counter_read(TIMER0);
    }

    __set_PRIMASK(interrupt_mask);
    return base + count;
}

void configureTimerForRunTimeStats(void)
{
    bsp_runtime_timer_start();
}

uint64_t getRunTimeCounterValue(void)
{
    return bsp_runtime_timer_ticks();
}

static void runtime_timer_irq_handler(void)
{
    uint32_t interrupt_mask = __get_PRIMASK();
    __disable_irq();

    if(SET == timer_interrupt_flag_get(TIMER0, TIMER_INT_FLAG_UP)) {
        timer_interrupt_flag_clear(TIMER0, TIMER_INT_FLAG_UP);
        runtime_timer_base += TIMER16_COUNTS;
    }

    __set_PRIMASK(interrupt_mask);
}

void bsp_timebase_start(void)
{
    timer_prepare_update_irq(TIMER1, TIMER1_IRQn);
    timer_enable(TIMER1);
}

uint32_t bsp_timebase_millis(void)
{
    return timebase_millis;
}

uint32_t HAL_GetTick(void)
{
    return bsp_timebase_millis();
}

void HAL_Delay(uint32_t Delay)
{
    const uint32_t start = HAL_GetTick();
    uint32_t wait = Delay;

    /* 沿用 ST 的最短等待语义，补偿起点到下一个毫秒 tick 不足 1 ms 的情况。 */
    if(wait < UINT32_MAX) {
        ++wait;
    }

    while((HAL_GetTick() - start) < wait) {
        /* 无符号差值可跨越毫秒计数回绕。 */
    }
}

static void timebase_irq_handler(void)
{
    if(SET == timer_interrupt_flag_get(TIMER1, TIMER_INT_FLAG_UP)) {
        timer_interrupt_flag_clear(TIMER1, TIMER_INT_FLAG_UP);
        ++timebase_millis;
    }
}

void bsp_modbus_timer_init(void)
{
    timer_prepare_update_irq(TIMER6, TIMER6_IRQn);
}

bool MX_TIM7_Start_IT(uint32_t Ticks50us)
{
    if((Ticks50us < 2U) || (Ticks50us > TIMER16_COUNTS)) {
        return false;
    }

    uint32_t interrupt_mask = __get_PRIMASK();
    __disable_irq();

    timer_disable(TIMER6);
    timer_autoreload_value_config(TIMER6, Ticks50us - 1U);
    /* Reload ARR and restart both the counter and prescaler from zero. */
    timer_event_software_generate(TIMER6, TIMER_EVENT_SRC_UPG);
    timer_interrupt_flag_clear(TIMER6, TIMER_INT_FLAG_UP);
    NVIC_ClearPendingIRQ(TIMER6_IRQn);
    timer_enable(TIMER6);

    __set_PRIMASK(interrupt_mask);
    return true;
}

void MX_TIM7_Stop_IT(void)
{
    uint32_t interrupt_mask = __get_PRIMASK();
    __disable_irq();

    timer_disable(TIMER6);
    timer_interrupt_flag_clear(TIMER6, TIMER_INT_FLAG_UP);
    NVIC_ClearPendingIRQ(TIMER6_IRQn);

    __set_PRIMASK(interrupt_mask);
}

bool bsp_modbus_timer_start(uint32_t ticks_50us)
{
    return MX_TIM7_Start_IT(ticks_50us);
}

void bsp_modbus_timer_stop(void)
{
    MX_TIM7_Stop_IT();
}

__attribute__((weak)) void MX_TIM7_PeriodElapsedCallback(void)
{
}

__attribute__((weak)) void bsp_modbus_timer_expired_isr(void)
{
    MX_TIM7_PeriodElapsedCallback();
}

static void modbus_timer_irq_handler(void)
{
    if(SET == timer_interrupt_flag_get(TIMER6, TIMER_INT_FLAG_UP)) {
        timer_interrupt_flag_clear(TIMER6, TIMER_INT_FLAG_UP);
        bsp_modbus_timer_expired_isr();
    }
}

void MX_TIM_IRQHandler(uint32_t Timer)
{
    switch(Timer) {
    case TIMER0:
        runtime_timer_irq_handler();
        break;
    case TIMER1:
        timebase_irq_handler();
        break;
    case TIMER6:
        modbus_timer_irq_handler();
        break;
    default:
        break;
    }
}
