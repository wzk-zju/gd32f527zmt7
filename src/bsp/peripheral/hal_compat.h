#ifndef BSP_PERIPHERAL_HAL_COMPAT_H
#define BSP_PERIPHERAL_HAL_COMPAT_H

#include <stdint.h>

#define HAL_MAX_DELAY UINT32_MAX

/* 保留旧设备驱动使用的状态类型和值，底层由 GD32 标准库实现。 */
typedef enum
{
	HAL_OK = 0,
	HAL_ERROR,
	HAL_BUSY,
	HAL_TIMEOUT
}HAL_StatusTypeDef;

#endif /* BSP_PERIPHERAL_HAL_COMPAT_H */
