/* Includes ------------------------------------------------------------------*/
#include "usart.h"
#include "gd32f527_init.h"
#include "gpio.h"
#include <stdbool.h>

#define USART_RX_ERRORS   (USART_STAT0_PERR | USART_STAT0_FERR | USART_STAT0_NERR | USART_STAT0_ORERR)
#define USART_DMA_ERRORS (DMA_FLAG_FEE | DMA_FLAG_SDE | DMA_FLAG_TAE)
#define USART_DMA_FLAGS  (USART_DMA_ERRORS | DMA_FLAG_FTF | DMA_FLAG_HTF)
#define USART_DMA_IRQS   (DMA_INT_SDE | DMA_INT_TAE | DMA_INT_FTF)

typedef enum
{
	USART_TX_IDLE,
	USART_TX_DATA,
	USART_TX_DRAIN,
	USART_TX_DRAIN_ERROR
}eMxUsart_TxStateType;

typedef struct
{
	bool UseDma;
	dma_channel_enum RxChannel;
	dma_channel_enum TxChannel;
	void (*SetDirection)(eDoIf_LevelType Level);
	uint8_t *RxData;
	const uint8_t *TxData;
	uint16_t RxLeft;
	uint16_t TxLeft;
	eMxUsart_TxStateType TxState;
}sMxUsart_PortType;

/* 通道由新版 EB 配置。USART1 的收发由串口中断处理。 */
static sMxUsart_PortType Usart0Port = {.UseDma = true, .RxChannel = DMA_CH5, .TxChannel = DMA_CH7};
static sMxUsart_PortType Usart1Port = {.SetDirection = MX_IntRS485_DIR_DoOut};
static sMxUsart_PortType Usart5Port = {.UseDma = true, .RxChannel = DMA_CH2, .TxChannel = DMA_CH6,
		.SetDirection = MX_RS485_DIR_DoOut};

/* 根据 GD32 外设编号返回本路配置和收发状态。 */
static sMxUsart_PortType *USART_GetPort(uint32_t Usart)
{
	switch(Usart)
	{
	case USART0:
		return &Usart0Port;
	case USART1:
		return &Usart1Port;
	case USART5:
		return &Usart5Port;
	default:
		return NULL;
	}
}

/* 关掉通道，等当前搬运退出，清除旧状态后才能回收或改写缓冲区。 */
static void USART_StopDma(dma_channel_enum Channel)
{
	dma_interrupt_disable(DMA1, Channel, USART_DMA_IRQS);
	dma_interrupt_disable(DMA1, Channel, DMA_INT_FEE);
	dma_channel_disable(DMA1, Channel);
	while(0U != (DMA_CHCTL(DMA1, Channel) & DMA_CHXCTL_CHEN))
	{
	}
	dma_flag_clear(DMA1, Channel, USART_DMA_FLAGS);
}

/* 按本次提交更新 DMA 缓冲区和长度，固定外设地址和方向由 EB 配置。 */
static void USART_StartDma(dma_channel_enum Channel, const uint8_t *Data, uint16_t Length)
{
	dma_flag_clear(DMA1, Channel, USART_DMA_FLAGS);
	dma_memory_address_config(DMA1, Channel, DMA_MEMORY_0, (uint32_t)(uintptr_t)Data);
	dma_transfer_number_config(DMA1, Channel, Length);
	dma_interrupt_enable(DMA1, Channel, USART_DMA_IRQS);
	dma_interrupt_enable(DMA1, Channel, DMA_INT_FEE);
	dma_channel_enable(DMA1, Channel);
}

/* 先读状态再读数据，用于清除接收错误和丢弃旧数据。 */
static void USART_ClearRxData(uint32_t Usart)
{
	(void)USART_STAT0(Usart);
	(void)usart_data_receive(Usart);
}

/* 关闭本次接收的中断或 DMA，回调可以立即提交下一段接收。 */
static void USART_EndReceive(uint32_t Usart, sMxUsart_PortType *Port)
{
	usart_interrupt_disable(Usart, USART_INT_ERR);
	usart_interrupt_disable(Usart, USART_INT_PERR);
	if(Port->UseDma)
	{
		usart_dma_receive_config(Usart, USART_DENR_DISABLE);
		USART_StopDma(Port->RxChannel);
	}else{
		usart_interrupt_disable(Usart, USART_INT_RBNE);
	}
	Port->RxLeft = 0U;
}

/* 发送已结束，或 DMA 在写出任何字节前出错，可以释放 RS-485 方向。 */
static void USART_EndTransmit(uint32_t Usart, sMxUsart_PortType *Port)
{
	usart_interrupt_disable(Usart, USART_INT_TC);
	usart_flag_clear(Usart, USART_FLAG_TC);
	if(NULL != Port->SetDirection)
	{
		Port->SetDirection(DO_LEVEL_LOW);
	}
	Port->TxState = USART_TX_IDLE;
}

