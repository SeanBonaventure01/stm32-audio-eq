#include "stm32f4xx_hal.h"
#include "FreeRTOS.h"
#include "task.h"

/* ── SysTick ─────────────────────────────────────────────────────────────── */
/* HAL_IncTick() increments uwTick used by HAL_Delay() and HAL_GetTick().
 * xPortSysTickHandler() advances the FreeRTOS tick and handles time-slicing.
 * We guard it so SysTick can fire safely before the scheduler starts. */

void SysTick_Handler(void)
{
    HAL_IncTick();
    extern void xPortSysTickHandler(void);
    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
        xPortSysTickHandler();
}

/* ── TIM2: 48 kHz audio timer ────────────────────────────────────────────── */
/* HAL_TIM_IRQHandler clears the update-event flag and dispatches to the
 * period-elapsed callback registered via HAL_TIM_RegisterCallback(). */

extern TIM_HandleTypeDef audio_tim_handle;

void TIM2_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&audio_tim_handle);
}

extern DAC_HandleTypeDef out_dac;

void DAC1_IRQHandler(void)
{
    HAL_DAC_IRQHandler(&out_dac);
}