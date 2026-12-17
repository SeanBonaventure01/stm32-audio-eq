#include <stdio.h>
#include "stm32f4xx_hal.h"
#include "stm32f4_discovery.h"
#include "FreeRTOS.h"
#include "task.h"
#include "tusb.h"
#include "usb.h"
#include "stm32f4xx_hal_dac.h"
#include "dac.h"
#include "timer.h"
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

const uint16_t sineLookupTable[] = {
0, 3, 6, 9, 13, 16, 19, 22, 25, 28, 31, 34,
37, 40, 43, 46, 49, 52, 55, 58, 60, 63, 66, 68,
71, 74, 76, 79, 81, 84, 86, 88, 91, 93, 95, 97,
99, 101, 103, 105, 106, 108, 110, 111, 113, 114, 116, 117,
118, 119, 121, 122, 122, 123, 124, 125, 126, 126, 127, 127,
127, 128, 128, 128, 128, 128, 128, 128, 127, 127, 127, 126,
126, 125, 124, 123, 122, 122, 121, 119, 118, 117, 116, 114,
113, 111, 110, 108, 106, 105, 103, 101, 99, 97, 95, 93,
91, 88, 86, 84, 81, 79, 76, 74, 71, 68, 66, 63,
60, 58, 55, 52, 49, 46, 43, 40, 37, 34, 31, 28,
25, 22, 19, 16, 13, 9, 6, 3, 0, -3, -6, -9,
-13, -16, -19, -22, -25, -28, -31, -34, -37, -40, -43, -46,
-49, -52, -55, -58, -60, -63, -66, -68, -71, -74, -76, -79,
-81, -84, -86, -88, -91, -93, -95, -97, -99, -101, -103, -105,
-106, -108, -110, -111, -113, -114, -116, -117, -118, -119, -121, -122,
-122, -123, -124, -125, -126, -126, -127, -127, -127, -128, -128, -128,
-128, -128, -128, -128, -127, -127, -127, -126, -126, -125, -124, -123,
-122, -122, -121, -119, -118, -117, -116, -114, -113, -111, -110, -108,
-106, -105, -103, -101, -99, -97, -95, -93, -91, -88, -86, -84,
-81, -79, -76, -74, -71, -68, -66, -63, -60, -58, -55, -52,
-49, -46, -43, -40, -37, -34, -31, -28, -25, -22, -19, -16,
-13, -9, -6, -3};


TaskHandle_t app_task;
static uint64_t counter = 0;
uint32_t accum = 0;
uint32_t cos_phase_offset = 255/4;
uint16_t size_scaler = 1;
bool scale_sign =true;

void audio_timer_isr(int id)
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

  dac_write_channel(0, (size_scaler * sineLookupTable[accum % 255]) + 2048);
  dac_write_channel(1, (size_scaler * sineLookupTable[(accum + cos_phase_offset) % 255]) + 2048);

  accum++;
  if (accum % 4000 == 0)
  {
    size_scaler = scale_sign ? size_scaler + 1 : size_scaler - 1;
    if (size_scaler > 14)
    {
        scale_sign = false;
    }
    else if (size_scaler == 1)
    {
        scale_sign = true;
    }
  }
  portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
}

bool timer_enabled = false;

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
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

static void vAppTask(void *pvParameters)
{
  (void)pvParameters;


  bool init = dac_init(0x3) < 0;
  init &= timer_init(48000, audio_timer_isr) < 0;

  if (!init)
  {
    printf("Failed to init app!");
  }

  while (1)
  {
    if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(10000)) == pdTRUE)
    {
        BSP_LED_Toggle(LED4);
    }
    else
    {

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
