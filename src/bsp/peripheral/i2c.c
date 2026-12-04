/* EEPROM 使用 GD32 I2C0，MX_I2C1_* 沿用旧工程接口名。
 * 在任务中发送器件地址和存储地址，再由 DMA 搬运数据，中断负责收尾。 */

/* Includes ------------------------------------------------------------------*/
#include "i2c.h"
#include "gd32f527_init.h"
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include <stdbool.h>

#define I2C0_RX_DMA_CH          DMA_CH5
#define I2C0_TX_DMA_CH          DMA_CH6
#define I2C0_DMA_ERROR_FLAGS    (DMA_FLAG_FEE | DMA_FLAG_SDE | DMA_FLAG_TAE)
#define I2C0_DMA_FLAGS          (I2C0_DMA_ERROR_FLAGS | DMA_FLAG_HTF | DMA_FLAG_FTF)
#define I2C0_DMA_INTERRUPTS     (DMA_INT_SDE | DMA_INT_TAE | DMA_INT_FTF)
#define I2C0_ERROR_FLAGS        (I2C_STAT0_BERR | I2C_STAT0_LOSTARB | I2C_STAT0_AERR | \
		I2C_STAT0_OUERR | I2C_STAT0_PECERR | I2C_STAT0_SMBTO | I2C_STAT0_SMBALT)

typedef enum
{
	I2C0_IDLE = 0,
	I2C0_ADDRESSING, /* 正在发送器件地址和存储地址 */
	I2C0_DMA_READ,
	I2C0_DMA_WRITE,
	I2C0_WRITE_END  /* DMA 已写完数据寄存器，等待最后一个总线字节发送完成 */
}eI2c0_StateType;

static eI2c0_StateType I2c0State;
static TimerHandle_t I2c0Timer;
static TickType_t I2c0DmaStartTick;
static TickType_t I2c0DmaTimeout;
static volatile bool I2c0Enabled = true;

/* 关闭指定 DMA 通道及其中断。确认当前搬运结束后再清标志，以便重新配置通道。 */
static void I2C0_StopDma(dma_channel_enum Channel)
{
	dma_interrupt_disable(DMA0, Channel, I2C0_DMA_INTERRUPTS);
	dma_interrupt_disable(DMA0, Channel, DMA_INT_FEE);
	dma_channel_disable(DMA0, Channel);
	/* 发出关闭请求后，DMA 可能还在完成当前这一拍的搬运。 */
	while(0U != (DMA_CHCTL(DMA0, Channel) & DMA_CHXCTL_CHEN))
	{
	}
	dma_flag_clear(DMA0, Channel, I2C0_DMA_FLAGS);
}

/* 为本次读写装载缓冲区地址和字节数，开启指定 DMA 通道及完成、错误中断。 */
static void I2C0_EnableDma(dma_channel_enum Channel, uint8_t *Data, uint16_t Size)
{
	/* 通道映射、传输方向和数据宽度由 EB 初始化。 */
	I2C0_StopDma(Channel);
	dma_memory_address_config(DMA0, Channel, DMA_MEMORY_0, (uint32_t)(uintptr_t)Data);
	dma_transfer_number_config(DMA0, Channel, Size);
	dma_interrupt_enable(DMA0, Channel, I2C0_DMA_INTERRUPTS);
	dma_interrupt_enable(DMA0, Channel, DMA_INT_FEE);
	dma_channel_enable(DMA0, Channel);
}

/* 统一收尾。关闭 I2C 中断和 DMA 请求，停止收发通道，仍持有总线时发 STOP。 */
static void I2C0_Finish(bool Timeout)
{
	uint32_t Errors = I2C_STAT0(I2C0) & I2C0_ERROR_FLAGS;

	i2c_interrupt_disable(I2C0, I2C_INT_EV);
	i2c_interrupt_disable(I2C0, I2C_INT_ERR);
	i2c_dma_config(I2C0, I2C_DMA_OFF);
	I2C0_StopDma(I2C0_RX_DMA_CH);
	I2C0_StopDma(I2C0_TX_DMA_CH);

	if((0U == (Errors & I2C_STAT0_LOSTARB)) && (SET == i2c_flag_get(I2C0, I2C_FLAG_MASTER)))
	{
		i2c_stop_on_bus(I2C0);
	}
	if(Timeout)
	{
		/* 超时后重新使能 I2C 控制器，再清理标志并将软件状态置为空闲。 */
		i2c_disable(I2C0);
		i2c_enable(I2C0);
	}
	I2C_STAT0(I2C0) &= ~I2C0_ERROR_FLAGS;
	i2c_dma_last_transfer_config(I2C0, I2C_DMALST_OFF);
	I2c0State = I2C0_IDLE;
}

