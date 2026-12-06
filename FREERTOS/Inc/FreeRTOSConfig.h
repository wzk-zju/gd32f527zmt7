/*
 * FREERTOS Kernel V11.1.0
 * Copyright (C) 2021 Amazon.com, Inc. or its affiliates. All Rights Reserved.
 *
 * SPDX-License-Identifier: MIT
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of
 * this software and associated documentation files (the "Software"), to deal in
 * the Software without restriction, including without limitation the rights to
 * use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
 * the Software, and to permit persons to whom the Software is furnished to do so,
 * subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
 * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * https://www.FREERTOS.org
 * https://github.com/FREERTOS
 *
 */

/*******************************************************************************
 * This file provides an example FREERTOSConfig.h header file, inclusive of an
 * abbreviated explanation of each configuration item.  Online and reference
 * documentation provides more information.
 * https://www.freertos.org/a00110.html
 *
 * Constant values enclosed in square brackets ('[' and ']') must be completed
 * before this file will build.
 *
 * Use the FREERTOSConfig.h supplied with the RTOS port in use rather than this
 * generic file, if one is available.
 ******************************************************************************/

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* External Includes*/
#if  defined(__ICCARM__) || defined(__CC_ARM) || defined(__TASKING__) || defined(__GNUC__)
#include <stdint.h>
extern uint32_t SystemCoreClock;
#endif
/* user code [External Includes] begin */

#include "bsp_timer.h"

/* user code [External Includes] end */

/* Private Type Definitions */
/* user code [Private Type Definitions] begin */

/* user code [Private Type Definitions] end */

/* Shared Macros */
/* Cortex M33 port configuration. */
#define configENABLE_MPU                              (0U)
#define configENABLE_FPU                              (1U)
#define configENABLE_TRUSTZONE                        (0U)

#define configUSE_PREEMPTION                          (1U)
#define configSUPPORT_STATIC_ALLOCATION               (0U)
#define configSUPPORT_DYNAMIC_ALLOCATION              (1U)
#define configCPU_CLOCK_HZ                            ((unsigned long)SystemCoreClock)
#define configTICK_RATE_HZ                            ((TickType_t)1000)
#define configTOTAL_HEAP_SIZE                         ((size_t)12288)
#define configMAX_PRIORITIES                          (8U)
#define configMAX_TASK_NAME_LEN                       (16U)
#define configMINIMAL_STACK_SIZE                      ((uint16_t)130)
#define configIDLE_SHOULD_YIELD                       (1U)
#define configQUEUE_REGISTRY_SIZE                     (8U)
#define configUSE_16_BIT_TICKS                        (0U)
#define configUSE_MUTEXES                             (1U)
#define configUSE_RECURSIVE_MUTEXES                   (1U)
#define configUSE_COUNTING_SEMAPHORES                 (1U)
#define configUSE_PORT_OPTIMISED_TASK_SELECTION       (0U)
#define configUSE_APPLICATION_TASK_TAG                (0U)

/* Scheduling behaviour related definitions. */
#define configUSE_PORT_OPTIMISED_TASK_SELECTION       (0U)
#define configUSE_TICKLESS_IDLE                       (0U)
#define configENABLE_BACKWARD_COMPATIBILITY           (1U)
#define configUSE_MINI_LIST_ITEM                      (1U)

/* configMESSAGE_BUFFER_LENGTH_TYPE sets the type used to store the length of
 * each message written to a FREERTOS message buffer (the length is also written to
 * the message buffer.)  Defaults to size_t if left undefined - but that may waste
 * space if messages never go above a length that could be held in a uint8_t. */
#define configMESSAGE_BUFFER_LENGTH_TYPE              size_t

/* Co-routine related definitions. */
#define configUSE_CO_ROUTINES                         (0U)
#define configMAX_CO_ROUTINE_PRIORITIES               (2U)

/* Software timer related definitions. */
#define configUSE_TIMERS                              (1U)
 #define configTIMER_TASK_PRIORITY                    (2U)
 #define configTIMER_TASK_STACK_DEPTH                 (128U)
 #define configTIMER_QUEUE_LENGTH                     (10U)

