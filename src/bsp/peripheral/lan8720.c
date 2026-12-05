/* Includes ------------------------------------------------------------------*/
#include "lan8720.h"
#include "gd32f527_init.h"

/* Private define ------------------------------------------------------------*/
#define LAN8720_ID1                  0x0007U
#define LAN8720_ID2                  0xC0F0U
#define LAN8720_ID2_MODEL_MASK       0xFFF0U
#define LAN8720_HCD_MASK             0x001CU
#define LAN8720_HCD_10M_HALF         0x0004U
#define LAN8720_HCD_10M_FULL         0x0014U
#define LAN8720_HCD_100M_HALF        0x0008U
#define LAN8720_HCD_100M_FULL        0x0018U
#define LAN8720_LINK_READY          (PHY_LINKED_STATUS | PHY_AUTONEGO_COMPLETE)

/* Private variables ---------------------------------------------------------*/
static uint16_t PHYAddress = UINT16_MAX;

/* 调度器启动前使用 SysTick 计时，退出时停止计数器。 */
static void LAN8720_BootDelayMs(uint32_t ms)
{
    SysTick->LOAD = (SystemCoreClock / 1000U) * ms - 1U;
    SysTick->VAL = 0U;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
    while((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0U) {
    }
    SysTick->CTRL = 0U;
}

/* PB0 拉低复位，释放后等待 PHY 提供稳定的 RMII 参考时钟。 */
void LAN8720_HardwareReset(void)
{
    gpio_bit_reset(MCU_RMII_RESET_B0_GPIO_PORT, MCU_RMII_RESET_B0_PIN);
    LAN8720_BootDelayMs(30U);
    gpio_bit_set(MCU_RMII_RESET_B0_GPIO_PORT, MCU_RMII_RESET_B0_PIN);
    LAN8720_BootDelayMs(20U);
}

static void LAN8720_ConfigureMDC(void)
{
    uint32_t clock = rcu_clock_freq_get(CK_AHB);
    uint32_t divider;

    if(clock <= 35000000U) {
        divider = ENET_MDC_HCLK_DIV16;
    } else if(clock <= 60000000U) {
        divider = ENET_MDC_HCLK_DIV26;
    } else if(clock <= 100000000U) {
        divider = ENET_MDC_HCLK_DIV42;
    } else if(clock <= 150000000U) {
        divider = ENET_MDC_HCLK_DIV62;
    } else {
        divider = ENET_MDC_HCLK_DIV102;
    }

    ENET_MAC_PHY_CTL = (ENET_MAC_PHY_CTL & ~ENET_MAC_PHY_CTL_CLR) | divider;
}

/* 根据 PHYAD0 的绑带状态检查地址 0、1，读取标识寄存器确认型号。 */
static ErrStatus LAN8720_Probe(void)
{
    uint16_t id1;
    uint16_t id2;

    PHYAddress = UINT16_MAX;
    for(uint16_t address = 0U; address <= 1U; ++address) {
        if(enet_phy_write_read(ENET_PHY_READ, address, LAN8720_REG_ID1, &id1) == SUCCESS &&
           enet_phy_write_read(ENET_PHY_READ, address, LAN8720_REG_ID2, &id2) == SUCCESS &&
           id1 == LAN8720_ID1 && (id2 & LAN8720_ID2_MODEL_MASK) == LAN8720_ID2) {
            PHYAddress = address;
            return SUCCESS;
        }
    }
    return ERROR;
}

/**
  * @brief  在 EB 已配置 RMII 和完成 ENET 软件复位后，初始化 LAN8720 和 MAC。
  * @note   自协商异步进行，插入网线后由 lwIP 链路监测启动收发。
  */
ErrStatus LAN8720_ENET_Init(enet_mediamode_enum media, enet_chksumconf_enum checksum,
                            enet_frmrecept_enum reception)
{
    gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_PULLUP, GPIO_PIN_2);
    LAN8720_ConfigureMDC();
    if(LAN8720_Probe() != SUCCESS) {
        return ERROR;
    }

    /* 保留 GD 标准库的普通描述符、DMA 突发和存储转发配置。 */
    ENET_DMA_BCTL = ENET_ADDRESS_ALIGN_ENABLE | ENET_ARBITRATION_RXTX_2_1 |
                    ENET_RXDP_32BEAT | ENET_PGBL_32BEAT | ENET_RXTX_DIFFERENT_PGBL |
                    ENET_FIXED_BURST_ENABLE | ENET_NORMAL_DESCRIPTOR;
    enet_dma_feature_enable(ENET_RX_MODE_STOREFORWARD | ENET_TX_MODE_STOREFORWARD |
                            ((uint32_t)checksum & ENET_DMA_CTL_DTCERFD));
    ENET_MAC_CFG = ENET_CARRIERSENSE_DISABLE |
                   ((uint32_t)media & (ENET_MAC_CFG_SPD | ENET_MAC_CFG_DPM)) |
                   ((uint32_t)checksum & ENET_MAC_CFG_IPFCO);
    ENET_MAC_FRMF |= (uint32_t)reception;
    ENET_MAC_FCTL |= ENET_ZERO_QUANTA_PAUSE_DISABLE;
    ENET_MAC_INTMSK |= ENET_MAC_INTMSK_TMSTIM | ENET_MAC_INTMSK_WUMIM;
    ENET_MSC_RINTMSK |= ENET_MSC_RINTMSK_RFAEIM | ENET_MSC_RINTMSK_RFCEIM |
                        ENET_MSC_RINTMSK_RGUFIM;
    ENET_MSC_TINTMSK |= ENET_MSC_TINTMSK_TGFIM | ENET_MSC_TINTMSK_TGFMSCIM |
                        ENET_MSC_TINTMSK_TGFSCIM;

    return LAN8720_WriteRegister(PHY_REG_BCR, PHY_AUTONEGOTIATION | PHY_RESTART_AUTONEGOTIATION);
}

