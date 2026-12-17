#include "timer.h"
#include "stm32f4xx_hal.h"
#include "stm32f4_discovery.h"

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

static timer_cb_t callback = NULL;

static void audio_timer_isr(TIM_HandleTypeDef *htim)
{
    if (callback)
    {
        callback(0);
    }
}

int timer_init(uint32_t freq_khz, timer_cb_t cb)
{
    callback = cb;
    __HAL_RCC_TIM2_CLK_ENABLE();

    HAL_NVIC_SetPriority(TIM2_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(TIM2_IRQn);

    if (HAL_TIM_Base_Init(&audio_tim_handle) != HAL_OK)
        return -1;

    if (HAL_TIM_RegisterCallback(&audio_tim_handle, HAL_TIM_PERIOD_ELAPSED_CB_ID, audio_timer_isr) != HAL_OK)
        return -1;

    /* Start_IT enables the update-event interrupt in the timer's DIER register.
     * Plain Start() just runs the counter — no IRQ ever fires. */
    if (HAL_TIM_Base_Start_IT(&audio_tim_handle) != HAL_OK)
        return -1;

    return 0;
}

int timer_start()
{

}