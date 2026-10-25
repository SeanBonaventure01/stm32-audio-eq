#ifndef USB_H
#define USB_H

/* Initialise OTG_FS GPIO/clock/interrupt and the TinyUSB stack.
 * Call once before vTaskStartScheduler(). */
void USB_Init(void);

/* FreeRTOS task — pumps the TinyUSB device stack.
 * Create at high priority before starting the scheduler. */
void vUsbTask(void *pvParameters);

/* Signal the USB task to flush CDC TX data. Call after tud_cdc_write().
 * Safe to call from any task context. */
void usb_cdc_flush_request(void);

#endif /* USB_H */
