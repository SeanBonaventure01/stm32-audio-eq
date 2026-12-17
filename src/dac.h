#ifndef DAC_H_
#define DAC_H_

#include <stdint.h>

// Initializes DAC channels. Bit mask, LSB is channel 0
int dac_init(uint16_t channel_mask);

// Returns the number of supported dac channels for this device
int dac_get_num_supported_channels();

uint32_t dac_get_max_output();

// Writes an output  to a specific channel
int dac_write_channel(uint8_t channel, uint32_t output);
#endif //_DAC_H_