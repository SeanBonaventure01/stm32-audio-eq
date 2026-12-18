#include <stdio.h>
#include "stm32f4xx_hal.h"
#include "stm32f4_discovery.h"
#include "FreeRTOS.h"
#include "task.h"
#include "tusb.h"
#include "usb.h"
#include "stm32f4xx_hal_dac.h"
#include "common.h"
#include "draw_task.h"
#include "core_cm4.h"

/* ── FreeRTOS hooks ──────────────────────────────────────────────────────── */

void vApplicationIdleHook(void)
{
    __WFI();
}

void vApplicationMallocFailedHook(void)
{
    taskDISABLE_INTERRUPTS();
    for (;;) {}
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;
    taskDISABLE_INTERRUPTS();
    for (;;) {}
}

/* ── HAL tick ────────────────────────────────────────────────────────────── */
/* SysTick_Handler lives in stm32f4xx_it.c. Override HAL_GetTick() to read
 * uwTick directly so it works correctly both before and after the scheduler
 * starts (HAL_GetTick's default weak implementation also reads uwTick, but
 * some versions return 0 before the scheduler runs). */

uint32_t HAL_GetTick(void)
{
    extern __IO uint32_t uwTick;
    return uwTick;
}

/* ── Clock ───────────────────────────────────────────────────────────────── */
// HS APB: 84MHZ, LS APB: 42MHz
// CLK 168MHz

#define MAIN_CLK_RATE 168000000
#define HS_APB_RATE 84000000
#define LS_APB_RATE 42000000

static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc = {0};
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState       = RCC_HSE_ON;
    osc.PLL.PLLState   = RCC_PLL_ON;
    osc.PLL.PLLSource  = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM       = 8;
    osc.PLL.PLLN       = 336;
    osc.PLL.PLLP       = RCC_PLLP_DIV2;
    osc.PLL.PLLQ       = 7;
    HAL_RCC_OscConfig(&osc);

    RCC_ClkInitTypeDef clk = {0};
    clk.ClockType      = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK
                       | RCC_CLOCKTYPE_PCLK1  | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV8; // On STM32F4's, a divier != 1 prescales by 2. So to get 
    clk.APB2CLKDivider = RCC_HCLK_DIV4; // 42MHz/84MHz we have to double the expected prescaler
    HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5);
}

static void init_fpu()
{
    SCB->CPACR |= ((3UL << 10*2)|(3UL << 11*2)); /* set CP10 and CP11 Full Access */
}

TaskHandle_t draw_task;
TaskHandle_t blink_task;

/* ── Tasks ───────────────────────────────────────────────────────────────── */

#define TICK_PERIOD_MS (10)


static void vBlinkTask(void *pvParameters)
{
    (void)pvParameters;
    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(2500));
        BSP_LED_Toggle(LED4);
    }
}

static void vAppTask(void *pvParameters)
{
    shape_t current_shape = SQUARE;
    while (1)
    {
        float test = 5.2 * 1.4;
        printf("test: %f", test);
        draw_shape(SQUARE);
        vTaskDelay(pdMS_TO_TICKS(2000));
        current_shape = current_shape == SQUARE ? EQ_TRIANGLE : SQUARE;
    }
}

/* ── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    init_fpu();
    USB_Init();
    BSP_LED_Init(LED4);
    xTaskCreate(vUsbTask,   "usb",   configMINIMAL_STACK_SIZE * 4, NULL, configMAX_PRIORITIES - 1, NULL);
    xTaskCreate(vBlinkTask, "blink", configMINIMAL_STACK_SIZE * 4, NULL, 1, &blink_task);
    xTaskCreate(vAppTask, "app", configMINIMAL_STACK_SIZE * 4, NULL, 1, NULL);
    init_draw_task();
    vTaskStartScheduler();

    for (;;) {}
    return 1;
}
