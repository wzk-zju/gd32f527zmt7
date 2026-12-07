#ifndef BSP_PERIPHERAL_USART_H
#define BSP_PERIPHERAL_USART_H

#include <stdint.h>
#include "gd32f527_usart.h"
#include "hal_compat.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct BSP_UART_DMA_Handle DMA_HandleTypeDef;

typedef struct
{
    uint32_t Instance;
    DMA_HandleTypeDef *hdmarx;
    DMA_HandleTypeDef *hdmatx;
    volatile uint32_t ErrorCode;
} UART_HandleTypeDef;

#define HAL_UART_ERROR_NONE 0x00U
#define HAL_UART_ERROR_PE   0x01U
#define HAL_UART_ERROR_NE   0x02U
#define HAL_UART_ERROR_FE   0x04U
#define HAL_UART_ERROR_ORE  0x08U
#define HAL_UART_ERROR_DMA  0x10U

#define UART_FLAG_ORE       USART_STAT0_ORERR

extern UART_HandleTypeDef huart1; /* 对应 GD32 USART0 (AFE BQ79718) */
extern UART_HandleTypeDef huart6; /* 对应 GD32 USART5 (外部 RS-485) */

/* 与上层 STM32 HAL 调用完全一致的接口 */
HAL_StatusTypeDef HAL_UART_Init(UART_HandleTypeDef *huart);
HAL_StatusTypeDef HAL_UART_DeInit(UART_HandleTypeDef *huart);
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *huart, const uint8_t *pData, uint16_t Size, uint32_t Timeout);
HAL_StatusTypeDef HAL_UART_Receive_DMA(UART_HandleTypeDef *huart, uint8_t *pData, uint16_t Size);
HAL_StatusTypeDef HAL_UART_Transmit_DMA(UART_HandleTypeDef *huart, const uint8_t *pData, uint16_t Size);
HAL_StatusTypeDef HAL_UART_AbortReceive(UART_HandleTypeDef *huart);

HAL_StatusTypeDef HAL_DMA_Init(DMA_HandleTypeDef *hdma);
HAL_StatusTypeDef HAL_DMA_DeInit(DMA_HandleTypeDef *hdma);
uint32_t HAL_DMA_GetCounter(const DMA_HandleTypeDef *hdma);
void HAL_UART_ClearFlag(UART_HandleTypeDef *huart, uint32_t Flag);

#define __HAL_DMA_GET_COUNTER(__HANDLE__)          HAL_DMA_GetCounter(__HANDLE__)
#define __HAL_UART_CLEAR_FLAG(__HANDLE__, __FLAG__) HAL_UART_ClearFlag((__HANDLE__), (__FLAG__))

/* 弱定义回调（在你的业务文件中重写，例如释放 uart1_RxCbkSemaphore） */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart);
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart);

/* 供中断向量表调用的转发入口 */
void MX_USART_IRQHandler(uint32_t Usart);
void MX_USART_RxDMA_IRQHandler(uint32_t Usart);
void MX_USART_TxDMA_IRQHandler(uint32_t Usart);

#ifdef __cplusplus
}
#endif
#endif /* BSP_PERIPHERAL_USART_H */