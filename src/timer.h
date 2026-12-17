#ifndef TIMER_H_
#define TIMER_H_

#include <stdint.h>

typedef void (*timer_cb_t)(int id);
int timer_init(uint32_t freq_khz, timer_cb_t);

int timer_start();
#endif // TIMER_H_