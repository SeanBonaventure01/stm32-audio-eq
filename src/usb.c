#include "usb.h"

#include <stdio.h>
#include "stm32f4xx_hal.h"
#include "FreeRTOS.h"
#include "task.h"
#include "tusb.h"
#include "device/usbd.h"

/* ── Hardware init ───────────────────────────────────────────────────────── */

void USB_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_USB_OTG_FS_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};

    gpio.Pin       = GPIO_PIN_11 | GPIO_PIN_12;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF10_OTG_FS;
    HAL_GPIO_Init(GPIOA, &gpio);

    gpio.Pin       = GPIO_PIN_10;
    gpio.Mode      = GPIO_MODE_AF_OD;
    gpio.Pull      = GPIO_PULLUP;
    gpio.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF10_OTG_FS;
    HAL_GPIO_Init(GPIOA, &gpio);

    gpio.Pin  = GPIO_PIN_9;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &gpio);

    HAL_NVIC_SetPriority(OTG_FS_IRQn, configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY, 0);
    HAL_NVIC_EnableIRQ(OTG_FS_IRQn);

    tud_configure_dwc2_t dwc2_cfg = CFG_TUD_CONFIGURE_DWC2_DEFAULT;
    dwc2_cfg.vbus_sensing = true;
    tud_configure(BOARD_TUD_RHPORT, TUD_CFGID_DWC2, &dwc2_cfg);
}

/* ── IRQ handler ─────────────────────────────────────────────────────────── */

static TaskHandle_t usb_task_handle = NULL;

void OTG_FS_IRQHandler(void)
{
    tusb_int_handler(BOARD_TUD_RHPORT, true);

    /* Wake the USB task so tud_task_ext() processes the event immediately. */
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    if (usb_task_handle)
        vTaskNotifyGiveFromISR(usb_task_handle, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}


/* ── FreeRTOS task ───────────────────────────────────────────────────────── */

/* Signal the USB task to wake and flush. Called from other tasks after
 * writing to the CDC TX FIFO. Uses a task notification — no queue, no
 * malloc, zero overhead. */
void usb_cdc_flush_request(void)
{
    if (usb_task_handle)
        xTaskNotifyGive(usb_task_handle);
}

/* tusb_init() is called here — inside the task, after the scheduler starts —
 * because the DWC2 IRQ fires immediately and posts to a FreeRTOS queue.
 *
 * The task blocks on ulTaskNotifyTake(), which is woken by either:
 *   - usb_cdc_flush_request() from any task that wrote CDC TX data
 *   - The USB IRQ handler via the TinyUSB OSAL queue (indirectly, through
 *     a portMAX_DELAY timeout fallback)
 * After waking, tud_task_ext() drains the TinyUSB event queue non-blocking,
 * then tud_cdc_write_flush() pushes any pending TX data to the host. */
void vUsbTask(void *pvParameters)
{
    (void)pvParameters;

    usb_task_handle = xTaskGetCurrentTaskHandle();

    tusb_rhport_init_t dev_init = {
        .role  = TUSB_ROLE_DEVICE,
        .speed = TUSB_SPEED_FULL,
    };
    tusb_init(BOARD_TUD_RHPORT, &dev_init);

    while (1) {
        /* Block until a flush is requested or a USB IRQ event needs handling.
         * portMAX_DELAY means we never spin — the task is truly idle when
         * there is nothing to do. */
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        /* Drain all pending USB events without blocking. */
        tud_task_ext(0, false);
        tud_cdc_write_flush();
    }
}

/* ── printf → CDC ────────────────────────────────────────────────────────── */

int _write(int fd, char *buf, int len)
{
    (void)fd;
    if (!tud_mounted()) return len;
    tud_cdc_write(buf, (uint32_t)len);
    usb_cdc_flush_request();
    return len;
}
