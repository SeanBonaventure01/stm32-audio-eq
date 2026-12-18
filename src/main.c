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


TaskHandle_t draw_task;
TaskHandle_t blink_task;

#define SAMPLE_RATE_HZ (48000)
#define BUFF_SIZE (1024)

typedef struct {
    uint16_t x;
    uint16_t y;
} point_t;

typedef struct {
    point_t data[BUFF_SIZE];
    size_t len;
} point_buffer_t;

point_buffer_t buf1;
point_buffer_t buf2;
point_buffer_t *put_buf = &buf1;
point_buffer_t *read_buf = &buf2;



static uint16_t isr_pop_index = 0;
void audio_timer_isr(int id)
{
  BaseType_t xHigherPriorityTaskWoken = pdFALSE;

  // Pop front to back
  if (isr_pop_index < read_buf->len - 1)
  {
    dac_write_channel(0, read_buf->data[isr_pop_index].x);
    dac_write_channel(1, read_buf->data[isr_pop_index].y);
    isr_pop_index++;
  }
  else
  {
    // Swap the ping pong buffers
    point_buffer_t *tmp = read_buf;
    read_buf = put_buf;
    put_buf = tmp;
    isr_pop_index = 0;
    // Notify draw task to draw next frame
    vTaskNotifyGiveFromISR(draw_task, &xHigherPriorityTaskWoken);
  }
  portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
}

/* ── Tasks ───────────────────────────────────────────────────────────────── */

#define TICK_PERIOD_MS (10)

typedef struct {
    uint32_t accum;
    uint16_t size_scaler;
    bool scale_sign;
} draw_state_t;

static void fill_buffer(point_buffer_t * buff, draw_state_t *state)
{
    uint16_t samples_to_write = SAMPLE_RATE_HZ / BUFF_SIZE;
    uint32_t cos_phase_offset = 255/4;
    // Reset and refill buffer
    buff->len = 0;
    while (samples_to_write > 0)
    {
        point_t point = {
            .x = (state->size_scaler * sineLookupTable[state->accum % 255]) + 2048,
            .y = (state->size_scaler * sineLookupTable[(state->accum + cos_phase_offset) % 255]) + 2048
        };

        // Enter a critical section for copying the data to the buffer
        // This avoid us getting the used buffer swapped out mid copy
        if (buff->len < BUFF_SIZE - 1)
        {
            buff->data[buff->len++] = point;
        }
        samples_to_write--;
        state->accum++;
        if (state->accum % 4000 == 0)
        {
            printf("Increasing scale...\n");
            state->size_scaler = state->scale_sign ? state->size_scaler + 1 : state->size_scaler - 1;
            if (state->size_scaler > 14)
            {
                state->scale_sign = false;
            }
            else if (state->size_scaler == 1)
            {
                state->scale_sign = true;
            }
        }
    }
}

static void vDrawTask(void *pvParameters)
{
    (void)pvParameters;
    bool init = dac_init(0x3) < 0;
    if (!init)
    {
        printf("Failed to init app!");
    }

    // To start, we seed both buffers with all the data. Then we start the audio timer
    // The audio timer will clear the first buffer, notify us to restart filling, and send
    // from the next buffer
    draw_state_t state = {
        .accum = 0,
        .size_scaler = 1,
        .scale_sign = true
    };
    fill_buffer(read_buf, &state);
    fill_buffer(put_buf, &state);

    if (timer_init(48000, audio_timer_isr) < 0)
    {
        printf("Failed to init timer!");
    }

    // Start the actual draw loop. Once the audio driver reads through its buffer, it swaps 
    // to the one we filled and notifies us to start again
    uint64_t counter = 1;
    while (1)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        fill_buffer(put_buf, &state);
        BSP_LED_Toggle(LED4);

    }
}

static void vBlinkTask(void *pvParameters)
{
    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(2500));
        //BSP_LED_Toggle(LED4);
        printf("Hello world");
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
    xTaskCreate(vBlinkTask, "blink", configMINIMAL_STACK_SIZE * 4, NULL, 1, &blink_task);
    xTaskCreate(vDrawTask, "app", configMINIMAL_STACK_SIZE * 4, NULL, 2, &draw_task);

    vTaskStartScheduler();

    for (;;) {}
    return 1;
}