ErrStatus LAN8720_ReadRegister(uint16_t reg, uint16_t *value)
{
    if(PHYAddress == UINT16_MAX ||
       enet_phy_write_read(ENET_PHY_READ, PHYAddress, reg, value) != SUCCESS ||
       *value == UINT16_MAX) {
        return ERROR;
    }
    return SUCCESS;
}

ErrStatus LAN8720_WriteRegister(uint16_t reg, uint16_t value)
{
    if(PHYAddress == UINT16_MAX) {
        return ERROR;
    }
    return enet_phy_write_read(ENET_PHY_WRITE, PHYAddress, reg, &value);
}

/* 从 LAN8720 寄存器 31 读取协商后的速率和双工组合。 */
ErrStatus LAN8720_ReadLinkMode(uint32_t *mac_mode)
{
    uint16_t control;
    uint16_t status;

    if(LAN8720_ReadRegister(PHY_REG_BCR, &control) != SUCCESS || (control & PHY_RESET) != 0U) {
        return ERROR;
    }
    if((control & PHY_AUTONEGOTIATION) == 0U) {
        LAN8720_WriteRegister(PHY_REG_BCR, PHY_AUTONEGOTIATION | PHY_RESTART_AUTONEGOTIATION);
        return ERROR;
    }
    /* BSR 的链路位会锁存断开状态，第二次读取才是当前值。 */
    if(LAN8720_ReadRegister(PHY_REG_BSR, &status) != SUCCESS ||
       LAN8720_ReadRegister(PHY_REG_BSR, &status) != SUCCESS ||
       (status & LAN8720_LINK_READY) != LAN8720_LINK_READY ||
       LAN8720_ReadRegister(LAN8720_REG_SR, &status) != SUCCESS) {
        return ERROR;
    }

    switch(status & LAN8720_HCD_MASK) {
    case LAN8720_HCD_10M_HALF:
        *mac_mode = ENET_10M_HALFDUPLEX;
        break;
    case LAN8720_HCD_10M_FULL:
        *mac_mode = ENET_10M_FULLDUPLEX;
        break;
    case LAN8720_HCD_100M_HALF:
        *mac_mode = ENET_100M_HALFDUPLEX;
        break;
    case LAN8720_HCD_100M_FULL:
        *mac_mode = ENET_100M_FULLDUPLEX;
        break;
    default:
        return ERROR;
    }
    return SUCCESS;
}