/* Hook and callback function related definitions. */
#define configUSE_IDLE_HOOK                           (0U)
#define configUSE_TICK_HOOK                           (0U)
#define configUSE_MALLOC_FAILED_HOOK                  (0U)
#define configUSE_DAEMON_TASK_STARTUP_HOOK            (0U)
#define configCHECK_FOR_STACK_OVERFLOW                (0U)


/* Run time and task stats gathering related definitions. */
#define configGENERATE_RUN_TIME_STATS                 (1U)
#define configUSE_STATS_FORMATTING_FUNCTIONS          (0U)
#define configUSE_TRACE_FACILITY                      (1U)


/* Set the following INCLUDE_* constants to 1 to incldue the named API function,
 * or 0 to exclude the named API function. */
#define INCLUDE_vTaskPrioritySet                      (1U)
#define INCLUDE_uxTaskPriorityGet                     (1U)
#define INCLUDE_vTaskDelete                           (1U)
#define INCLUDE_vTaskSuspend                          (1U)
#define INCLUDE_xResumeFromISR                        (1U)
#define INCLUDE_vTaskDelayUntil                       (1U)
#define INCLUDE_vTaskDelay                            (1U)
#define INCLUDE_xTaskGetSchedulerState                (1U)
#define INCLUDE_xTaskGetCurrentTaskHandle             (1U)
#define INCLUDE_uxTaskGetStackHighWaterMark           (0U)
#define INCLUDE_xTaskGetIdleTaskHandle                (0U)
#define INCLUDE_eTaskGetState                         (0U)
#define INCLUDE_xEventGroupSetBitFromISR              (1U)
#define INCLUDE_xTimerPendFunctionCall                (0U)
#define INCLUDE_xQueueGetMutexHolder                  (1U)
#define INCLUDE_xTaskAbortDelay                       (0U)
#define INCLUDE_xTaskGetHandle                        (0U)
#define INCLUDE_xTaskResumeFromISR                    (1U)

/* Cortex-M specific definitions */
#ifdef __NVIC_PRIO_BITS
    /* __NVIC_PRIO_BITS will be specified when CMSIS is being used. */
    #define configPRIO_BITS                           __NVIC_PRIO_BITS
#else
    #define configPRIO_BITS                           (4U)        /* 15 priority levels */
#endif

/* The lowest interrupt priority that can be used in a call to a "set priority"
function. */
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY       (15U)

/* The highest interrupt priority that can be used by any interrupt service
routine that makes calls to interrupt safe FREERTOS API functions.  DO NOT CALL
INTERRUPT SAFE FREERTOS API FUNCTIONS FROM ANY INTERRUPT THAT HAS A HIGHER
PRIORITY THAN THIS! (higher priorities are lower numeric values.) */
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY  (5U)

/* Interrupt priorities used by the kernel port layer itself.  These are generic
to all Cortex-M ports, and do not rely on any particular library functions. */
#define configKERNEL_INTERRUPT_PRIORITY 		      (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))
/* !!!! configMAX_SYSCALL_INTERRUPT_PRIORITY must not be set to zero !!!!
See http://www.FREERTOS.org/RTOS-Cortex-M3-M4.html. */
#define configMAX_SYSCALL_INTERRUPT_PRIORITY 	      (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))

/* Normal assert() semantics without relying on the provision of an assert.h header file. */
#define configASSERT( x )                             if ((x) == 0) {taskDISABLE_INTERRUPTS(); for( ;; );}

/* Definitions that map the FREERTOS port interrupt handlers to their CMSIS
standard names. */
#define vPortSVCHandler                               SVC_Handler
#define xPortPendSVHandler                            PendSV_Handler

/* user code [Shared Macros] begin */

#define configRUN_TIME_COUNTER_TYPE                   uint64_t
#define portCONFIGURE_TIMER_FOR_RUN_TIME_STATS()      configureTimerForRunTimeStats()
#define portGET_RUN_TIME_COUNTER_VALUE()              getRunTimeCounterValue()



/* user code [Shared Macros] end */

/* External Constants  */
/* user code [External Constants] begin */

/* user code [External Constants] end */

/* External Variables */
/* user code [External Variables] begin */

/* user code [External Variables] end */

/* user code [Public Functions] begin */

/* user code [Public Functions] end */

#endif /* FREERTOS_CONFIG_H */
