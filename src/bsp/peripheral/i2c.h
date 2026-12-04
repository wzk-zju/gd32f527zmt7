/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef BSP_PERIPHERAL_I2C_H
#define BSP_PERIPHERAL_I2C_H
#ifdef __cplusplus
 extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>

#define I2C_MEMADD_SIZE_8BIT    0x0001U
#define I2C_MEMADD_SIZE_16BIT   0x0010U

typedef enum
{
	MX_I2C_OK = 0,
	MX_I2C_ERROR,
	MX_I2C_BUSY,
	MX_I2C_TIMEOUT,
	MX_I2C_NACK
}eMxI2c_StatusType;

/* 沿用旧工程 STM32 I2C1 接口名，对应新版 GD32 I2C0 的 EEPROM 总线。 */

/* 允许提交新的 I2C 读写事务。 */
void MX_I2C1_Enable_IT(void);
/* 暂停接收新事务，已经提交的事务继续完成。 */
void MX_I2C1_Disable_IT(void);

/* 在 FreeRTOS 任务中提交 DMA 读写。
 * DevAddress 为左移一位后的 7 位器件地址，例如 0x50 传 0xA0。
 * MemAddress 为器件内部地址，MemAddSize 选择 8 位或 16 位，Size 为数据字节数。
 * pData 必须能被 DMA 访问，并保持有效直到完成或错误回调。写入时保留缓冲区中的待发数据。 */

/* 提交 DMA 写入。返回 MX_I2C_OK 表示提交成功，写入结果由回调通知。 */
uint16_t MX_I2C1_Mem_Write_DMA(uint16_t DevAddress, uint16_t MemAddress, uint16_t MemAddSize,
		uint8_t *pData, uint16_t Size);
/* 提交 DMA 读取。提交失败或传输失败时调用错误回调。 */
void MX_I2C1_Mem_Read_DMA(uint16_t DevAddress, uint16_t MemAddress, uint16_t MemAddSize,
		uint8_t *pData, uint16_t Size);

/* 在中断中通知读取完成，上层可读取缓冲区。以下三个回调均可在设备层覆盖。 */
void MX_I2C1_MemRxCpltCallback(void);
/* 在中断中通知总线写入完成。EEPROM 内部写入周期由设备层处理。 */
void MX_I2C1_MemTxCpltCallback(void);
/* 报告 NACK、超时或其他错误。硬件错误在中断中回调，
 * 读取提交失败在调用方任务中回调，DMA 超时在 FreeRTOS 定时器任务中回调。 */
void MX_I2C1_ErrorCallback(eMxI2c_StatusType Status);

/* 由 I2C0 事件、错误和 DMA0_CH5/CH6 中断入口调用。 */
void MX_I2C1_IRQHandler(void);

#ifdef __cplusplus
}
#endif
#endif /* BSP_PERIPHERAL_I2C_H */
