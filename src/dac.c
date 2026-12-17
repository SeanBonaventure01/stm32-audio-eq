#include "dac.h"
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_dac.h"

#define NUM_CHANNELS 2
#define MAX_OUTPUT 4095

DAC_HandleTypeDef out_dac = {
    .Instance = DAC1
};

static uint16_t enabled_dacs = 0;

// Should probably have some way of sepcifying which pins are enabled
int dac_init(uint16_t channel_mask)
{
    if ((channel_mask & (~0x3)) > 0)
    {
        return -1;
    }

    enabled_dacs = channel_mask;
    // init DAC1 channel 0 with software trigger
    __HAL_RCC_DAC_CLK_ENABLE();
    // Enable the clock for GPIO port A
    __HAL_RCC_GPIOA_CLK_ENABLE();

    if (channel_mask & 0x1)
    {
        static GPIO_InitTypeDef dac1_pin = {
            .Pin = GPIO_PIN_4,
            .Mode = GPIO_MODE_ANALOG,
            .Pull = GPIO_NOPULL,
            .Speed = GPIO_SPEED_FREQ_MEDIUM  
        };
        HAL_GPIO_Init(GPIOA, &dac1_pin);
        HAL_DAC_Init(&out_dac);
        DAC_ChannelConfTypeDef channel_config = {
            .DAC_Trigger = DAC_TRIGGER_SOFTWARE,
            .DAC_OutputBuffer = DAC_OUTPUTBUFFER_ENABLE
        };
        HAL_DAC_ConfigChannel(&out_dac, &channel_config, DAC_CHANNEL_1);
        HAL_DAC_SetValue(&out_dac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 0);
        HAL_DAC_Start(&out_dac, DAC_CHANNEL_1);
    }

    if (channel_mask & 0x2)
    {
        static GPIO_InitTypeDef dac2_pin = {
            .Pin = GPIO_PIN_5,
            .Mode = GPIO_MODE_ANALOG,
            .Pull = GPIO_NOPULL,
            .Speed = GPIO_SPEED_FREQ_MEDIUM  
        };
        DAC_ChannelConfTypeDef channel_config = {
            .DAC_Trigger = DAC_TRIGGER_SOFTWARE,
            .DAC_OutputBuffer = DAC_OUTPUTBUFFER_ENABLE
        };
        HAL_GPIO_Init(GPIOA, &dac2_pin);
        HAL_DAC_ConfigChannel(&out_dac, &channel_config, DAC_CHANNEL_2);
        HAL_DAC_SetValue(&out_dac, DAC_CHANNEL_2, DAC_ALIGN_12B_R, 0);
        HAL_DAC_Start(&out_dac, DAC_CHANNEL_2);
    }

    return 0;
}

int dac_get_num_supported_channels()
{
    return NUM_CHANNELS;
}

uint32_t dac_get_max_output()
{
    return MAX_OUTPUT;
}

int dac_write_channel(uint8_t channel, uint32_t output)
{
    if (channel >= NUM_CHANNELS)
    {
        return -1;
    }
    uint8_t dac = channel == 0 ? DAC_CHANNEL_1 : DAC_CHANNEL_2;
    HAL_DAC_SetValue(&out_dac, dac, DAC_ALIGN_12B_R, output);
    HAL_DAC_Start(&out_dac, dac);
    return 0;
}