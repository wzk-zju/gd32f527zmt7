/* Includes ------------------------------------------------------------------*/
#include "can.h"
#include "gd32f527_init.h"
#include <stdbool.h>
#include <string.h>

#define CAN_STANDARD_FRAME_MAX_ID  0x07FFU
#define CAN_EXTENDED_FRAME_MAX_ID  0x1FFFFFFFUL
#define CAN_MAX_DATA_LEN           8U

/* 使用 EB 配置的过滤器分界。全零掩码接收所有标准帧和扩展帧。 */
static void CAN_SetAcceptanceAndMaskCode(uint8_t Bank, uint8_t Fifo)
{
	can_filter_parameter_struct Filter = {0};
	Filter.filter_number = Bank;
	Filter.filter_fifo_number = Fifo;
	Filter.filter_mode = CAN_FILTERMODE_MASK;
	Filter.filter_bits = CAN_FILTERBITS_32BIT;
	Filter.filter_enable = ENABLE;

	/* 两路 CAN 共用过滤器寄存器，保护整次配置。 */
	uint32_t Mask = __get_PRIMASK();
	__disable_irq();
	can_filter_init(&Filter);
	__set_PRIMASK(Mask);
}

/* 校验旧接口的 ID、帧类型和 DLC，提交一帧经典 CAN。 */
static uint8_t CAN_SendFrame(uint32_t Can, uint32_t MessageID, uint8_t FrameType,
		uint8_t Length, const uint8_t *Data, uint32_t *MailBox)
{
	bool Extended = (0U != (MessageID & CAN_EXTENDED_FRAME_ID));
	uint32_t Id = MessageID & ~CAN_EXTENDED_FRAME_ID;
	if((Id > (Extended ? CAN_EXTENDED_FRAME_MAX_ID : CAN_STANDARD_FRAME_MAX_ID)) ||
			(Length > CAN_MAX_DATA_LEN) || (FrameType > REMOTE_FRAME) ||
			(NULL == MailBox) || ((DATA_FRAME == FrameType) && (0U != Length) && (NULL == Data)))
	{
		return MX_CAN_ERROR;
	}

	can_transmit_message_struct Message = {0};
	if(Extended)
	{
		Message.tx_efid = Id;
		Message.tx_ff = CAN_FF_EXTENDED;
	}else{
		Message.tx_sfid = Id;
		Message.tx_ff = CAN_FF_STANDARD;
	}
	Message.tx_ft = (DATA_FRAME == FrameType) ? CAN_FT_DATA : CAN_FT_REMOTE;
	Message.tx_dlen = Length;
	Message.fd_flag = CAN_FDF_CLASSIC;
	if((DATA_FRAME == FrameType) && (0U != Length))
	{
		memcpy(Message.tx_data, Data, Length);
	}

	/* 任务和发送完成回调都可能提交新帧，选择及写入邮箱时保持原子性。 */
	uint32_t Mask = __get_PRIMASK();
	__disable_irq();
	uint8_t Index = can_message_transmit(Can, &Message);
	if(CAN_NOMAILBOX != Index)
	{
		*MailBox = 1UL << Index;
	}
	__set_PRIMASK(Mask);
	return (CAN_NOMAILBOX == Index) ? MX_CAN_ERROR : MX_CAN_OK;
}

