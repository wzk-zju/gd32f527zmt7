#include "spi.h"
#include "gd32f527_init.h"
#include <stddef.h>

#define SPI_ERROR_FLAGS (SPI_FLAG_RXORERR | SPI_FLAG_CONFERR | SPI_FLAG_CRCERR | SPI_FLAG_FERR)
#define SPI_DMA_ERRORS  (DMA_FLAG_FEE | DMA_FLAG_SDE | DMA_FLAG_TAE)
#define SPI_DMA_FLAGS   (SPI_DMA_ERRORS | DMA_FLAG_FTF | DMA_FLAG_HTF)
#define SPI_DMA_IRQS    (DMA_INT_SDE | DMA_INT_TAE | DMA_INT_FTF | DMA_INT_FEE)

#define SPI_DMA_RX_DONE 0x01U
#define SPI_DMA_TX_DONE 0x02U

typedef enum
{
    SPI_XFER_NONE = 0,
    SPI_XFER_TX,
    SPI_XFER_RX,
    SPI_XFER_TX_RX
} spi_xfer_dir_t;

typedef struct
{
    uint32_t spi;
    uint32_t dma;
    dma_channel_enum rx_ch;
    dma_channel_enum tx_ch;
    SPI_HandleTypeDef *hal;
    void (*hw_init)(void);
    volatile spi_xfer_dir_t dir;
    volatile uint8_t dma_done;
} spi_bus_ctx_t;

SPI_HandleTypeDef hspi1 = {.Instance = SPI0, .State = HAL_SPI_STATE_READY, .ErrorCode = HAL_SPI_ERROR_NONE};
SPI_HandleTypeDef hspi2 = {.Instance = SPI1, .State = HAL_SPI_STATE_READY, .ErrorCode = HAL_SPI_ERROR_NONE};
SPI_HandleTypeDef hspi3 = {.Instance = SPI2, .State = HAL_SPI_STATE_READY, .ErrorCode = HAL_SPI_ERROR_NONE};

static spi_bus_ctx_t s_buses[MX_SPI_BUS_COUNT] =
{
    [MX_SPI_BUS_0] = {SPI0, DMA1, DMA_CH0, DMA_CH3, &hspi1, msd_spi0_init, SPI_XFER_NONE, 0U},
    [MX_SPI_BUS_1] = {SPI1, DMA0, DMA_CH3, DMA_CH4, &hspi2, msd_spi1_init, SPI_XFER_NONE, 0U},
    [MX_SPI_BUS_2] = {SPI2, DMA0, DMA_CH0, DMA_CH7, &hspi3, msd_spi2_init, SPI_XFER_NONE, 0U},
};

/* 用于仅接收(Receive_DMA)或上层传入 (uint8_t*)0xFF 时的哑发送字节，以及仅发送时的哑接收桶 */
static const uint8_t s_dummy_tx = 0xFFU;
static uint8_t s_dummy_rx;

/* ---------------- 内部基础工具 ---------------- */

static inline uint32_t irq_lock(void)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    return mask;
}

static inline void irq_unlock(uint32_t mask)
{
    __set_PRIMASK(mask);
}

static spi_bus_ctx_t *get_bus_by_hal(const SPI_HandleTypeDef *hspi)
{
    if (hspi == NULL)
    {
        return NULL;
    }
    for (size_t i = 0; i < MX_SPI_BUS_COUNT; ++i)
    {
        if (s_buses[i].hal == hspi)
        {
            return &s_buses[i];
        }
    }
    return NULL;
}

static void dma_stop_ch(uint32_t dma, dma_channel_enum ch)
{
    dma_interrupt_disable(dma, ch, SPI_DMA_IRQS);
    dma_channel_disable(dma, ch);
    while ((DMA_CHCTL(dma, ch) & DMA_CHXCTL_CHEN) != 0U)
    {
    }
    dma_flag_clear(dma, ch, SPI_DMA_FLAGS);
}

static void dma_start_ch(uint32_t dma, dma_channel_enum ch, uint32_t mem_addr, uint16_t size, bool mem_inc)
{
    dma_flag_clear(dma, ch, SPI_DMA_FLAGS);
    if (mem_inc)
    {
        dma_memory_address_generation_config(dma, ch, DMA_MEMORY_INCREASE_ENABLE);
    }
    else
    {
        dma_memory_address_generation_config(dma, ch, DMA_MEMORY_INCREASE_DISABLE);
    }
    dma_memory_address_config(dma, ch, DMA_MEMORY_0, mem_addr);
    dma_transfer_number_config(dma, ch, size);
    dma_interrupt_enable(dma, ch, SPI_DMA_IRQS);
    dma_channel_enable(dma, ch);
}

