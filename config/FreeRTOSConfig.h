/**
 * @file  FreeRTOSConfig.h
 * @brief FreeRTOS kernel configuration for STM32F407 (Cortex-M4F, 168 MHz).
 *
 * Key points for this target:
 *   - ARM_CM4F port with hard-float ABI (-mfloat-abi=hard)
 *   - 4 priority bits (16 priority levels) as required by STM32F4 NVIC
 *   - xPortSysTickHandler is NOT aliased here so that the STM32 HAL's
 *     SysTick_Handler (used for HAL_Delay and HAL_GetTick) is not
 *     overwritten. Call xPortSysTickHandler() from your own SysTick_Handler
 *     if you want FreeRTOS tick interrupts.
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* Pull in stdint.h for the compiler only (not the assembler). */
#if defined(__ICCARM__) || defined(__CC_ARM) || defined(__GNUC__)
  #include <stdint.h>
  extern uint32_t SystemCoreClock;
#endif

/* ── Scheduler ──────────────────────────────────────────────────────────── */
#define configUSE_PREEMPTION                    1
#define configUSE_TIME_SLICING                  1
#define configUSE_TICKLESS_IDLE                 0
#define configCPU_CLOCK_HZ                      ( SystemCoreClock )
#define configTICK_RATE_HZ                      ( ( TickType_t ) 1000 )
#define configMAX_PRIORITIES                    8
#define configMINIMAL_STACK_SIZE                ( ( uint16_t ) 128 )
#define configMAX_TASK_NAME_LEN                 16
#define configUSE_16_BIT_TICKS                  0
#define configIDLE_SHOULD_YIELD                 1

/* ── Memory ─────────────────────────────────────────────────────────────── */
#define configSUPPORT_STATIC_ALLOCATION         0
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configTOTAL_HEAP_SIZE                   ( ( size_t ) ( 16 * 1024 ) )

/* ── Features ───────────────────────────────────────────────────────────── */
#define configUSE_MUTEXES                       1
#define configUSE_RECURSIVE_MUTEXES             1
#define configUSE_COUNTING_SEMAPHORES           1
#define configUSE_TASK_NOTIFICATIONS            1
#define configTASK_NOTIFICATION_ARRAY_ENTRIES   3
#define configQUEUE_REGISTRY_SIZE               8
#define configUSE_QUEUE_SETS                    0
#define configUSE_TRACE_FACILITY                1
#define configUSE_STATS_FORMATTING_FUNCTIONS    0
#define configGENERATE_RUN_TIME_STATS           0

/* ── Hooks ──────────────────────────────────────────────────────────────── */
#define configUSE_IDLE_HOOK                     1
#define configUSE_TICK_HOOK                     0
#define configCHECK_FOR_STACK_OVERFLOW          2
#define configUSE_MALLOC_FAILED_HOOK            1

/* ── Software timers ────────────────────────────────────────────────────── */
#define configUSE_TIMERS                        1
#define configTIMER_TASK_PRIORITY               ( configMAX_PRIORITIES - 1 )
#define configTIMER_QUEUE_LENGTH                10
#define configTIMER_TASK_STACK_DEPTH            ( configMINIMAL_STACK_SIZE * 2 )

/* ── Co-routines (deprecated, keep disabled) ────────────────────────────── */
#define configUSE_CO_ROUTINES                   0
#define configMAX_CO_ROUTINE_PRIORITIES         2

/* ── Cortex-M4 interrupt priority configuration ─────────────────────────── */
/* STM32F4 uses 4 priority bits → 16 priority levels (0 = highest).        */
#ifdef __NVIC_PRIO_BITS
  #define configPRIO_BITS   __NVIC_PRIO_BITS   /* from CMSIS device header */
#else
  #define configPRIO_BITS   4
#endif

/* Lowest hardware interrupt priority (15 for 4-bit priorities).           */
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY         0xF

/* Highest interrupt priority that may call FromISR FreeRTOS API functions. */
/* Interrupts at numerically lower priorities MUST NOT call the FreeRTOS    */
/* API.                                                                      */
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY    5

#define configKERNEL_INTERRUPT_PRIORITY \
    ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
    ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )

/* ── Assert ─────────────────────────────────────────────────────────────── */
#define configASSERT( x ) \
    if ( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); for ( ;; ); }

/* ── Map FreeRTOS port ISRs to CMSIS names ──────────────────────────────── */
#define vPortSVCHandler    SVC_Handler
#define xPortPendSVHandler PendSV_Handler
/* SysTick_Handler is defined in main.c. It calls both HAL_IncTick() (so that
 * uwTick always advances and HAL_GetTick() works before the scheduler starts)
 * and xPortSysTickHandler() (the FreeRTOS tick). */

/* ── Optional API includes ──────────────────────────────────────────────── */
#define INCLUDE_vTaskPrioritySet             1
#define INCLUDE_uxTaskPriorityGet            1
#define INCLUDE_vTaskDelete                  1
#define INCLUDE_vTaskSuspend                 1
#define INCLUDE_xResumeFromISR               1
#define INCLUDE_vTaskDelayUntil              1
#define INCLUDE_vTaskDelay                   1
#define INCLUDE_xTaskGetSchedulerState       1
#define INCLUDE_xTaskGetCurrentTaskHandle    1
#define INCLUDE_xTaskGetIdleTaskHandle       0
#define INCLUDE_uxTaskGetStackHighWaterMark  1
#define INCLUDE_eTaskGetState                0
#define INCLUDE_xEventGroupSetBitFromISR     1
#define INCLUDE_xTimerPendFunctionCall       0
#define INCLUDE_xTaskAbortDelay              0
#define INCLUDE_xTaskGetHandle               0
#define INCLUDE_xTaskResumeFromISR           1

/* pdTICKS_TO_MS was added in a later FreeRTOS version; define it here so
 * TinyUSB's osal_freertos.h compiles against our older copy. */
#ifndef pdTICKS_TO_MS
  #define pdTICKS_TO_MS(ticks) \
      ((TickType_t)(ticks) * 1000u / (TickType_t)configTICK_RATE_HZ)
#endif

#endif /* FREERTOS_CONFIG_H */