/* FreeRTOS 定时器任务调用。复核当前 DMA 事务是否超时，超时则收尾并报告错误。 */
static void I2C0_TimeoutCallback(TimerHandle_t Timer)
{
	bool Expired;
	(void)Timer;

	taskENTER_CRITICAL();
	Expired = (I2C0_IDLE != I2c0State) && (I2C0_ADDRESSING != I2c0State) &&
			((TickType_t)(xTaskGetTickCount() - I2c0DmaStartTick) >= I2c0DmaTimeout);
	if(Expired)
	{
		I2C0_Finish(true);
	}
	taskEXIT_CRITICAL();

	if(Expired)
	{
		MX_I2C1_ErrorCallback(MX_I2C_TIMEOUT);
	}
}

/* 在临界区检查驱动和物理总线是否空闲。首次使用时创建定时器，并为当前请求占用总线接口。 */
static eMxI2c_StatusType I2C0_Claim(void)
{
	eMxI2c_StatusType Status = MX_I2C_OK;

	taskENTER_CRITICAL();
	if(!I2c0Enabled)
	{
		Status = MX_I2C_ERROR;
	}else if ((I2C0_IDLE != I2c0State) || (SET == i2c_flag_get(I2C0, I2C_FLAG_I2CBSY)))
	{
		Status = MX_I2C_BUSY;
	}else{
		if(NULL == I2c0Timer)
		{
			I2c0Timer = xTimerCreate("I2C0", pdMS_TO_TICKS(50U), pdFALSE, NULL, I2C0_TimeoutCallback);
		}
		if(NULL == I2c0Timer)
		{
			Status = MX_I2C_ERROR;
		}else{
			I2c0State = I2C0_ADDRESSING;
			I2C_STAT0(I2C0) &= ~I2C0_ERROR_FLAGS;
			i2c_ackpos_config(I2C0, I2C_ACKPOS_CURRENT);
			i2c_ack_config(I2C0, I2C_ACK_DISABLE);
		}
	}
	taskEXIT_CRITICAL();
	return Status;
}

/* 轮询寻址阶段的指定标志，遇到 NACK 或其他总线错误立即返回。
 * 各次等待共用寻址阶段的起始时刻，累计超时为 25 ms。 */
static eMxI2c_StatusType I2C0_WaitFlag(i2c_flag_enum Flag, TickType_t StartTick)
{
	for(;;)
	{
		uint32_t Errors = I2C_STAT0(I2C0) & I2C0_ERROR_FLAGS;
		if(0U != Errors)
		{
			return (I2C_STAT0_AERR == Errors) ? MX_I2C_NACK : MX_I2C_ERROR;
		}
		if(SET == i2c_flag_get(I2C0, Flag))
		{
			return MX_I2C_OK;
		}
		if((TickType_t)(xTaskGetTickCount() - StartTick) >= pdMS_TO_TICKS(25U))
		{
			return MX_I2C_TIMEOUT;
		}
	}
}

/* 发出 START，按指定方向发送器件地址，等待从设备应答。
 * 地址发送标志由下一阶段清除，读操作可先设置 ACK，再放行接收。 */
static eMxI2c_StatusType I2C0_SendAddress(uint16_t DevAddress, uint32_t Direction, TickType_t StartTick)
{
	eMxI2c_StatusType Status;

	i2c_start_on_bus(I2C0);
	Status = I2C0_WaitFlag(I2C_FLAG_SBSEND, StartTick);
	if(MX_I2C_OK == Status)
	{
		i2c_master_addressing(I2C0, DevAddress, Direction);
		Status = I2C0_WaitFlag(I2C_FLAG_ADDSEND, StartTick);
	}
	return Status;
}

/* 先以写方向寻址，再发送 8 位或 16 位存储地址。16 位地址高字节在前。
 * 读操作发重复 START，再以读方向发送器件地址。 */
