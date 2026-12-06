#ifndef BSP_PERIPHERAL_TIMER_H
#define BSP_PERIPHERAL_TIMER_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 沿用 ST 的 FreeRTOS 统计钩子。调度器启动时启动 TIMER0，计数单位为 100 µs。 */
void configureTimerForRunTimeStats(void);
uint64_t getRunTimeCounterValue(void);

/* 沿用 ST TIM7 的编号，底层使用 GD32 TIMER6。
 * 每次启动都会重新计时，参数为 2 至 65536 个 50 µs 步长。 */
bool MX_TIM7_Start_IT(uint32_t Ticks50us);
void MX_TIM7_Stop_IT(void);
/* Modbus 设备层可覆盖此弱回调，在 TIMER6 中断中接收一次超时通知。 */
void MX_TIM7_PeriodElapsedCallback(void);

/* 由 EB 用户区的 TIMER0、TIMER1 和 TIMER6 更新中断入口转发。 */
void MX_TIM_IRQHandler(uint32_t Timer);

/* EB 完成外设初始化后，由 BSP 启动时基并准备 Modbus 中断。 */
void bsp_timebase_start(void);
uint32_t bsp_timebase_millis(void);
void bsp_modbus_timer_init(void);

/* ST 兼容时基。返回 TIMER1 启动以来的毫秒数，按 uint32_t 自然回绕。 */
uint32_t HAL_GetTick(void);
/* TIMER1 启动后可忙等待，等待期间须允许 TIMER1 更新中断执行。 */
void HAL_Delay(uint32_t Delay);

/* 兼容已有 BSP 调用方。运行统计只在调度器启动时初始化。 */
void bsp_runtime_timer_start(void);
uint64_t bsp_runtime_timer_ticks(void);
bool bsp_modbus_timer_start(uint32_t ticks_50us);
void bsp_modbus_timer_stop(void);
/* 默认转发到 MX_TIM7_PeriodElapsedCallback()，已有的强定义仍可覆盖。 */
void bsp_modbus_timer_expired_isr(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_PERIPHERAL_TIMER_H */
