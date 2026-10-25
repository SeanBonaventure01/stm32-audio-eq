#include <stdio.h>
#include "stm32f4xx_hal.h"
#include "stm32f4_discovery.h"
#include "FreeRTOS.h"
#include "task.h"
#include "tusb.h"
#include "usb.h"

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
    clk.APB1CLKDivider = RCC_HCLK_DIV4;
    clk.APB2CLKDivider = RCC_HCLK_DIV2;
    HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5);
}

TaskHandle_t app_task;
static uint64_t counter = 0;
void audio_timer_isr(TIM_HandleTypeDef *htim)
{
  BaseType_t xHigherPriorityTaskWoken = pdFALSE;
  counter++;
  if (app_task && (counter % (5 * 48000) == 0))
  {
    //BSP_LED_Toggle(LED4);
    xTaskNotifyFromISR( app_task,
                        1,
                        eSetBits,
                        &xHigherPriorityTaskWoken );
  }

  portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
}

bool timer_enabled = false;

TIM_HandleTypeDef audio_tim_handle = {
    .Instance = TIM2,
    .Init = {
        .Prescaler         = 0,                      // divide-by-1, timer clock = 42 MHz
        .CounterMode       = TIM_COUNTERMODE_DOWN,
        .Period            = LS_APB_RATE / 48000,    // 875 counts → 48 kHz
        .ClockDivision     = TIM_CLOCKDIVISION_DIV1,
        .RepetitionCounter = 0,
        .AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE,
    }
};

bool audio_timer_init(void)
{
    __HAL_RCC_TIM2_CLK_ENABLE();

    HAL_NVIC_SetPriority(TIM2_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(TIM2_IRQn);

    if (HAL_TIM_Base_Init(&audio_tim_handle) != HAL_OK)
        return false;

    if (HAL_TIM_RegisterCallback(&audio_tim_handle, HAL_TIM_PERIOD_ELAPSED_CB_ID, audio_timer_isr) != HAL_OK)
        return false;

    /* Start_IT enables the update-event interrupt in the timer's DIER register.
     * Plain Start() just runs the counter — no IRQ ever fires. */
    if (HAL_TIM_Base_Start_IT(&audio_tim_handle) != HAL_OK)
        return false;

    return true;
}

/* ── Tasks ───────────────────────────────────────────────────────────────── */

static void vBlinkTask(void *pvParameters)
{
    (void)pvParameters;

    BSP_LED_Init(LED4);
    BSP_LED_Init(LED5);

    uint32_t count = 0;
    for (;;)
    {
        BSP_LED_Toggle(LED4);

        if (timer_enabled)
            BSP_LED_On(LED5);
        else
            BSP_LED_Off(LED5);

        printf("[%lu] blink\r\n", count++);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

static void vAppTask(void *pvParameters)
{
  (void)pvParameters;

  bool res = audio_timer_init();

  while (1)
  {
    if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1000)) == pdTRUE)
    {
        BSP_LED_Toggle(LED4);
    }
    else
    {
      if (res)
      {
        printf("Timer init succesfuly!\r\n");
      }
      else
      {
        printf("Timer init failed\r\n");
      }
    }
  }
}

/* ── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    USB_Init();
    BSP_LED_Init(LED4);
    xTaskCreate(vUsbTask,   "usb",   configMINIMAL_STACK_SIZE * 4, NULL, configMAX_PRIORITIES - 1, NULL);
    //xTaskCreate(vBlinkTask, "blink", configMINIMAL_STACK_SIZE * 4, NULL, 1, NULL);
    xTaskCreate(vAppTask, "app", configMINIMAL_STACK_SIZE * 4, NULL, 2, &app_task);

    vTaskStartScheduler();

    for (;;) {}
    return 1;
}
