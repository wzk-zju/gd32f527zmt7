/* Includes ------------------------------------------------------------------*/
#include "adc.h"
#include "gd32f527_init.h"

#define ADC_DMA_ERRORS  (DMA_FLAG_FEE | DMA_FLAG_SDE | DMA_FLAG_TAE)
#define ADC_DMA_FLAGS   (ADC_DMA_ERRORS | DMA_FLAG_FTF | DMA_FLAG_HTF)
#define ADC_DMA_IRQS    (DMA_INT_SDE | DMA_INT_TAE | DMA_INT_FTF)

typedef enum
{
	MX_ADC_IDLE,
	MX_ADC_STARTING,
	MX_ADC_RUNNING
}eMxAdc_StateType;

typedef struct
{
	dma_channel_enum Channel;
	uint16_t RankCount;
	volatile eMxAdc_StateType State;
}sMxAdc_ConfigType;

/* 通道、扫描长度和 DMA 方向沿用新版 EB 配置。 */
static sMxAdc_ConfigType Adc0Config = {DMA_CH4, 2U, MX_ADC_IDLE};
static sMxAdc_ConfigType Adc2Config = {DMA_CH1, 12U, MX_ADC_IDLE};

/* 按 GD32 外设编号找到对应的 DMA 通道。 */
static sMxAdc_ConfigType *ADC_GetConfig(uint32_t Adc)
{
	if(ADC0 == Adc)
	{
		return &Adc0Config;
	}else if (ADC2 == Adc)
	{
		return &Adc2Config;
	}
	return NULL;
}

/* 先停转换和 DMA 请求，再等通道退出搬运，避免缓冲区释放后仍有数据写入。 */
static void ADC_StopDma(uint32_t Adc, sMxAdc_ConfigType *Config)
{
	adc_interrupt_disable(Adc, ADC_INT_ROVF);
	adc_disable(Adc);
	adc_dma_mode_disable(Adc);
	adc_dma_request_after_last_disable(Adc);
	dma_interrupt_disable(DMA1, Config->Channel, ADC_DMA_IRQS);
	dma_interrupt_disable(DMA1, Config->Channel, DMA_INT_FEE);
	dma_channel_disable(DMA1, Config->Channel);
	while(0U != (DMA_CHCTL(DMA1, Config->Channel) & DMA_CHXCTL_CHEN))
	{
	}
	dma_flag_clear(DMA1, Config->Channel, ADC_DMA_FLAGS);
	adc_flag_clear(Adc, ADC_FLAG_ROVF | ADC_FLAG_EOC | ADC_FLAG_STRC);
	Config->State = MX_ADC_IDLE;
}

/* 硬件稳定并校准后，先使能 DMA，再触发 ADC 连续扫描。 */
uint8_t MX_ADC_Start_DMA(uint32_t Adc, uint16_t *pData, uint16_t Length)
{
	sMxAdc_ConfigType *Config = ADC_GetConfig(Adc);
	if((NULL == Config) || (NULL == pData) || (0U != ((uintptr_t)pData & 1U)) ||
			(0U == Length) || (0U != (Length % Config->RankCount)) || (0U != __get_IPSR()))
	{
		return MX_ADC_ERROR;
	}

	uint32_t Mask = __get_PRIMASK();
	__disable_irq();
	if(MX_ADC_IDLE != Config->State)
	{
		__set_PRIMASK(Mask);
		return MX_ADC_BUSY;
	}
	Config->State = MX_ADC_STARTING;
	__set_PRIMASK(Mask);

	adc_enable(Adc);
	/* 给 ADC 上电留出至少 2 us，每轮至少执行一个 NOP。 */
	for(uint32_t Count = SystemCoreClock / 500000U; Count > 0U; Count--)
	{
		__NOP();
	}
	adc_calibration_enable(Adc);

	Mask = __get_PRIMASK();
	__disable_irq();
	adc_flag_clear(Adc, ADC_FLAG_ROVF | ADC_FLAG_EOC | ADC_FLAG_STRC);
	adc_special_function_config(Adc, ADC_CONTINUOUS_MODE, ENABLE);
	dma_flag_clear(DMA1, Config->Channel, ADC_DMA_FLAGS);
	dma_memory_address_config(DMA1, Config->Channel, DMA_MEMORY_0, (uint32_t)(uintptr_t)pData);
	dma_transfer_number_config(DMA1, Config->Channel, Length);
	dma_interrupt_enable(DMA1, Config->Channel, ADC_DMA_IRQS);
	dma_interrupt_enable(DMA1, Config->Channel, DMA_INT_FEE);
	dma_channel_enable(DMA1, Config->Channel);
	adc_dma_request_after_last_enable(Adc);
	adc_dma_mode_enable(Adc);
	adc_interrupt_enable(Adc, ADC_INT_ROVF);
	Config->State = MX_ADC_RUNNING;
	adc_software_trigger_enable(Adc, ADC_ROUTINE_CHANNEL);
	__set_PRIMASK(Mask);
	return MX_ADC_OK;
}

/* 停止正在运行的采样，校准期间返回忙。 */
uint8_t MX_ADC_Stop_DMA(uint32_t Adc)
{
	sMxAdc_ConfigType *Config = ADC_GetConfig(Adc);
	if(NULL == Config)
	{
		return MX_ADC_ERROR;
	}

	uint32_t Mask = __get_PRIMASK();
	__disable_irq();
	if(MX_ADC_STARTING == Config->State)
	{
		__set_PRIMASK(Mask);
		return MX_ADC_BUSY;
	}
	if(MX_ADC_RUNNING == Config->State)
	{
		ADC_StopDma(Adc, Config);
	}
	__set_PRIMASK(Mask);
	return MX_ADC_OK;
}

/* 合并处理 ADC 溢出和 DMA 中断。出错时优先停采，DMA 填满时转给旧式完成回调。 */
void MX_ADC_IRQHandler(uint32_t Adc)
{
	sMxAdc_ConfigType *Config = ADC_GetConfig(Adc);
	if((NULL == Config) || (MX_ADC_RUNNING != Config->State))
	{
		return;
	}
	if((SET == adc_interrupt_flag_get(Adc, ADC_INT_FLAG_ROVF)) ||
			(SET == dma_flag_get(DMA1, Config->Channel, ADC_DMA_ERRORS)))
	{
		(void)MX_ADC_Stop_DMA(Adc);
		MX_ADC_ErrorCallback(Adc);
	}else if (SET == dma_flag_get(DMA1, Config->Channel, DMA_FLAG_FTF))
	{
		dma_flag_clear(DMA1, Config->Channel, DMA_FLAG_FTF);
		MX_ADC_ConvCpltCallback(Adc);
	}
}

/* 上层覆盖此函数，按 Adc 区分哪组缓冲区已写满。 */
__attribute__((weak)) void MX_ADC_ConvCpltCallback(uint32_t Adc)
{
	(void)Adc;
}

/* 上层覆盖此函数，记录故障并决定是否重新启动采样。 */
__attribute__((weak)) void MX_ADC_ErrorCallback(uint32_t Adc)
{
	(void)Adc;
}