static eMxI2c_StatusType I2C0_SendMemAddress(uint16_t DevAddress, uint16_t MemAddress,
		uint16_t MemAddSize, bool Read)
{
	TickType_t StartTick = xTaskGetTickCount();
	eMxI2c_StatusType Status = I2C0_SendAddress(DevAddress, I2C_TRANSMITTER, StartTick);

	if(MX_I2C_OK != Status)
	{
		return Status;
	}
	i2c_flag_clear(I2C0, I2C_FLAG_ADDSEND);
	if(I2C_MEMADD_SIZE_16BIT == MemAddSize)
	{
		i2c_data_transmit(I2C0, (uint8_t)(MemAddress >> 8U));
		Status = I2C0_WaitFlag(I2C_FLAG_BTC, StartTick);
		if(MX_I2C_OK != Status)
		{
			return Status;
		}
	}
	i2c_data_transmit(I2C0, (uint8_t)MemAddress);
	Status = I2C0_WaitFlag(I2C_FLAG_BTC, StartTick);
	if((MX_I2C_OK == Status) && Read)
	{
		Status = I2C0_SendAddress(DevAddress, I2C_RECEIVER, StartTick);
	}
	return Status;
}

/* 完成寻址后选择收发通道、记录超时起点，再开启 I2C 的 DMA 请求。 */
static void I2C0_StartDma(uint8_t *Data, uint16_t Size, bool Read)
{
	I2c0DmaStartTick = xTaskGetTickCount();
	if(Read)
	{
		I2c0State = I2C0_DMA_READ;
		I2C0_EnableDma(I2C0_RX_DMA_CH, Data, Size);
		/* 单字节接收直接准备 NACK，多字节由 DMA 最后一拍触发 NACK。 */
		if(1U == Size)
		{
			i2c_ack_config(I2C0, I2C_ACK_DISABLE);
		}else{
			i2c_ack_config(I2C0, I2C_ACK_ENABLE);
			i2c_dma_last_transfer_config(I2C0, I2C_DMALST_ON);
		}
		i2c_flag_clear(I2C0, I2C_FLAG_ADDSEND);
	}else{
		I2c0State = I2C0_DMA_WRITE;
		I2C0_EnableDma(I2C0_TX_DMA_CH, Data, Size);
	}
	i2c_interrupt_enable(I2C0, I2C_INT_ERR);
	i2c_dma_config(I2C0, I2C_DMA_ON);
}

/* 读写公共入口。检查参数和调用环境，占用接口并完成寻址，再启动定时器和 DMA。
 * 返回成功表示事务已提交，DMA 结果由后续回调通知。 */
static eMxI2c_StatusType I2C0_MemTransfer(uint16_t DevAddress, uint16_t MemAddress,
		uint16_t MemAddSize, uint8_t *pData, uint16_t Size, bool Read)
{
	eMxI2c_StatusType Status;

	if((NULL == pData) || (0U == Size) || (DevAddress > UINT8_MAX) ||
			((I2C_MEMADD_SIZE_8BIT != MemAddSize) && (I2C_MEMADD_SIZE_16BIT != MemAddSize)))
	{
		return MX_I2C_ERROR;
	}
	if((0U != __get_IPSR()) || (taskSCHEDULER_RUNNING != xTaskGetSchedulerState()))
	{
		return MX_I2C_ERROR;
	}
	Status = I2C0_Claim();
	if(MX_I2C_OK != Status)
	{
		return Status;
	}

	/* 先发送存储地址，DMA 只负责后续的数据字节。 */
	Status = I2C0_SendMemAddress(DevAddress, MemAddress, MemAddSize, Read);
	taskENTER_CRITICAL();
	if(MX_I2C_OK == Status)
	{
		/* 按 100 kHz、每字节 9 个时钟估算传输时间，再留出时钟拉伸余量。 */
		I2c0DmaTimeout = pdMS_TO_TICKS(50U + (((uint32_t)Size * 9U + 99U) / 100U));
		if(pdPASS == xTimerChangePeriod(I2c0Timer, I2c0DmaTimeout, 0))
		{
			I2C0_StartDma(pData, Size, Read);
		}else{
			Status = MX_I2C_ERROR;
		}
	}
	if(MX_I2C_OK != Status)
	{
		I2C0_Finish(MX_I2C_TIMEOUT == Status);
	}
	taskEXIT_CRITICAL();
	return Status;
}

