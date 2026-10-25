#ifndef TUSB_CONFIG_H
#define TUSB_CONFIG_H

/* ── MCU / OS ────────────────────────────────────────────────────────────── */
#define CFG_TUSB_MCU            OPT_MCU_STM32F4
#define CFG_TUSB_OS             OPT_OS_FREERTOS

/* TinyUSB uses TU_INCLUDE_PATH(CFG_TUSB_OS_INC_PATH, FreeRTOS.h) to find
 * FreeRTOS headers. Setting it to empty means the compiler finds them via
 * the normal include search path (added to the tinyusb target in CMake). */
#define CFG_TUSB_OS_INC_PATH

/* ── Debug (set to 2 for verbose USB logs over SWO/UART if needed) ───────── */
#define CFG_TUSB_DEBUG          0

/* ── Device stack ────────────────────────────────────────────────────────── */
#define CFG_TUD_ENABLED         1

/* rhport 0 = OTG_FS (PA11/PA12, the mini-USB connector on the Discovery) */
#define BOARD_TUD_RHPORT        0
#define BOARD_TUD_MAX_SPEED     OPT_MODE_FULL_SPEED

/* ── Endpoint 0 packet size ──────────────────────────────────────────────── */
#define CFG_TUD_ENDPOINT0_SIZE  64

/* ── CDC ACM ─────────────────────────────────────────────────────────────── */
#define CFG_TUD_CDC             1
#define CFG_TUD_CDC_RX_BUFSIZE  256
#define CFG_TUD_CDC_TX_BUFSIZE  256

/* Disable all other device classes */
#define CFG_TUD_MSC             0
#define CFG_TUD_HID             0
#define CFG_TUD_MIDI            0
#define CFG_TUD_VENDOR          0
#define CFG_TUD_AUDIO           0
#define CFG_TUD_VIDEO           0
#define CFG_TUD_DFU_RUNTIME     0
#define CFG_TUD_DFU             0
#define CFG_TUD_ECM_RNDIS       0
#define CFG_TUD_NCM             0

#endif /* TUSB_CONFIG_H */