/* 错误优先于接收完成。先停本次接收，再按手册顺序清理并通知上层。 */
static bool USART_CheckRxError(uint32_t Usart, sMxUsart_PortType *Port)
{
	if((0U == Port->RxLeft) || (0U == (USART_STAT0(Usart) & USART_RX_ERRORS)))
	{
		return false;
	}
	USART_EndReceive(Usart, Port);
	USART_ClearRxData(Usart);
	MX_USART_ErrorCallback(Usart, MX_USART_RX_ERROR);
	return true;
}

/* 占用本路接收，设置缓冲区并开启对应中断或 DMA 请求。 */
static uint8_t USART_StartReceive(uint32_t Usart, uint8_t *Data, uint16_t Length, bool Dma)
{
	sMxUsart_PortType *Port = USART_GetPort(Usart);
	if((NULL == Port) || (Port->UseDma != Dma) || (NULL == Data) || (0U == Length))
	{
		return MX_USART_ERROR;
	}

	uint32_t Mask = __get_PRIMASK();
	__disable_irq();
	if(0U != Port->RxLeft)
	{
		__set_PRIMASK(Mask);
		return MX_USART_BUSY;
	}
	if(0U != (USART_STAT0(Usart) & USART_RX_ERRORS))
	{
		USART_ClearRxData(Usart);
	}
	Port->RxData = Data;
	Port->RxLeft = Length;
	usart_interrupt_enable(Usart, USART_INT_ERR);
	usart_interrupt_enable(Usart, USART_INT_PERR);
	if(Dma)
	{
		USART_StartDma(Port->RxChannel, Data, Length);
		usart_dma_receive_config(Usart, USART_DENR_ENABLE);
	}else{
		usart_interrupt_enable(Usart, USART_INT_RBNE);
	}
	__set_PRIMASK(Mask);
	return MX_USART_OK;
}

/* 占用本路发送，拉高 RS-485 方向后才开始发送。 */
static uint8_t USART_StartTransmit(uint32_t Usart, const uint8_t *Data, uint16_t Length, bool Dma)
{
	sMxUsart_PortType *Port = USART_GetPort(Usart);
	if((NULL == Port) || (Port->UseDma != Dma) || (NULL == Data) || (0U == Length))
	{
		return MX_USART_ERROR;
	}

	uint32_t Mask = __get_PRIMASK();
	__disable_irq();
	if(USART_TX_IDLE != Port->TxState)
	{
		__set_PRIMASK(Mask);
		return MX_USART_BUSY;
	}
	Port->TxData = Data;
	Port->TxLeft = Length;
	Port->TxState = USART_TX_DATA;
	if(NULL != Port->SetDirection)
	{
		Port->SetDirection(DO_LEVEL_HIGH);
	}
	usart_flag_clear(Usart, USART_FLAG_TC);
	if(Dma)
	{
		USART_StartDma(Port->TxChannel, Data, Length);
		usart_dma_transmit_config(Usart, USART_DENT_ENABLE);
	}else{
		usart_interrupt_enable(Usart, USART_INT_TBE);
	}
	__set_PRIMASK(Mask);
	return MX_USART_OK;
}

uint8_t MX_USART_Receive_IT(uint32_t Usart, uint8_t *pData, uint16_t Length)
{
	return USART_StartReceive(Usart, pData, Length, false);
}

uint8_t MX_USART_Transmit_IT(uint32_t Usart, const uint8_t *pData, uint16_t Length)
{
	return USART_StartTransmit(Usart, pData, Length, false);
}

uint8_t MX_USART_Receive_DMA(uint32_t Usart, uint8_t *pData, uint16_t Length)
{
	return USART_StartReceive(Usart, pData, Length, true);
}

uint8_t MX_USART_Transmit_DMA(uint32_t Usart, const uint8_t *pData, uint16_t Length)
{
	return USART_StartTransmit(Usart, pData, Length, true);
}

uint8_t MX_USART_AbortReceive(uint32_t Usart)
{
	sMxUsart_PortType *Port = USART_GetPort(Usart);
	if(NULL == Port)
	{
		return MX_USART_ERROR;
	}
	uint32_t Mask = __get_PRIMASK();
	__disable_irq();
	USART_EndReceive(Usart, Port);
	USART_ClearRxData(Usart);
	__set_PRIMASK(Mask);
	return MX_USART_OK;
}