/* 从指定 FIFO 取出一帧，返回原始 ID 和独立的帧格式字段。 */
static uint8_t CAN_ReadFrame(uint32_t Can, uint8_t Fifo, uint32_t *MessageID,
		uint8_t *FrameType, uint8_t *FrameFormat, uint8_t *Length, uint8_t *Data)
{
	if((NULL == MessageID) || (NULL == FrameType) || (NULL == FrameFormat) ||
			(NULL == Length) || (NULL == Data))
	{
		return MX_CAN_ERROR;
	}

	can_receive_message_struct Message = {0};
	uint32_t Mask = __get_PRIMASK();
	__disable_irq();
	if(0U == can_receive_message_length_get(Can, Fifo))
	{
		__set_PRIMASK(Mask);
		return MX_CAN_ERROR;
	}
	/* 旧接口只接收经典 CAN 帧。先释放 FD 帧，再由上层处理返回值。 */
	if(0U != (CAN_RFIFOMP(Can, Fifo) & CAN_RFIFOMP_FDF))
	{
		can_fifo_release(Can, Fifo);
		__set_PRIMASK(Mask);
		return MX_CAN_ERROR;
	}
	can_message_receive(Can, Fifo, &Message);
	__set_PRIMASK(Mask);
	if(Message.rx_dlen > CAN_MAX_DATA_LEN)
	{
		return MX_CAN_ERROR;
	}

	if(CAN_FF_STANDARD == Message.rx_ff)
	{
		*MessageID = Message.rx_sfid;
		*FrameFormat = STANDARD_FORMAT;
	}else{
		*MessageID = Message.rx_efid;
		*FrameFormat = EXTENDED_FORMAT;
	}
	*FrameType = (CAN_FT_DATA == Message.rx_ft) ? DATA_FRAME : REMOTE_FRAME;
	*Length = Message.rx_dlen;
	if(DATA_FRAME == *FrameType)
	{
		memcpy(Data, Message.rx_data, *Length);
	}
	return MX_CAN_OK;
}

/* 旧 CAN1 对应新版 CAN0（Rack CAN）。 */
uint8_t MX_CAN1_Enable(void)
{
	return (SUCCESS == can_working_mode_set(CAN0, CAN_MODE_NORMAL)) ? MX_CAN_OK : MX_CAN_ERROR;
}

uint8_t MX_CAN1_Disable(void)
{
	return (SUCCESS == can_working_mode_set(CAN0, CAN_MODE_INITIALIZE)) ? MX_CAN_OK : MX_CAN_ERROR;
}

/* 开关发送完成和 FIFO0 有帧事件，NVIC 路由由 EB 配置。 */
void MX_CAN1_EnableEvent(void)
{
	can_interrupt_enable(CAN0, CAN_INT_TME | CAN_INT_RFNE0);
}

void MX_CAN1_DisableEvent(void)
{
	can_interrupt_disable(CAN0, CAN_INT_TME | CAN_INT_RFNE0);
}

/* 过滤器 bank 0 接收所有帧并送入 FIFO0。 */
uint8_t MX_CAN1_SetAcceptanceAndMaskCode(void)
{
	CAN_SetAcceptanceAndMaskCode(0U, CAN_FIFO0);
	return MX_CAN1_Enable();
}

uint8_t MX_CAN1_SendFrame(uint8_t BufferNum, uint32_t MessageID, uint8_t FrameType,
		uint8_t Length, const uint8_t *Data, uint32_t *MailBox)
{
	/* 沿用旧接口，由控制器驱动自动选取空闲邮箱。 */
	(void)BufferNum;
	return CAN_SendFrame(CAN0, MessageID, FrameType, Length, Data, MailBox);
}

uint8_t MX_CAN1_ReadFrame(uint32_t *MessageID, uint8_t *FrameType, uint8_t *FrameFormat,
		uint8_t *Length, uint8_t *Data)
{
	return CAN_ReadFrame(CAN0, CAN_FIFO0, MessageID, FrameType, FrameFormat, Length, Data);
}

/* 旧 CAN2 对应新版 CAN1（内部 CAN）。 */
uint8_t MX_CAN2_Enable(void)
{
	return (SUCCESS == can_working_mode_set(CAN1, CAN_MODE_NORMAL)) ? MX_CAN_OK : MX_CAN_ERROR;
}

uint8_t MX_CAN2_Disable(void)
{
	return (SUCCESS == can_working_mode_set(CAN1, CAN_MODE_INITIALIZE)) ? MX_CAN_OK : MX_CAN_ERROR;
}

/* 开关发送完成和 FIFO1 有帧事件。 */
void MX_CAN2_EnableEvent(void)
{
	can_interrupt_enable(CAN1, CAN_INT_TME | CAN_INT_RFNE1);
}