static void clear_spi_rx_and_ovr(uint32_t spi)
{
    while (SET == spi_i2s_flag_get(spi, SPI_FLAG_RBNE))
    {
        (void)spi_i2s_data_receive(spi);
    }
    if (SET == spi_i2s_flag_get(spi, SPI_FLAG_RXORERR))
    {
        (void)spi_i2s_data_receive(spi);
        (void)SPI_STAT(spi);
    }
}

static void stop_spi_dma_all(const spi_bus_ctx_t *bus)
{
    spi_dma_disable(bus->spi, SPI_DMA_TRANSMIT);
    spi_dma_disable(bus->spi, SPI_DMA_RECEIVE);
    spi_i2s_interrupt_disable(bus->spi, SPI_I2S_INT_ERR);
    dma_stop_ch(bus->dma, bus->rx_ch);
    dma_stop_ch(bus->dma, bus->tx_ch);
}

/* 统一启动全双工 DMA：主机必须同时驱动 RX 和 TX 通道以产生时钟并排空接收寄存器 */
static HAL_StatusTypeDef start_dma_xfer(SPI_HandleTypeDef *hspi, const uint8_t *tx, uint8_t *rx,
                                        uint16_t size, spi_xfer_dir_t dir, HAL_SPI_StateTypeDef busy_state)
{
    spi_bus_ctx_t *bus = get_bus_by_hal(hspi);
    if (bus == NULL || size == 0U)
    {
        return HAL_ERROR;
    }

    uint32_t mask = irq_lock();
    if (hspi->State != HAL_SPI_STATE_READY)
    {
        irq_unlock(mask);
        return HAL_BUSY;
    }

    /* 检查 SPI 是否已使能 */
    if ((SPI_CTL0(bus->spi) & SPI_CTL0_SPIEN) == 0U)
    {
        irq_unlock(mask);
        return HAL_ERROR;
    }

    hspi->State = busy_state;
    hspi->ErrorCode = HAL_SPI_ERROR_NONE;
    bus->dir = dir;
    bus->dma_done = 0U;

    clear_spi_rx_and_ovr(bus->spi);

    /* 处理上层可能传入 NULL 或如 (uint8_t *)0xFF 的非指针地址 */
    bool tx_valid = ((uintptr_t)tx >= 0x1000U);
    bool rx_valid = (rx != NULL);

    uint32_t tx_addr = tx_valid ? (uint32_t)(uintptr_t)tx : (uint32_t)(uintptr_t)&s_dummy_tx;
    uint32_t rx_addr = rx_valid ? (uint32_t)(uintptr_t)rx : (uint32_t)(uintptr_t)&s_dummy_rx;

    /* RX 先就绪，再开 TX，避免高速下首字节溢出 */
    dma_start_ch(bus->dma, bus->rx_ch, rx_addr, size, rx_valid);
    dma_start_ch(bus->dma, bus->tx_ch, tx_addr, size, tx_valid);

    spi_i2s_interrupt_enable(bus->spi, SPI_I2S_INT_ERR);
    spi_dma_enable(bus->spi, SPI_DMA_RECEIVE);
    spi_dma_enable(bus->spi, SPI_DMA_TRANSMIT);

    irq_unlock(mask);
    return HAL_OK;
}

/* ---------------- 对外 STM32 HAL 兼容接口 ---------------- */

HAL_StatusTypeDef HAL_SPI_Transmit_DMA(SPI_HandleTypeDef *hspi, uint8_t *pData, uint16_t Size)
{
    if (pData == NULL)
    {
        return HAL_ERROR;
    }
    return start_dma_xfer(hspi, pData, NULL, Size, SPI_XFER_TX, HAL_SPI_STATE_BUSY_TX);
}

HAL_StatusTypeDef HAL_SPI_Receive_DMA(SPI_HandleTypeDef *hspi, uint8_t *pData, uint16_t Size)
{
    if (pData == NULL)
    {
        return HAL_ERROR;
    }
    return start_dma_xfer(hspi, NULL, pData, Size, SPI_XFER_RX, HAL_SPI_STATE_BUSY_RX);
}

HAL_StatusTypeDef HAL_SPI_TransmitReceive_DMA(SPI_HandleTypeDef *hspi, uint8_t *pTxData, uint8_t *pRxData, uint16_t Size)
{
    if (pTxData == NULL || pRxData == NULL)
    {
        return HAL_ERROR;
    }
    return start_dma_xfer(hspi, pTxData, pRxData, Size, SPI_XFER_TX_RX, HAL_SPI_STATE_BUSY_TX_RX);
}

