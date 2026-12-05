/* Includes ------------------------------------------------------------------*/
#include "freertos_app.h"
#include "task.h"

/* Private define ------------------------------------------------------------*/
#define INIT_TASK_PRIO          tskIDLE_PRIORITY
#define APP_TASK_STACK_DEPTH    256U

/* Private variables ---------------------------------------------------------*/
TimerHandle_t myTimer01Handle;

/* Private function prototypes -----------------------------------------------*/
static void StartInitTask(void *argument);
static void Timer01Callback(TimerHandle_t timer);

/* 应用层提供 InitTask 后，由默认任务在网络接口注册完成后创建它。 */
extern void InitTask(void const *argument) __attribute__((weak));

/**
  * @brief  在 EB 默认任务完成 lwIP 初始化后，创建应用任务和周期软件定时器。
  * @note   myTimer01 创建后保持停止，由业务层按实际周期启动。
  */
void MX_FREERTOS_Init(void)
{
    myTimer01Handle = xTimerCreate("myTimer01", 1U, pdTRUE, NULL, Timer01Callback);
    configASSERT(myTimer01Handle != NULL);

    if(InitTask != NULL) {
        BaseType_t result = xTaskCreate(StartInitTask, "initTask", APP_TASK_STACK_DEPTH,
                                       NULL, INIT_TASK_PRIO, NULL);
        configASSERT(result == pdPASS);
    }
}

/* 保留旧版 InitTask 的参数类型，任务返回后释放 FreeRTOS 资源。 */
static void StartInitTask(void *argument)
{
    InitTask(argument);
    vTaskDelete(NULL);
}

/* 将 FreeRTOS 定时器回调转接到旧版的 Callback01 接口。 */
static void Timer01Callback(TimerHandle_t timer)
{
    (void)timer;
    Callback01(NULL);
}

/* 旧版回调为空，应用层可以提供实际的定时处理。 */
__attribute__((weak)) void Callback01(void const *argument)
{
    (void)argument;
}
