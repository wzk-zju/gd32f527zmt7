/* Includes ------------------------------------------------------------------*/
#include "spi.h"
#include "gd32f527_init.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#define SPI_ERROR_FLAGS   (SPI_FLAG_RXORERR | SPI_FLAG_CONFERR | SPI_FLAG_CRCERR | SPI_FLAG_FERR)
#define SPI_DMA_ERRORS    (DMA_FLAG_FEE | DMA_FLAG_SDE | DMA_FLAG_TAE)
#define SPI_DMA_FLAGS     (SPI_DMA_ERRORS | DMA_FLAG_FTF | DMA_FLAG_HTF)
#define SPI_DMA_IRQS      (DMA_INT_SDE | DMA_INT_TAE | DMA_INT_FTF)
#define SPI_DMA_RX_DONE   0x01U
#define SPI_DMA_TX_DONE   0x02U

typedef struct
{
	uint32_t Spi;
	uint32_t Dma;
	dma_channel_enum Rx;
	dma_channel_enum Tx;
	void (*Init)(void);
}sMxSpi_ConfigType;

typedef struct
{
	SemaphoreHandle_t Lock;
	SemaphoreHandle_t Complete;
	volatile bool DmaActive;
	volatile bool DmaError;
	volatile uint8_t DmaDone;
}sMxSpi_StateType;

typedef struct
{
	TickType_t Start;
	TickType_t Limit;
}sMxSpi_TimeoutType;

/* 与 GD32F527ZMT7_BCU.gdc 中的 DMA 通道对应。 */
static const sMxSpi_ConfigType SpiConfig[MX_SPI_BUS_COUNT] =
{
	[MX_SPI_BUS_0] = {SPI0, DMA1, DMA_CH0, DMA_CH3, msd_spi0_init},
	[MX_SPI_BUS_1] = {SPI1, DMA0, DMA_CH3, DMA_CH4, msd_spi1_init},
	[MX_SPI_BUS_2] = {SPI2, DMA0, DMA_CH0, DMA_CH7, msd_spi2_init}
};

static sMxSpi_StateType SpiState[MX_SPI_BUS_COUNT];

/* 初始化一次。分配失败时，下一次调用可继续尝试。 */
void MX_SPI_Init(eMxSpi_BusType Bus)
{
	if(((unsigned int)Bus >= MX_SPI_BUS_COUNT) || (0U != __get_IPSR()))
	{
		return;
	}
	sMxSpi_StateType *State = &SpiState[Bus];
	taskENTER_CRITICAL();
	if(NULL == State->Lock)
	{
		State->Lock = xSemaphoreCreateMutex();
	}
	if((NULL != State->Lock) && (NULL == State->Complete))
	{
		State->Complete = xSemaphoreCreateBinary();
	}
	taskEXIT_CRITICAL();
}

/* 一笔事务的 DMA 等待和总线收尾共用超时预算。 */
static TickType_t SPI_TicksLeft(const sMxSpi_TimeoutType *Time)
{
	if(portMAX_DELAY == Time->Limit)
	{
		return portMAX_DELAY;
	}
	TickType_t Elapsed = xTaskGetTickCount() - Time->Start;
	return (Elapsed < Time->Limit) ? (Time->Limit - Elapsed) : 0U;
}

/* 轮询收发标志或总线空闲状态，同时检查 SPI 错误。 */
static HAL_StatusTypeDef SPI_WaitFlag(uint32_t Spi, uint32_t Flag, FlagStatus Expected,
		const sMxSpi_TimeoutType *Time)
{
	for(;;)
	{
		if(SET == spi_i2s_flag_get(Spi, SPI_ERROR_FLAGS))
		{
			return HAL_ERROR;
		}
		if(Expected == spi_i2s_flag_get(Spi, Flag))
		{
			return HAL_OK;
		}
		if(0U == SPI_TicksLeft(Time))
		{
			return HAL_TIMEOUT;
		}
	}
}

