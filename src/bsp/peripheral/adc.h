#ifndef BSP_PERIPHERAL_ADC_H
#define BSP_PERIPHERAL_ADC_H

#include <stdint.h>
#include "gd32f527_adc.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MX_ADC_OK     0U
#define MX_ADC_ERROR  1U
#define MX_ADC_BUSY   2U

/* EB 初始化后在普通代码中调用，显式启动 ADC0 或 ADC2 的循环 DMA 采样。
 * Length 是 uint16_t 样本数。ADC0 必须为 2 的倍数，ADC2 必须为 12 的倍数。
 * pData 须位于 DMA 可访问的内存，从启动到停止期间保持有效。 */
uint8_t MX_ADC_Start_DMA(uint32_t Adc, uint16_t *pData, uint16_t Length);

/* 停止 ADC 转换和 DMA，成功返回后可以回收采样缓冲区。 */
uint8_t MX_ADC_Stop_DMA(uint32_t Adc);

/* 由 EB 用户区的 ADC 溢出中断和对应 DMA 中断转发。 */
void MX_ADC_IRQHandler(uint32_t Adc);

/* 对应旧工程的 HAL_ADC_ConvCpltCallback。每填满一轮缓冲区就在中断中通知。
 * Adc 为 GD32 的 ADC0 或 ADC2。循环 DMA 会继续刷新缓冲区。 */
void MX_ADC_ConvCpltCallback(uint32_t Adc);

/* 数据溢出或 DMA 出错时，驱动先停止本路采样，再在中断中通知上层。 */
void MX_ADC_ErrorCallback(uint32_t Adc);

#ifdef __cplusplus
}
#endif
#endif /* BSP_PERIPHERAL_ADC_H */
