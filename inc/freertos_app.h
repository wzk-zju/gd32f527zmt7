#ifndef FREERTOS_APP_H
#define FREERTOS_APP_H

#include "FreeRTOS.h"
#include "timers.h"

extern TimerHandle_t myTimer01Handle;

void MX_FREERTOS_Init(void);
void InitTask(void const *argument);
void Callback01(void const *argument);

#endif
