#ifndef BSP_PERIPHERAL_SPI_H
#define BSP_PERIPHERAL_SPI_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 保留旧设备驱动使用的状态类型和值，底层由 GD32 标准库实现。 */
typedef enum
{
	HAL_OK = 0,
	HAL_ERROR,
	HAL_BUSY,
	HAL_TIMEOUT
}HAL_StatusTypeDef;

typedef enum
{
	MX_SPI_BUS_0,
	MX_SPI_BUS_1,
	MX_SPI_BUS_2,
	MX_SPI_BUS_COUNT
}eMxSpi_BusType;

typedef void (*MxSpi_SelectType)(bool Select);

/* 准备指定总线的互斥锁和 DMA 通知，外设和 DMA 映射由 EB 初始化。 */
void MX_SPI_Init(eMxSpi_BusType Bus);

/* 从任务提交，同一总线的片选和传输由同一把锁保护。
 * Timeout 单位为毫秒，从片选有效后开始计算，UINT32_MAX 表示持续等待。
 * DMA 收发要求两个缓冲区都可被 DMA 访问，轮询收发可省略一侧缓冲区。 */
HAL_StatusTypeDef MX_SPI_Transfer(eMxSpi_BusType Bus, MxSpi_SelectType Select,
		uint8_t *pTxData, uint8_t *pRxData, uint16_t Size, uint32_t Timeout, bool UseDma);

/* 由该总线的 SPI 错误中断和 DMA 收发中断共同调用。 */
void MX_SPI_IRQHandler(eMxSpi_BusType Bus);

#ifdef __cplusplus
}
#endif
#endif /* BSP_PERIPHERAL_SPI_H */
