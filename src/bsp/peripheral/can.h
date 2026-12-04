#ifndef BSP_PERIPHERAL_CAN_H
#define BSP_PERIPHERAL_CAN_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 沿用旧工程的帧格式、帧类型和发送时的扩展帧 ID 标记。 */
#define STANDARD_FORMAT       0x00U
#define EXTENDED_FORMAT       0x01U
#define DATA_FRAME            0x00U
#define REMOTE_FRAME          0x01U
#define CAN_EXTENDED_FRAME_ID 0x80000000UL

#define MX_CAN_OK             0U
#define MX_CAN_ERROR          1U

/* SendFrame 自动选择空闲邮箱，MailBox 返回 1、2 或 4。
 * ReadFrame 的 Data 缓冲区应可容纳 8 字节，扩展帧 ID 通过 FrameFormat 区分。 */

/* 旧 CAN1 接口对应 GD32 CAN0（Rack CAN，接收 FIFO0）。 */
uint8_t MX_CAN1_Enable(void);
uint8_t MX_CAN1_Disable(void);
void MX_CAN1_EnableEvent(void);
void MX_CAN1_DisableEvent(void);
uint8_t MX_CAN1_SetAcceptanceAndMaskCode(void);
uint8_t MX_CAN1_ReadFrame(uint32_t *MessageID, uint8_t *FrameType, uint8_t *FrameFormat,
		uint8_t *Length, uint8_t *Data);
uint8_t MX_CAN1_SendFrame(uint8_t BufferNum, uint32_t MessageID, uint8_t FrameType,
		uint8_t Length, const uint8_t *Data, uint32_t *MailBox);

/* 旧 CAN2 接口对应 GD32 CAN1（内部 CAN，接收 FIFO1）。 */
uint8_t MX_CAN2_Enable(void);
uint8_t MX_CAN2_Disable(void);
void MX_CAN2_EnableEvent(void);
void MX_CAN2_DisableEvent(void);
uint8_t MX_CAN2_SetAcceptanceAndMaskCode(void);
uint8_t MX_CAN2_ReadFrame(uint32_t *MessageID, uint8_t *FrameType, uint8_t *FrameFormat,
		uint8_t *Length, uint8_t *Data);
uint8_t MX_CAN2_SendFrame(uint8_t BufferNum, uint32_t MessageID, uint8_t FrameType,
		uint8_t Length, const uint8_t *Data, uint32_t *MailBox);

/* 以下弱回调在中断中执行。接收回调应读取 FIFO，发送回调收到单个邮箱的位掩码。
 * 默认接收回调关闭本路接收通知，保留 FIFO 数据供轮询。 */
void MX_CAN1_RxFifo0MsgPendingCallback(void);
void MX_CAN2_RxFifo1MsgPendingCallback(void);
void MX_CAN1_TxMailboxCompleteCallback(uint32_t MailBox);
void MX_CAN2_TxMailboxCompleteCallback(uint32_t MailBox);

/* 由 EB 用户区中的硬件中断入口转发。 */
void MX_CAN1_TxIRQHandler(void);
void MX_CAN1_RxIRQHandler(void);
void MX_CAN2_TxIRQHandler(void);
void MX_CAN2_RxIRQHandler(void);

#ifdef __cplusplus
}
#endif
#endif /* BSP_PERIPHERAL_CAN_H */