/* 全双工主机每发一字节便读一字节。仅读时发 0xFF，单发时丢弃接收数据。 */
static HAL_StatusTypeDef SPI_PollTransfer(uint32_t Spi, const uint8_t *Tx, uint8_t *Rx,
		uint16_t Size, const sMxSpi_TimeoutType *Time)
{
	for(uint16_t Index = 0U; Index < Size; Index++)
	{
		HAL_StatusTypeDef Status = SPI_WaitFlag(Spi, SPI_FLAG_TBE, SET, Time);
		if(HAL_OK != Status)
		{
			return Status;
		}
		spi_i2s_data_transmit(Spi, (NULL != Tx) ? Tx[Index] : 0xFFU);
		Status = SPI_WaitFlag(Spi, SPI_FLAG_RBNE, SET, Time);
		if(HAL_OK != Status)
		{
			return Status;
		}
		uint8_t Data = (uint8_t)spi_i2s_data_receive(Spi);
		if(NULL != Rx)
		{
			Rx[Index] = Data;
		}
	}
	return HAL_OK;
}

/* 停止指定通道，等正在搬运的数据退出 DMA 后再清标志。 */
static void SPI_StopDma(uint32_t Dma, dma_channel_enum Channel)
{
	dma_interrupt_disable(Dma, Channel, SPI_DMA_IRQS);
	dma_interrupt_disable(Dma, Channel, DMA_INT_FEE);
	dma_channel_disable(Dma, Channel);
	while(0U != (DMA_CHCTL(Dma, Channel) & DMA_CHXCTL_CHEN))
	{
	}
	dma_flag_clear(Dma, Channel, SPI_DMA_FLAGS);
}

/* EB 已设置通道方向和宽度，每次传输只更新缓冲区地址和长度。 */
static void SPI_EnableDma(uint32_t Dma, dma_channel_enum Channel, uint8_t *Buffer, uint16_t Size)
{
	dma_flag_clear(Dma, Channel, SPI_DMA_FLAGS);
	dma_memory_address_config(Dma, Channel, DMA_MEMORY_0, (uint32_t)(uintptr_t)Buffer);
	dma_transfer_number_config(Dma, Channel, Size);
	dma_interrupt_enable(Dma, Channel, SPI_DMA_IRQS);
	dma_interrupt_enable(Dma, Channel, DMA_INT_FEE);
	dma_channel_enable(Dma, Channel);
}

/* 停止发出新的 DMA 请求，并屏蔽 SPI 错误中断。 */
static void SPI_DisableDmaRequests(uint32_t Spi)
{
	spi_dma_disable(Spi, SPI_DMA_TRANSMIT);
	spi_dma_disable(Spi, SPI_DMA_RECEIVE);
	spi_i2s_interrupt_disable(Spi, SPI_I2S_INT_ERR);
}

/* RX 先于 TX 就绪。中断在收发都完成或发生错误时唤醒调用任务。 */
static HAL_StatusTypeDef SPI_DmaTransfer(const sMxSpi_ConfigType *Config, sMxSpi_StateType *State,
		uint8_t *Tx, uint8_t *Rx, uint16_t Size, const sMxSpi_TimeoutType *Time)
{
	(void)xSemaphoreTake(State->Complete, 0U);
	taskENTER_CRITICAL();
	State->DmaError = false;
	State->DmaDone = 0U;
	State->DmaActive = true;
	SPI_EnableDma(Config->Dma, Config->Rx, Rx, Size);
	SPI_EnableDma(Config->Dma, Config->Tx, Tx, Size);
	spi_i2s_interrupt_enable(Config->Spi, SPI_I2S_INT_ERR);
	spi_dma_enable(Config->Spi, SPI_DMA_RECEIVE);
	spi_dma_enable(Config->Spi, SPI_DMA_TRANSMIT);
	taskEXIT_CRITICAL();

	BaseType_t Signaled = xSemaphoreTake(State->Complete, SPI_TicksLeft(Time));
	taskENTER_CRITICAL();
	State->DmaActive = false;
	SPI_DisableDmaRequests(Config->Spi);
	SPI_StopDma(Config->Dma, Config->Rx);
	SPI_StopDma(Config->Dma, Config->Tx);
	taskEXIT_CRITICAL();

	if(pdTRUE != Signaled)
	{
		return HAL_TIMEOUT;
	}
	return State->DmaError ? HAL_ERROR : HAL_OK;
}

