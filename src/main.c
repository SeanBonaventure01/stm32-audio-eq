#include <stdio.h>
#include "stm32f4xx_hal.h"
#include "stm32f4_discovery.h"
#include "FreeRTOS.h"
#include "task.h"
#include "tusb.h"
#include "usb.h"
#include "stm32f4xx_hal_dac.h"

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

DAC_HandleTypeDef out_dac = {
    .Instance = DAC1
};
TaskHandle_t app_task;
static uint64_t counter = 0;
uint32_t accum = 0;
uint32_t cos_phase_offset = 255/4;
uint16_t size_scaler = 1;
bool scale_sign =true;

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
  HAL_GPIO_TogglePin(GPIOE, GPIO_PIN_7);
  HAL_DAC_SetValue(&out_dac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, (size_scaler * sineLookupTable[accum % 255]) + 2048);
  HAL_DAC_Start(&out_dac, DAC_CHANNEL_1);
  HAL_DAC_SetValue(&out_dac, DAC_CHANNEL_2, DAC_ALIGN_12B_R, (size_scaler  * sineLookupTable[(accum + cos_phase_offset) % 255]) + 2048);
  HAL_DAC_Start(&out_dac, DAC_CHANNEL_2);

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

TIM_HandleTypeDef audio_tim_handle = {
    .Instance = TIM2,
    .Init = {
        .Prescaler         = 0,
        .CounterMode       = TIM_COUNTERMODE_DOWN,
        .Period            = 875,    // 42 Mhz clk -> 48kHz signal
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

void gpio_out_init(void)
{
  // Enable the clock for GPIO port A
  __HAL_RCC_GPIOE_CLK_ENABLE();

  // Init as strong push/pull
  static GPIO_InitTypeDef pin_init = {
    .Pin = GPIO_PIN_7,
    .Mode = GPIO_MODE_OUTPUT_PP,
    .Pull = GPIO_NOPULL,
    .Speed = GPIO_SPEED_FREQ_MEDIUM  
  };
  HAL_GPIO_Init(GPIOE, &pin_init);
  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_7, 0);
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
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

static void vAppTask(void *pvParameters)
{
  (void)pvParameters;

  bool res = audio_timer_init();

  while (1)
  {
    if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(10000)) == pdTRUE)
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


static void init_dac()
{
    // init DAC1 channel 0 with software trigger
    __HAL_RCC_DAC_CLK_ENABLE();
    // Enable the clock for GPIO port A
    __HAL_RCC_GPIOA_CLK_ENABLE();

    static GPIO_InitTypeDef dac1_pin = {
        .Pin = GPIO_PIN_4,
        .Mode = GPIO_MODE_ANALOG,
        .Pull = GPIO_NOPULL,
        .Speed = GPIO_SPEED_FREQ_MEDIUM  
    };
    HAL_GPIO_Init(GPIOA, &dac1_pin);
    HAL_DAC_Init(&out_dac);
    static DAC_ChannelConfTypeDef channel_config = {
        .DAC_Trigger = DAC_TRIGGER_SOFTWARE,
        .DAC_OutputBuffer = DAC_OUTPUTBUFFER_ENABLE
    };
    HAL_DAC_ConfigChannel(&out_dac, &channel_config, DAC_CHANNEL_1);
    HAL_DAC_SetValue(&out_dac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 0);
    HAL_DAC_Start(&out_dac, DAC_CHANNEL_1);

    static GPIO_InitTypeDef dac2_pin = {
        .Pin = GPIO_PIN_5,
        .Mode = GPIO_MODE_ANALOG,
        .Pull = GPIO_NOPULL,
        .Speed = GPIO_SPEED_FREQ_MEDIUM  
    };
    HAL_GPIO_Init(GPIOA, &dac2_pin);
    HAL_DAC_ConfigChannel(&out_dac, &channel_config, DAC_CHANNEL_2);
    HAL_DAC_SetValue(&out_dac, DAC_CHANNEL_2, DAC_ALIGN_12B_R, 0);
    HAL_DAC_Start(&out_dac, DAC_CHANNEL_2);
}


/* ── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    USB_Init();
    BSP_LED_Init(LED4);
    gpio_out_init();
    init_dac();
    xTaskCreate(vUsbTask,   "usb",   configMINIMAL_STACK_SIZE * 4, NULL, configMAX_PRIORITIES - 1, NULL);
    //xTaskCreate(vBlinkTask, "blink", configMINIMAL_STACK_SIZE * 4, NULL, 1, NULL);
    xTaskCreate(vAppTask, "app", configMINIMAL_STACK_SIZE * 4, NULL, 2, &app_task);

    vTaskStartScheduler();

    for (;;) {}
    return 1;
}