HAL_SPI_StateTypeDef HAL_SPI_GetState(const SPI_HandleTypeDef *hspi)
{
    return (hspi != NULL) ? hspi->State : HAL_SPI_STATE_RESET;
}

/* ---------------- 弱定义回调函数 ---------------- */

__attribute__((weak)) void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi)   { (void)hspi; }
__attribute__((weak)) void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef *hspi)   { (void)hspi; }
__attribute__((weak)) void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi) { (void)hspi; }
__attribute__((weak)) void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *hspi)    { (void)hspi; }

/* ---------------- 中断处理函数 ---------------- */

void MX_SPI_IRQHandler(eMxSpi_BusType Bus)
{
    if ((unsigned int)Bus >= MX_SPI_BUS_COUNT)
    {
        return;
    }

    spi_bus_ctx_t *bus = &s_buses[Bus];
    SPI_HandleTypeDef *hspi = bus->hal;

    if (bus->dir == SPI_XFER_NONE)
    {
        return;
    }

    bool spi_err = (SET == spi_i2s_flag_get(bus->spi, SPI_ERROR_FLAGS));
    bool dma_err = (SET == dma_flag_get(bus->dma, bus->rx_ch, SPI_DMA_ERRORS)) ||
                   (SET == dma_flag_get(bus->dma, bus->tx_ch, SPI_DMA_ERRORS));

    if (SET == dma_flag_get(bus->dma, bus->rx_ch, DMA_FLAG_FTF))
    {
        dma_flag_clear(bus->dma, bus->rx_ch, DMA_FLAG_FTF);
        bus->dma_done |= SPI_DMA_RX_DONE;
    }
    if (SET == dma_flag_get(bus->dma, bus->tx_ch, DMA_FLAG_FTF))
    {
        dma_flag_clear(bus->dma, bus->tx_ch, DMA_FLAG_FTF);
        bus->dma_done |= SPI_DMA_TX_DONE;
    }

    if (spi_err || dma_err)
    {
        spi_xfer_dir_t prev_dir = bus->dir;
        (void)prev_dir;
        stop_spi_dma_all(bus);
        clear_spi_rx_and_ovr(bus->spi);

        uint32_t err = dma_err ? HAL_SPI_ERROR_DMA : HAL_SPI_ERROR_NONE;
        if (SET == spi_i2s_flag_get(bus->spi, SPI_FLAG_RXORERR)) { err |= HAL_SPI_ERROR_OVR; }
        if (SET == spi_i2s_flag_get(bus->spi, SPI_FLAG_CONFERR)) { err |= HAL_SPI_ERROR_MODF; }
        if (SET == spi_i2s_flag_get(bus->spi, SPI_FLAG_CRCERR))  { err |= HAL_SPI_ERROR_CRC; }
        if (SET == spi_i2s_flag_get(bus->spi, SPI_FLAG_FERR))    { err |= HAL_SPI_ERROR_FRE; }

        bus->dir = SPI_XFER_NONE;
        hspi->ErrorCode = err;
        hspi->State = HAL_SPI_STATE_READY;
        HAL_SPI_ErrorCallback(hspi);
        return;
    }

    if ((bus->dma_done & (SPI_DMA_RX_DONE | SPI_DMA_TX_DONE)) == (SPI_DMA_RX_DONE | SPI_DMA_TX_DONE))
    {
        /* 等待最后一位时钟从移位寄存器完全发出（TRANS 标志清零），再通知上层释放片选 */
        while (SET == spi_i2s_flag_get(bus->spi, SPI_FLAG_TRANS))
        {
        }

        spi_xfer_dir_t done_dir = bus->dir;
        stop_spi_dma_all(bus);
        bus->dir = SPI_XFER_NONE;
        hspi->State = HAL_SPI_STATE_READY;

        switch (done_dir)
        {
        case SPI_XFER_TX:
            HAL_SPI_TxCpltCallback(hspi);
            break;
        case SPI_XFER_RX:
            HAL_SPI_RxCpltCallback(hspi);
            break;
        case SPI_XFER_TX_RX:
            HAL_SPI_TxRxCpltCallback(hspi);
            break;
        default:
            break;
        }
    }
}

void HAL_SPI_IRQHandler(SPI_HandleTypeDef *hspi)
{
    if (hspi == &hspi1)
    {
        MX_SPI_IRQHandler(MX_SPI_BUS_0);
    }
    else if (hspi == &hspi2)
    {
        MX_SPI_IRQHandler(MX_SPI_BUS_1);
    }
    else if (hspi == &hspi3)
    {
        MX_SPI_IRQHandler(MX_SPI_BUS_2);
    }
}