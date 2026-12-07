#include "usart.h"
#include "bsp_timer.h"
#include "gd32f527_init.h"
#include "gpio.h"
#include <stdbool.h>
#include <stddef.h>

#define USART_RX_ERRORS  (USART_STAT0_PERR | USART_STAT0_FERR | USART_STAT0_NERR | USART_STAT0_ORERR)
#define USART_DMA_ERRORS (DMA_FLAG_FEE | DMA_FLAG_SDE | DMA_FLAG_TAE)
#define USART_DMA_FLAGS  (USART_DMA_ERRORS | DMA_FLAG_FTF | DMA_FLAG_HTF)
#define USART_DMA_IRQS   (DMA_INT_SDE | DMA_INT_TAE | DMA_INT_FTF | DMA_INT_FEE)

typedef enum {
    TX_IDLE = 0,
    TX_POLLING,
    TX_DMA_BUSY,
    TX_DMA_DRAIN,
    TX_DMA_DRAIN_ERR
} tx_state_t;

struct BSP_UART_DMA_Handle {
    uint32_t usart;
    dma_channel_enum ch;
    dma_subperipheral_enum subperi;
    uint32_t dir;
    IRQn_Type irq;
};

typedef struct {
    uint32_t usart;
    UART_HandleTypeDef *hal;
    void (*hw_init)(void);
    void (*hw_deinit)(void);
    void (*set_dir)(eDoIf_LevelType level);
    volatile bool rx_busy;
    volatile tx_state_t tx_state;
    uint16_t tx_len;
} uart_port_t;

static DMA_HandleTypeDef s_u0_rx_dma = {USART0, DMA_CH5, DMA_SUBPERI4, DMA_PERIPH_TO_MEMORY, DMA1_Channel5_IRQn};
static DMA_HandleTypeDef s_u0_tx_dma = {USART0, DMA_CH7, DMA_SUBPERI4, DMA_MEMORY_TO_PERIPH, DMA1_Channel7_IRQn};
static DMA_HandleTypeDef s_u5_rx_dma = {USART5, DMA_CH2, DMA_SUBPERI5, DMA_PERIPH_TO_MEMORY, DMA1_Channel2_IRQn};
static DMA_HandleTypeDef s_u5_tx_dma = {USART5, DMA_CH6, DMA_SUBPERI5, DMA_MEMORY_TO_PERIPH, DMA1_Channel6_IRQn};

UART_HandleTypeDef huart1 = {.Instance = USART0, .hdmarx = &s_u0_rx_dma, .hdmatx = &s_u0_tx_dma};
UART_HandleTypeDef huart6 = {.Instance = USART5, .hdmarx = &s_u5_rx_dma, .hdmatx = &s_u5_tx_dma};

static uart_port_t s_ports[] = {
    {USART0, &huart1, msd_usart0_init, msd_usart0_deinit, NULL,               false, TX_IDLE, 0U},
    {USART5, &huart6, msd_usart5_init, msd_usart5_deinit, MX_RS485_DIR_DoOut, false, TX_IDLE, 0U},
};

/* ---------------- 内部基础工具 ---------------- */

static inline uint32_t irq_lock(void) {
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    return mask;
}

static inline void irq_unlock(uint32_t mask) {
    __set_PRIMASK(mask);
}

static uart_port_t *get_port_by_usart(uint32_t usart) {
    for (size_t i = 0; i < (sizeof(s_ports) / sizeof(s_ports[0])); ++i) {
        if (s_ports[i].usart == usart) {
            return &s_ports[i];
        }
    }
    return NULL;
}

static uart_port_t *get_port_by_hal(const UART_HandleTypeDef *huart) {
    if (huart == NULL) {
        return NULL;
    }
    uart_port_t *p = get_port_by_usart(huart->Instance);
    return (p != NULL && p->hal == huart) ? p : NULL;
}

static void clear_rx_data(uint32_t usart) {
    (void)USART_STAT0(usart);
    (void)usart_data_receive(usart);
}

static void dma_stop(dma_channel_enum ch) {
    dma_interrupt_disable(DMA1, ch, USART_DMA_IRQS);
    dma_channel_disable(DMA1, ch);
    while ((DMA_CHCTL(DMA1, ch) & DMA_CHXCTL_CHEN) != 0U) {
    }
    dma_flag_clear(DMA1, ch, USART_DMA_FLAGS);
}

