#ifndef BSP_PERIPHERAL_SPI_H
#define BSP_PERIPHERAL_SPI_H

#include <stdbool.h>
#include <stdint.h>
#include "gd32f527_spi.h"
#include "gd32f527_dma.h"
#include "hal_compat.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    MX_SPI_BUS_0 = 0,
    MX_SPI_BUS_1,
    MX_SPI_BUS_2,
    MX_SPI_BUS_COUNT
} eMxSpi_BusType;

typedef enum
{
    HAL_SPI_STATE_RESET      = 0x00U,
    HAL_SPI_STATE_READY      = 0x01U,
    HAL_SPI_STATE_BUSY       = 0x02U,
    HAL_SPI_STATE_BUSY_TX    = 0x03U,
    HAL_SPI_STATE_BUSY_RX    = 0x04U,
    HAL_SPI_STATE_BUSY_TX_RX = 0x05U,
    HAL_SPI_STATE_ERROR      = 0x06U
} HAL_SPI_StateTypeDef;

#define HAL_SPI_ERROR_NONE  0x00U
#define HAL_SPI_ERROR_MODF  0x01U
#define HAL_SPI_ERROR_CRC   0x02U
#define HAL_SPI_ERROR_OVR   0x04U
#define HAL_SPI_ERROR_FRE   0x08U
#define HAL_SPI_ERROR_DMA   0x10U

typedef struct
{
    uint32_t Instance;
    volatile HAL_SPI_StateTypeDef State;
    volatile uint32_t ErrorCode;
} SPI_HandleTypeDef;

extern SPI_HandleTypeDef hspi1; /* 对应 GD32 SPI0 */
extern SPI_HandleTypeDef hspi2; /* 对应 GD32 SPI1 */
extern SPI_HandleTypeDef hspi3; /* 对应 GD32 SPI2 */

/* 与上层 STM32 HAL 调用完全一致的接口 */
HAL_StatusTypeDef HAL_SPI_Transmit_DMA(SPI_HandleTypeDef *hspi, uint8_t *pData, uint16_t Size);
HAL_StatusTypeDef HAL_SPI_Receive_DMA(SPI_HandleTypeDef *hspi, uint8_t *pData, uint16_t Size);
HAL_StatusTypeDef HAL_SPI_TransmitReceive_DMA(SPI_HandleTypeDef *hspi, uint8_t *pTxData, uint8_t *pRxData, uint16_t Size);
HAL_SPI_StateTypeDef HAL_SPI_GetState(const SPI_HandleTypeDef *hspi);

/* 弱定义回调函数（上层重写以释放对应同步信号量） */
void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi);
void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef *hspi);
void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi);
void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *hspi);

/* 中断入口（由 SPI 错误中断和 RX/TX DMA 中断共同调用） */
void MX_SPI_IRQHandler(eMxSpi_BusType Bus);
void HAL_SPI_IRQHandler(SPI_HandleTypeDef *hspi);

#ifdef __cplusplus
}
#endif
#endif /* BSP_PERIPHERAL_SPI_H */