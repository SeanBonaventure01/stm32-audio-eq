#include "draw_task.h"
#include "stdbool.h"
#include "dac.h"
#include "timer.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

#define TASK_NOTIFY_SWAP_BUFF (0x1 << 0)
#define TASK_NOTIFY_NEW_TRAJECTORY (0x1 << 1)
#define LERP_TIME (100)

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

typedef struct {
    uint32_t accum;
    uint16_t last_point_idx;
    point_t curr_pos;
    uint32_t time_at_last_point;

    // old
    uint16_t size_scaler;
    bool scale_sign;
} draw_state_t;

static point_buffer_t buf1;
static point_buffer_t buf2;
static point_buffer_t *put_buf = &buf1;
static point_buffer_t *read_buf = &buf2;

static TaskHandle_t draw_task;

typedef struct {
    point_t trajectory[256];
    size_t len;
} trajectory_t;

static trajectory_t active_tajectory = {0};
static trajectory_t pending_trajectory = {0};

trajectory_t standard_trajectories[] = {
    {.trajectory = {{.x = 0, .y = 0}, {.x = 0, .y = 2048}, {.x = 2048, .y = 2048}, {.x = 2048, .y = 0}, {.x = 0, .y = 0}}, .len = 5}, // SQUARE
    {.trajectory = {{.x = 0, .y = 0}, {.x = 0, .y = 2048}, {.x = 2048, .y = 1024}, {.x = 0, .y = 0}}, .len = 4} // EQ_TRIANGLE
};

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
    xTaskNotifyFromISR(draw_task, TASK_NOTIFY_SWAP_BUFF, eSetBits, &xHigherPriorityTaskWoken);
  }
  portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
}

static void fill_buffer_old(point_buffer_t * buff, draw_state_t *state)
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

static void fill_buffer(point_buffer_t *buff, draw_state_t *state)
{
    uint16_t samples_to_write = SAMPLE_RATE_HZ / BUFF_SIZE;
    buff->len = 0;

    while (samples_to_write > 0)
    {
        point_t next_point = state->last_point_idx == active_tajectory.len - 1 ? active_tajectory.trajectory[0] : active_tajectory.trajectory[state->last_point_idx+1];
        float next_x = (float)next_point.x;
        float next_y = (float)next_point.y;
        float prev_x = (float)active_tajectory.trajectory[state->last_point_idx].x;
        float prev_y = (float)active_tajectory.trajectory[state->last_point_idx].y;

        float x_inc = (next_x - prev_x) / (float)LERP_TIME;
        point_t inter_point = {0};
        float interp_x = 0;
        float interp_y = 0;
        if (x_inc != 0)
        {
            interp_x = prev_x + (x_inc * (state->accum - state->time_at_last_point));
            interp_y = ((prev_y * (next_x - interp_x) + next_y * (interp_x - prev_x))/(next_x - prev_x));
            inter_point.x = (uint16_t)interp_x;
            inter_point.y = (uint16_t)interp_y;
        }
        else
        {
            float y_inc = (next_y - prev_y) / LERP_TIME;
            interp_y = prev_y + y_inc * (float)(state->accum - state->time_at_last_point);
            interp_x = prev_x;
            inter_point.x = (uint16_t)interp_x;
            inter_point.y = (uint16_t)interp_y;
        }
        buff->data[buff->len++] = inter_point;
        state->accum++;
        samples_to_write--;

        // If we're within 50 or so counts of the next point we'll call it
        if ((fabs(interp_x - next_x) < 10) && (fabs(interp_y - next_y) < 10))
        {
            if (state->last_point_idx == active_tajectory.len - 1)
            {
                state->last_point_idx = 0;
            }
            else
            {
                state->last_point_idx++;
            }
            state->time_at_last_point = state->accum;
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
        .last_point_idx = 0,
        .curr_pos = {0, 0},
        .time_at_last_point = 0,
        .size_scaler = 1,
        .scale_sign = true
    };

    memcpy(&active_tajectory, &standard_trajectories[SQUARE], sizeof(trajectory_t));
    state.curr_pos = standard_trajectories[SQUARE].trajectory[0];

    fill_buffer(read_buf, &state);
    fill_buffer(put_buf, &state);

    if (timer_init(48000, audio_timer_isr) < 0)
    {
        printf("Failed to init timer!");
    }

    // Start the actual draw loop. Once the audio driver reads through its buffer, it swaps 
    // to the one we filled and notifies us to start again
    while (1)
    {
        uint32_t notification = 0x00;
        xTaskNotifyWait(0x00, 0xFFFFFFFF, &notification, portMAX_DELAY);
        if (notification & TASK_NOTIFY_SWAP_BUFF)
        {
            fill_buffer(put_buf, &state);
        }

        if (notification & TASK_NOTIFY_NEW_TRAJECTORY)
        {
            // Swap over to the new trajectory
            memcpy(&active_tajectory, &pending_trajectory, sizeof(trajectory_t));

            // Restart the trajectory
            state.last_point_idx = 0;
            state.curr_pos = active_tajectory.trajectory[0];
        }
    }
}

TaskHandle_t init_draw_task()
{
    xTaskCreate(vDrawTask, "draw_task", configMINIMAL_STACK_SIZE * 4, NULL, 2, &draw_task);
    return draw_task;
}

int draw_shape(shape_t shape)
{
    if (shape > ISO_TRIANGLE)
    {
        return - 1;
    }

    memcpy(&pending_trajectory, &standard_trajectories[shape], sizeof(trajectory_t));
    xTaskNotify(draw_task, TASK_NOTIFY_NEW_TRAJECTORY, eSetBits);
    return 0;
}

int draw_trajectory(point_t *trajectory, size_t len)
{
    if (len >= 256)
    {
        return -1;
    }
    for (int i = 0; i < len; i++)
    {
        pending_trajectory.trajectory[i] = trajectory[i];
    }
    pending_trajectory.len = len;
    xTaskNotify(draw_task, TASK_NOTIFY_NEW_TRAJECTORY, eSetBits);
    return 0;
}