static void dma_start(dma_channel_enum ch, const uint8_t *buf, uint16_t len) {
    dma_flag_clear(DMA1, ch, USART_DMA_FLAGS);
    dma_memory_address_config(DMA1, ch, DMA_MEMORY_0, (uint32_t)(uintptr_t)buf);
    dma_transfer_number_config(DMA1, ch, len);
    dma_interrupt_enable(DMA1, ch, USART_DMA_IRQS);
    dma_channel_enable(DMA1, ch);
}

static void stop_rx_internal(uart_port_t *p) {
    usart_interrupt_disable(p->usart, USART_INT_ERR | USART_INT_PERR);
    usart_dma_receive_config(p->usart, USART_DENR_DISABLE);
    dma_stop(p->hal->hdmarx->ch);
    p->rx_busy = false;
}

static void finish_tx_internal(uart_port_t *p) {
    usart_interrupt_disable(p->usart, USART_INT_TC);
    usart_flag_clear(p->usart, USART_FLAG_TC);
    if (p->set_dir != NULL) {
        p->set_dir(DO_LEVEL_LOW);
    }
    p->tx_state = TX_IDLE;
}

static bool is_hw_ready(uint32_t usart, const DMA_HandleTypeDef *dma) {
    return ((USART_CTL0(usart) & USART_CTL0_UEN) != 0U) &&
           (dma != NULL) &&
           (DMA_CHPADDR(DMA1, dma->ch) == (uint32_t)(uintptr_t)&USART_DATA(usart));
}

/* ---------------- 对外 STM32 HAL 兼容接口 ---------------- */

HAL_StatusTypeDef HAL_UART_Init(UART_HandleTypeDef *huart) {
    uart_port_t *p = get_port_by_hal(huart);
    if (p == NULL) {
        return HAL_ERROR;
    }
    uint32_t mask = irq_lock();
    if (p->rx_busy || p->tx_state != TX_IDLE) {
        irq_unlock(mask);
        return HAL_BUSY;
    }
    p->hw_init();
    huart->ErrorCode = HAL_UART_ERROR_NONE;
    irq_unlock(mask);
    return HAL_OK;
}

HAL_StatusTypeDef HAL_UART_DeInit(UART_HandleTypeDef *huart) {
    uart_port_t *p = get_port_by_hal(huart);
    if (p == NULL) {
        return HAL_ERROR;
    }
    uint32_t mask = irq_lock();
    if (p->tx_state == TX_POLLING) {
        irq_unlock(mask);
        return HAL_BUSY;
    }
    if ((USART_CTL0(p->usart) & USART_CTL0_UEN) != 0U) {
        stop_rx_internal(p);
        usart_dma_transmit_config(p->usart, USART_DENT_DISABLE);
        dma_stop(huart->hdmatx->ch);
        finish_tx_internal(p);
        p->hw_deinit();
        NVIC_ClearPendingIRQ((p->usart == USART0) ? USART0_IRQn : USART5_IRQn);
        NVIC_ClearPendingIRQ(huart->hdmarx->Irq);
        NVIC_ClearPendingIRQ(huart->hdmatx->Irq);
    }
    huart->ErrorCode = HAL_UART_ERROR_NONE;
    irq_unlock(mask);
    return HAL_OK;
}

HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *huart, const uint8_t *pData, uint16_t Size, uint32_t Timeout) {
    uart_port_t *p = get_port_by_hal(huart);
    if (p == NULL || pData == NULL || Size == 0U) {
        return HAL_ERROR;
    }

    uint32_t mask = irq_lock();
    if (p->tx_state != TX_IDLE) {
        irq_unlock(mask);
        return HAL_BUSY;
    }
    if ((USART_CTL0(p->usart) & USART_CTL0_UEN) == 0U) {
        irq_unlock(mask);
        return HAL_ERROR;
    }
    p->tx_state = TX_POLLING;
    if (p->set_dir != NULL) {
        p->set_dir(DO_LEVEL_HIGH);
    }
    irq_unlock(mask);

    const uint32_t start = HAL_GetTick();
    HAL_StatusTypeDef status = HAL_OK;

    for (uint16_t i = 0; i < Size; ++i) {
        while (RESET == usart_flag_get(p->usart, USART_FLAG_TBE)) {
            if ((Timeout != HAL_MAX_DELAY) && ((HAL_GetTick() - start) > Timeout)) {
                status = HAL_TIMEOUT;
                goto exit;
            }
        }
        usart_data_transmit(p->usart, pData[i]);
    }

    while (RESET == usart_flag_get(p->usart, USART_FLAG_TC)) {
        if ((Timeout != HAL_MAX_DELAY) && ((HAL_GetTick() - start) > Timeout)) {
            status = HAL_TIMEOUT;
            break;
        }
    }

exit:
    if (p->set_dir != NULL) {
        p->set_dir(DO_LEVEL_LOW);
    }
    p->tx_state = TX_IDLE;
    return status;
}