void MX_CAN2_DisableEvent(void)
{
	can_interrupt_disable(CAN1, CAN_INT_TME | CAN_INT_RFNE1);
}

/* 过滤器 bank 14 接收所有帧并送入 FIFO1。 */
uint8_t MX_CAN2_SetAcceptanceAndMaskCode(void)
{
	CAN_SetAcceptanceAndMaskCode(14U, CAN_FIFO1);
	return MX_CAN2_Enable();
}

uint8_t MX_CAN2_SendFrame(uint8_t BufferNum, uint32_t MessageID, uint8_t FrameType,
		uint8_t Length, const uint8_t *Data, uint32_t *MailBox)
{
	(void)BufferNum;
	return CAN_SendFrame(CAN1, MessageID, FrameType, Length, Data, MailBox);
}

uint8_t MX_CAN2_ReadFrame(uint32_t *MessageID, uint8_t *FrameType, uint8_t *FrameFormat,
		uint8_t *Length, uint8_t *Data)
{
	return CAN_ReadFrame(CAN1, CAN_FIFO1, MessageID, FrameType, FrameFormat, Length, Data);
}

/* 先确认并清掉三个邮箱的完成标志，再逐个通知上层，回调中可继续提交发送。 */
static void CAN_TxIRQHandler(uint32_t Can, void (*CompleteCallback)(uint32_t MailBox))
{
	static const can_interrupt_flag_enum Flags[] = {CAN_INT_FLAG_MTF0, CAN_INT_FLAG_MTF1, CAN_INT_FLAG_MTF2};
	uint32_t Completed = 0U;
	for(uint8_t Index = 0U; Index < 3U; Index++)
	{
		if(SET == can_interrupt_flag_get(Can, Flags[Index]))
		{
			if(CAN_TRANSMIT_OK == can_transmit_states(Can, Index))
			{
				Completed |= 1UL << Index;
			}
			can_interrupt_flag_clear(Can, Flags[Index]);
		}
	}
	for(uint8_t Index = 0U; Index < 3U; Index++)
	{
		uint32_t MailBox = 1UL << Index;
		if(0U != (Completed & MailBox))
		{
			CompleteCallback(MailBox);
		}
	}
}

void MX_CAN1_TxIRQHandler(void)
{
	CAN_TxIRQHandler(CAN0, MX_CAN1_TxMailboxCompleteCallback);
}

void MX_CAN2_TxIRQHandler(void)
{
	CAN_TxIRQHandler(CAN1, MX_CAN2_TxMailboxCompleteCallback);
}

/* FIFO 非空时通知上层，ReadFrame 取帧后由硬件更新 FIFO 状态。 */
void MX_CAN1_RxIRQHandler(void)
{
	if(SET == can_interrupt_flag_get(CAN0, CAN_INT_FLAG_RFL0))
	{
		MX_CAN1_RxFifo0MsgPendingCallback();
	}
}

void MX_CAN2_RxIRQHandler(void)
{
	if(SET == can_interrupt_flag_get(CAN1, CAN_INT_FLAG_RFL1))
	{
		MX_CAN2_RxFifo1MsgPendingCallback();
	}
}

/* 上层接入前保留 FIFO 数据供轮询，避免非空中断反复触发。 */
__attribute__((weak)) void MX_CAN1_RxFifo0MsgPendingCallback(void)
{
	can_interrupt_disable(CAN0, CAN_INT_RFNE0);
}

__attribute__((weak)) void MX_CAN2_RxFifo1MsgPendingCallback(void)
{
	can_interrupt_disable(CAN1, CAN_INT_RFNE1);
}

/* 设备层可覆盖这些发送完成回调，使用邮箱位掩码确认已发送的帧。 */
__attribute__((weak)) void MX_CAN1_TxMailboxCompleteCallback(uint32_t MailBox)
{
	(void)MailBox;
}

__attribute__((weak)) void MX_CAN2_TxMailboxCompleteCallback(uint32_t MailBox)
{
	(void)MailBox;
}
