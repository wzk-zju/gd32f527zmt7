#ifndef BSP_PERIPHERAL_USART_H
#define BSP_PERIPHERAL_USART_H

#include <stdint.h>
#include "gd32f527_usart.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MX_USART_OK     0U
#define MX_USART_ERROR  1U
#define MX_USART_BUSY   2U

typedef enum
{
	MX_USART_RX_ERROR,
	MX_USART_RX_DMA_ERROR,
	MX_USART_TX_DMA_ERROR
}eMxUsart_ErrorType;

/* 在 EB 初始化后提交定长收发，返回值表示是否提交成功。
 * USART1 使用中断，USART0 和 USART5 使用单次 DMA。缓冲区须保留至回调或取消接收。
 * DMA 缓冲区须位于 DMA 可访问的内存。RS-485 方向由驱动在发送期间控制。 */
uint8_t MX_USART_Receive_IT(uint32_t Usart, uint8_t *pData, uint16_t Length);
uint8_t MX_USART_Transmit_IT(uint32_t Usart, const uint8_t *pData, uint16_t Length);
uint8_t MX_USART_Receive_DMA(uint32_t Usart, uint8_t *pData, uint16_t Length);
uint8_t MX_USART_Transmit_DMA(uint32_t Usart, const uint8_t *pData, uint16_t Length);

/* 取消当前接收并丢弃未读字节，供上层超时后重新提交。 */
uint8_t MX_USART_AbortReceive(uint32_t Usart);

/* 由 EB 用户区中的 USART、DMA 中断入口转发。 */
void MX_USART_IRQHandler(uint32_t Usart);
void MX_USART_RxDMA_IRQHandler(uint32_t Usart);
void MX_USART_TxDMA_IRQHandler(uint32_t Usart);

/* 可由上层覆盖的弱回调，均从中断中调用。Usart 用于区分外设。 */
void MX_USART_RxCpltCallback(uint32_t Usart);
void MX_USART_TxCpltCallback(uint32_t Usart);
void MX_USART_ErrorCallback(uint32_t Usart, eMxUsart_ErrorType Error);

#ifdef __cplusplus
}
#endif
#endif /* BSP_PERIPHERAL_USART_H */
