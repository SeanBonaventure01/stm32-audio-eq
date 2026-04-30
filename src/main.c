#include "stm32f4xx_hal.h"
#include "stm32f4_discovery.h"
#include "FreeRTOS.h"
#include "task.h"

/* Override the weak HAL_GetTick() so that HAL_Delay() and peripheral
 * timeout logic keep working after the FreeRTOS port takes over SysTick.
 *
 * xPortSysTickHandler (aliased to SysTick_Handler in FreeRTOSConfig.h)
 * calls xTaskIncrementTick(), which increments the same counter that
 * xTaskGetTickCount() reads. That counter starts running as soon as
 * HAL_Init() programs SysTick, so this is valid both before and after
 * vTaskStartScheduler() is called. */
uint32_t HAL_GetTick(void)
{
    return (uint32_t)xTaskGetTickCount();
}

/* Configure the system clock to 168 MHz using the 8 MHz HSE crystal on the
 * STM32F4-Discovery board.
 *
 * Clock tree:
 *   HSE (8 MHz) → PLL (M=8, N=336, P=2, Q=7)
 *   SYSCLK  = VCO / P = 336 / 2 = 168 MHz
 *   HCLK    = SYSCLK / 1         = 168 MHz
 *   PCLK1   = HCLK   / 4        =  42 MHz  (APB1 max)
 *   PCLK2   = HCLK   / 2        =  84 MHz  (APB2 max)
 *   USB/RNG = VCO    / Q = 336 / 7 = 48 MHz
 */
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

/* Blink LED4 (green, PD12) at 1 Hz — 500 ms on, 500 ms off. */
static void vBlinkTask(void *pvParameters)
{
    (void)pvParameters;

    BSP_LED_Init(LED4);

    for (;;)
    {
        BSP_LED_Toggle(LED4);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    xTaskCreate(vBlinkTask, "blink", configMINIMAL_STACK_SIZE, NULL, 1, NULL);

    vTaskStartScheduler();

    /* Should never reach here. */
    for (;;) {}
}