HAL_StatusTypeDef HAL_UART_Receive_DMA(UART_HandleTypeDef *huart, uint8_t *pData, uint16_t Size) {
    uart_port_t *p = get_port_by_hal(huart);
    if (p == NULL || pData == NULL || Size == 0U) {
        return HAL_ERROR;
    }

    uint32_t mask = irq_lock();
    if (p->rx_busy) {
        irq_unlock(mask);
        return HAL_BUSY;
    }
    if (!is_hw_ready(p->usart, huart->hdmarx)) {
        irq_unlock(mask);
        return HAL_ERROR;
    }

    huart->ErrorCode = HAL_UART_ERROR_NONE;
    if ((USART_STAT0(p->usart) & USART_RX_ERRORS) != 0U) {
        clear_rx_data(p->usart);
    }
    p->rx_busy = true;
    usart_interrupt_enable(p->usart, USART_INT_ERR | USART_INT_PERR);
    dma_start(huart->hdmarx->ch, pData, Size);
    usart_dma_receive_config(p->usart, USART_DENR_ENABLE);
    irq_unlock(mask);
    return HAL_OK;
}

HAL_StatusTypeDef HAL_UART_Transmit_DMA(UART_HandleTypeDef *huart, const uint8_t *pData, uint16_t Size) {
    uart_port_t *p = get_port_by_hal(huart);
    if (p == NULL || pData == NULL || Size == 0U) {
        return HAL_ERROR;
    }

    uint32_t mask = irq_lock();
    if (p->tx_state != TX_IDLE) {
        irq_unlock(mask);
        return HAL_BUSY;
    }
    if (!is_hw_ready(p->usart, huart->hdmatx)) {
        irq_unlock(mask);
        return HAL_ERROR;
    }

    p->tx_len = Size;
    p->tx_state = TX_DMA_BUSY;
    if (p->set_dir != NULL) {
        p->set_dir(DO_LEVEL_HIGH);
    }
    usart_flag_clear(p->usart, USART_FLAG_TC);
    dma_start(huart->hdmatx->ch, pData, Size);
    usart_dma_transmit_config(p->usart, USART_DENT_ENABLE);
    irq_unlock(mask);
    return HAL_OK;
}

HAL_StatusTypeDef HAL_UART_AbortReceive(UART_HandleTypeDef *huart) {
    uart_port_t *p = get_port_by_hal(huart);
    if (p == NULL) {
        return HAL_ERROR;
    }
    uint32_t mask = irq_lock();
    stop_rx_internal(p);
    clear_rx_data(p->usart);
    irq_unlock(mask);
    return HAL_OK;
}

static HAL_StatusTypeDef config_dma(DMA_HandleTypeDef *hdma, bool init) {
    if (hdma == NULL) {
        return HAL_ERROR;
    }
    uart_port_t *p = get_port_by_usart(hdma->usart);
    if (p == NULL || (p->hal->hdmarx != hdma && p->hal->hdmatx != hdma)) {
        return HAL_ERROR;
    }

    uint32_t mask = irq_lock();
    bool busy = (hdma->dir == DMA_PERIPH_TO_MEMORY) ? p->rx_busy : (p->tx_state != TX_IDLE);
    if (busy) {
        irq_unlock(mask);
        return HAL_BUSY;
    }

    dma_stop(hdma->ch);
    dma_deinit(DMA1, hdma->ch);
    if (init) {
        dma_single_data_parameter_struct cfg;
        dma_single_data_para_struct_init(&cfg);
        cfg.periph_addr = (uint32_t)(uintptr_t)&USART_DATA(hdma->usart);
        cfg.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
        cfg.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
        cfg.priority = DMA_PRIORITY_MEDIUM;
        cfg.direction = hdma->dir;
        dma_single_data_mode_init(DMA1, hdma->ch, &cfg);
        dma_channel_subperipheral_select(DMA1, hdma->ch, hdma->subperi);
    }
    irq_unlock(mask);
    return HAL_OK;
}

HAL_StatusTypeDef HAL_DMA_Init(DMA_HandleTypeDef *hdma) {
    return config_dma(hdma, true);
}

HAL_StatusTypeDef HAL_DMA_DeInit(DMA_HandleTypeDef *hdma) {
    return config_dma(hdma, false);
}