/* RX DMA 满后即可通知。串口错误和 DMA 错误先于接收完成处理。 */
void MX_USART_RxDMA_IRQHandler(uint32_t Usart)
{
	sMxUsart_PortType *Port = USART_GetPort(Usart);
	if((NULL == Port) || !Port->UseDma || (0U == Port->RxLeft) || USART_CheckRxError(Usart, Port))
	{
		return;
	}
	if(SET == dma_flag_get(DMA1, Port->RxChannel, USART_DMA_ERRORS))
	{
		USART_EndReceive(Usart, Port);
		USART_ClearRxData(Usart);
		MX_USART_ErrorCallback(Usart, MX_USART_RX_DMA_ERROR);
	}else if (SET == dma_flag_get(DMA1, Port->RxChannel, DMA_FLAG_FTF))
	{
		USART_EndReceive(Usart, Port);
		MX_USART_RxCpltCallback(Usart);
	}
}

/* TX DMA 完成表示数据交给串口，仍需等待 TC 才能撤销 RS-485 发送方向。 */
void MX_USART_TxDMA_IRQHandler(uint32_t Usart)
{
	sMxUsart_PortType *Port = USART_GetPort(Usart);
	if((NULL == Port) || !Port->UseDma || (USART_TX_DATA != Port->TxState))
	{
		return;
	}
	bool Error = (SET == dma_flag_get(DMA1, Port->TxChannel, USART_DMA_ERRORS));
	if(!Error && (SET != dma_flag_get(DMA1, Port->TxChannel, DMA_FLAG_FTF)))
	{
		return;
	}

	usart_dma_transmit_config(Usart, USART_DENT_DISABLE);
	USART_StopDma(Port->TxChannel);
	if(Error && (Port->TxLeft == dma_transfer_number_get(DMA1, Port->TxChannel)))
	{
		/* 一个字节也没送入串口时，不等待已清除的 TC。 */
		USART_EndTransmit(Usart, Port);
		MX_USART_ErrorCallback(Usart, MX_USART_TX_DMA_ERROR);
	}else{
		Port->TxState = Error ? USART_TX_DRAIN_ERROR : USART_TX_DRAIN;
		usart_interrupt_enable(Usart, USART_INT_TC);
	}
}

/* USART1 通过 RBNE/TBE 逐字节收发。所有路的发送结果都在 TC 中断里通知。 */
void MX_USART_IRQHandler(uint32_t Usart)
{
	sMxUsart_PortType *Port = USART_GetPort(Usart);
	if(NULL == Port)
	{
		return;
	}
	if(!USART_CheckRxError(Usart, Port) && !Port->UseDma && (0U != Port->RxLeft) &&
			(SET == usart_interrupt_flag_get(Usart, USART_INT_FLAG_RBNE)))
	{
		*Port->RxData++ = (uint8_t)usart_data_receive(Usart);
		if(0U == --Port->RxLeft)
		{
			USART_EndReceive(Usart, Port);
			MX_USART_RxCpltCallback(Usart);
		}
	}
	if(!Port->UseDma && (USART_TX_DATA == Port->TxState) &&
			(SET == usart_interrupt_flag_get(Usart, USART_INT_FLAG_TBE)))
	{
		usart_data_transmit(Usart, *Port->TxData++);
		if(0U == --Port->TxLeft)
		{
			usart_interrupt_disable(Usart, USART_INT_TBE);
			Port->TxState = USART_TX_DRAIN;
			usart_interrupt_enable(Usart, USART_INT_TC);
		}
	}
	if(((USART_TX_DRAIN == Port->TxState) || (USART_TX_DRAIN_ERROR == Port->TxState)) &&
			(SET == usart_interrupt_flag_get(Usart, USART_INT_FLAG_TC)))
	{
		bool Error = (USART_TX_DRAIN_ERROR == Port->TxState);
		USART_EndTransmit(Usart, Port);
		if(Error)
		{
			MX_USART_ErrorCallback(Usart, MX_USART_TX_DMA_ERROR);
		}else{
			MX_USART_TxCpltCallback(Usart);
		}
	}
}

/* 对应旧 HAL_UART_RxCpltCallback，上层可用 Usart 分发到本路协议。 */
__attribute__((weak)) void MX_USART_RxCpltCallback(uint32_t Usart)
{
	(void)Usart;
}

/* 对应旧 HAL_UART_TxCpltCallback。RS-485 已切回接收。 */
__attribute__((weak)) void MX_USART_TxCpltCallback(uint32_t Usart)
{
	(void)Usart;
}

/* 上层可覆盖以记录故障或重新提交传输。 */
__attribute__((weak)) void MX_USART_ErrorCallback(uint32_t Usart, eMxUsart_ErrorType Error)
{
	(void)Usart;
	(void)Error;
}
