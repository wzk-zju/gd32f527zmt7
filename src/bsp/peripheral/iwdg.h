#ifndef BSP_PERIPHERAL_IWDG_H
#define BSP_PERIPHERAL_IWDG_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* APP 建立喂狗路径后启动 FWDGT。返回 false 表示 EB 配置或时钟未就绪。 */
bool MX_IWDG_Init(void);

/* 由 APP 监控任务调用。启动前及紧接着上次刷新时的调用会被忽略。 */
void MX_IWDG_ReloadCounter(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_PERIPHERAL_IWDG_H */
