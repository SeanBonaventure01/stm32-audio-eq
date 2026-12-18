#ifndef DRAW_TASK_H_
#define DRAW_TASK_H_

#include "FreeRTOS.h"
#include "task.h"
#include "common.h"

typedef enum shape {
    SQUARE,
    EQ_TRIANGLE,
    ISO_TRIANGLE,
} shape_t;

TaskHandle_t init_draw_task();

int draw_shape(shape_t shape);

int draw_trajectory(point_t *trajectory, size_t len);

#endif