uint32_t HAL_DMA_GetCounter(const DMA_HandleTypeDef *hdma) {
    return (hdma != NULL) ? dma_transfer_number_get(DMA1, hdma->ch) : 0U;
}

void HAL_UART_ClearFlag(UART_HandleTypeDef *huart, uint32_t Flag) {
    uart_port_t *p = get_port_by_hal(huart);
    if (p == NULL || (Flag & UART_FLAG_ORE) == 0U) {
        return;
    }
    uint32_t mask = irq_lock();
    if ((USART_STAT0(p->usart) & USART_STAT0_ORERR) != 0U) {
        clear_rx_data(p->usart);
    }
    irq_unlock(mask);
}

/* ---------------- 弱回调与中断处理 ---------------- */

__attribute__((weak)) void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) { (void)huart; }
__attribute__((weak)) void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart) { (void)huart; }
__attribute__((weak)) void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)  { (void)huart; }

static bool handle_rx_error(uart_port_t *p) {
    if (!p->rx_busy) {
        return false;
    }
    uint32_t stat = USART_STAT0(p->usart) & USART_RX_ERRORS;
    if (stat == 0U) {
        return false;
    }
    stop_rx_internal(p);
    clear_rx_data(p->usart);
    p->hal->ErrorCode = ((stat & USART_STAT0_PERR)  ? HAL_UART_ERROR_PE  : 0U) |
                        ((stat & USART_STAT0_FERR)  ? HAL_UART_ERROR_FE  : 0U) |
                        ((stat & USART_STAT0_NERR)  ? HAL_UART_ERROR_NE  : 0U) |
                        ((stat & USART_STAT0_ORERR) ? HAL_UART_ERROR_ORE : 0U);
    HAL_UART_ErrorCallback(p->hal);
    return true;
}

void MX_USART_RxDMA_IRQHandler(uint32_t Usart) {
    uart_port_t *p = get_port_by_usart(Usart);
    if (p == NULL || !p->rx_busy || handle_rx_error(p)) {
        return;
    }
    dma_channel_enum ch = p->hal->hdmarx->ch;
    if (SET == dma_flag_get(DMA1, ch, USART_DMA_ERRORS)) {
        stop_rx_internal(p);
        clear_rx_data(p->usart);
        p->hal->ErrorCode = HAL_UART_ERROR_DMA;
        HAL_UART_ErrorCallback(p->hal);
    } else if (SET == dma_flag_get(DMA1, ch, DMA_FLAG_FTF)) {
        stop_rx_internal(p);
        HAL_UART_RxCpltCallback(p->hal);
    }
}

void MX_USART_TxDMA_IRQHandler(uint32_t Usart) {
    uart_port_t *p = get_port_by_usart(Usart);
    if (p == NULL || p->tx_state != TX_DMA_BUSY) {
        return;
    }
    dma_channel_enum ch = p->hal->hdmatx->ch;
    bool err = (SET == dma_flag_get(DMA1, ch, USART_DMA_ERRORS));
    if (!err && (SET != dma_flag_get(DMA1, ch, DMA_FLAG_FTF))) {
        return;
    }

    usart_dma_transmit_config(p->usart, USART_DENT_DISABLE);
    dma_stop(ch);
    if (err && (p->tx_len == dma_transfer_number_get(DMA1, ch))) {
        finish_tx_internal(p);
        p->hal->ErrorCode = HAL_UART_ERROR_DMA;
        HAL_UART_ErrorCallback(p->hal);
    } else {
        p->tx_state = err ? TX_DMA_DRAIN_ERR : TX_DMA_DRAIN;
        usart_interrupt_enable(p->usart, USART_INT_TC);
    }
}

void MX_USART_IRQHandler(uint32_t Usart) {
    uart_port_t *p = get_port_by_usart(Usart);
    if (p == NULL) {
        return;
    }
    (void)handle_rx_error(p);

    if ((p->tx_state == TX_DMA_DRAIN || p->tx_state == TX_DMA_DRAIN_ERR) &&
        (SET == usart_interrupt_flag_get(p->usart, USART_INT_FLAG_TC))) {
        bool err = (p->tx_state == TX_DMA_DRAIN_ERR);
        finish_tx_internal(p);
        if (err) {
            p->hal->ErrorCode = HAL_UART_ERROR_DMA;
            HAL_UART_ErrorCallback(p->hal);
        } else {
            HAL_UART_TxCpltCallback(p->hal);
        }
    }
}