/* 允许上层提交新事务。各硬件中断由驱动在事务的相应阶段开启。 */
void MX_I2C1_Enable_IT(void)
{
	I2c0Enabled = true;
}

/* 暂停接收新事务，已经提交的事务继续完成。 */
void MX_I2C1_Disable_IT(void)
{
	I2c0Enabled = false;
}

/* 从指定存储地址开始 DMA 写入，返回事务提交状态。 */
uint16_t MX_I2C1_Mem_Write_DMA(uint16_t DevAddress, uint16_t MemAddress, uint16_t MemAddSize,
		uint8_t *pData, uint16_t Size)
{
	return (uint16_t)I2C0_MemTransfer(DevAddress, MemAddress, MemAddSize, pData, Size, false);
}

/* 从指定存储地址开始 DMA 读取，提交失败时立即调用错误回调。 */
void MX_I2C1_Mem_Read_DMA(uint16_t DevAddress, uint16_t MemAddress, uint16_t MemAddSize,
		uint8_t *pData, uint16_t Size)
{
	eMxI2c_StatusType Status = I2C0_MemTransfer(DevAddress, MemAddress, MemAddSize, pData, Size, true);
	if(MX_I2C_OK != Status)
	{
		MX_I2C1_ErrorCallback(Status);
	}
}

/* I2C0 事件、错误及 DMA 收发中断的公共入口。检查异常和完成状态，收尾后通知上层。 */
void MX_I2C1_IRQHandler(void)
{
	UBaseType_t Mask = taskENTER_CRITICAL_FROM_ISR();
	uint32_t Flags = I2C_STAT0(I2C0);
	eMxI2c_StatusType Status = MX_I2C_OK;
	bool Complete = false;
	bool Read = (I2C0_DMA_READ == I2c0State);

	if((I2C0_IDLE != I2c0State) && (I2C0_ADDRESSING != I2c0State))
	{
		if(0U != (Flags & I2C0_ERROR_FLAGS))
		{
			Status = ((Flags & I2C0_ERROR_FLAGS) == I2C_STAT0_AERR) ? MX_I2C_NACK : MX_I2C_ERROR;
		}else if ((I2C0_DMA_READ == I2c0State) || (I2C0_DMA_WRITE == I2c0State))
		{
			dma_channel_enum Channel = Read ? I2C0_RX_DMA_CH : I2C0_TX_DMA_CH;
			if(SET == dma_flag_get(DMA0, Channel, I2C0_DMA_ERROR_FLAGS))
			{
				Status = MX_I2C_ERROR;
			}else if (SET == dma_flag_get(DMA0, Channel, DMA_FLAG_FTF))
			{
				if(Read)
				{
					Complete = true;
				}else{
					/* DMA 已填完数据寄存器，等最后一个字节上总线并收到应答再收尾。 */
					i2c_dma_config(I2C0, I2C_DMA_OFF);
					I2C0_StopDma(Channel);
					I2c0State = I2C0_WRITE_END;
					i2c_interrupt_enable(I2C0, I2C_INT_EV);
				}
			}
		}else if (I2C0_WRITE_END == I2c0State)
		{
			Complete = (0U != (Flags & I2C_STAT0_BTC));
		}
	}
	if(Complete || (MX_I2C_OK != Status))
	{
		I2C0_Finish(false);
	}
	taskEXIT_CRITICAL_FROM_ISR(Mask);

	if(MX_I2C_OK != Status)
	{
		MX_I2C1_ErrorCallback(Status);
	}else if (Complete)
	{
		if(Read)
		{
			MX_I2C1_MemRxCpltCallback();
		}else{
			MX_I2C1_MemTxCpltCallback();
		}
	}
}

/* DMA 读取完成且总线已发起收尾。设备层可覆盖此弱函数。 */
__attribute__((weak)) void MX_I2C1_MemRxCpltCallback(void)
{
}

/* 总线写入完成。EEPROM 内部写入周期由设备层处理。 */
__attribute__((weak)) void MX_I2C1_MemTxCpltCallback(void)
{
}

/* 通知设备层读取提交失败、传输错误或超时。Status 表示失败原因。 */
__attribute__((weak)) void MX_I2C1_ErrorCallback(eMxI2c_StatusType Status)
{
	(void)Status;
}