/* 调用完成后释放片选和互斥锁。异常时通过 EB 初始化恢复这一路 SPI。 */
HAL_StatusTypeDef MX_SPI_Transfer(eMxSpi_BusType Bus, MxSpi_SelectType Select,
		uint8_t *pTxData, uint8_t *pRxData, uint16_t Size, uint32_t Timeout, bool UseDma)
{
	if(((unsigned int)Bus >= MX_SPI_BUS_COUNT) || (NULL == Select) || (0U == Size) ||
			((NULL == pTxData) && (NULL == pRxData)) ||
			(UseDma && ((NULL == pTxData) || (NULL == pRxData))) ||
			(0U != __get_IPSR()) || (taskSCHEDULER_RUNNING != xTaskGetSchedulerState()))
	{
		return HAL_ERROR;
	}
	MX_SPI_Init(Bus);
	const sMxSpi_ConfigType *Config = &SpiConfig[Bus];
	sMxSpi_StateType *State = &SpiState[Bus];
	if((NULL == State->Complete) || (pdTRUE != xSemaphoreTake(State->Lock, portMAX_DELAY)))
	{
		return HAL_ERROR;
	}

	Select(true);
	sMxSpi_TimeoutType Time = {xTaskGetTickCount(), (UINT32_MAX == Timeout) ? portMAX_DELAY : pdMS_TO_TICKS(Timeout)};
	HAL_StatusTypeDef Status = UseDma ? SPI_DmaTransfer(Config, State, pTxData, pRxData, Size, &Time)
			: SPI_PollTransfer(Config->Spi, pTxData, pRxData, Size, &Time);
	if(HAL_OK == Status)
	{
		Status = SPI_WaitFlag(Config->Spi, SPI_FLAG_TBE, SET, &Time);
	}
	if(HAL_OK == Status)
	{
		/* 写缓冲空以后还要等移位寄存器发完，才能撤销片选。 */
		Status = SPI_WaitFlag(Config->Spi, SPI_FLAG_TRANS, RESET, &Time);
	}
	Select(false);
	if(HAL_OK != Status)
	{
		spi_i2s_deinit(Config->Spi);
		Config->Init();
	}
	xSemaphoreGive(State->Lock);
	return Status;
}

/* 分别记录两个 DMA 通道的完成标志，错误优先于完成通知。 */
void MX_SPI_IRQHandler(eMxSpi_BusType Bus)
{
	const sMxSpi_ConfigType *Config = &SpiConfig[Bus];
	sMxSpi_StateType *State = &SpiState[Bus];
	BaseType_t HigherPriorityTaskWoken = pdFALSE;

	if(State->DmaActive)
	{
		State->DmaError = (SET == spi_i2s_flag_get(Config->Spi, SPI_ERROR_FLAGS)) ||
				(SET == dma_flag_get(Config->Dma, Config->Rx, SPI_DMA_ERRORS)) ||
				(SET == dma_flag_get(Config->Dma, Config->Tx, SPI_DMA_ERRORS));
		if(SET == dma_flag_get(Config->Dma, Config->Rx, DMA_FLAG_FTF))
		{
			dma_flag_clear(Config->Dma, Config->Rx, DMA_FLAG_FTF);
			State->DmaDone |= SPI_DMA_RX_DONE;
		}
		if(SET == dma_flag_get(Config->Dma, Config->Tx, DMA_FLAG_FTF))
		{
			dma_flag_clear(Config->Dma, Config->Tx, DMA_FLAG_FTF);
			State->DmaDone |= SPI_DMA_TX_DONE;
		}
		if(State->DmaError || ((SPI_DMA_RX_DONE | SPI_DMA_TX_DONE) == State->DmaDone))
		{
			State->DmaActive = false;
			SPI_DisableDmaRequests(Config->Spi);
			dma_interrupt_disable(Config->Dma, Config->Rx, SPI_DMA_IRQS);
			dma_interrupt_disable(Config->Dma, Config->Tx, SPI_DMA_IRQS);
			dma_interrupt_disable(Config->Dma, Config->Rx, DMA_INT_FEE);
			dma_interrupt_disable(Config->Dma, Config->Tx, DMA_INT_FEE);
			xSemaphoreGiveFromISR(State->Complete, &HigherPriorityTaskWoken);
		}
	}
	portYIELD_FROM_ISR(HigherPriorityTaskWoken);
}
