#include <stdio.h>
#include <string.h>
#include "tusb.h"

/* ── Device descriptor ───────────────────────────────────────────────────── */

static tusb_desc_device_t const desc_device = {
    .bLength            = sizeof(tusb_desc_device_t),
    .bDescriptorType    = TUSB_DESC_DEVICE,
    .bcdUSB             = 0x0200,

    /* IAD is required when the device exposes a CDC interface. */
    .bDeviceClass       = TUSB_CLASS_MISC,
    .bDeviceSubClass    = MISC_SUBCLASS_COMMON,
    .bDeviceProtocol    = MISC_PROTOCOL_IAD,

    .bMaxPacketSize0    = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor           = 0xCafe,  /* test VID — replace with a real one for production */
    .idProduct          = 0x4001,
    .bcdDevice          = 0x0100,

    .iManufacturer      = 1,
    .iProduct           = 2,
    .iSerialNumber      = 3,

    .bNumConfigurations = 1,
};

uint8_t const *tud_descriptor_device_cb(void)
{
    return (uint8_t const *)&desc_device;
}

/* ── Configuration descriptor ───────────────────────────────────────────── */

enum {
    ITF_CDC_COMM = 0,   /* CDC control interface  */
    ITF_CDC_DATA,       /* CDC data interface      */
    ITF_TOTAL,
};

#define EPNUM_CDC_NOTIF  0x81   /* interrupt IN  — notifications */
#define EPNUM_CDC_OUT    0x02   /* bulk OUT — host → device      */
#define EPNUM_CDC_IN     0x82   /* bulk IN  — device → host      */

#define CONFIG_TOTAL_LEN (TUD_CONFIG_DESC_LEN + TUD_CDC_DESC_LEN)

static uint8_t const desc_configuration[] = {
    /* Config number, interface count, string index, total length, attributes, power (mA) */
    TUD_CONFIG_DESCRIPTOR(1, ITF_TOTAL, 0, CONFIG_TOTAL_LEN, 0x00, 100),

    /* Interface, string index, notification EP + size, data EP out+in + size */
    TUD_CDC_DESCRIPTOR(ITF_CDC_COMM, 4, EPNUM_CDC_NOTIF, 16, EPNUM_CDC_OUT, EPNUM_CDC_IN, 64),
};

uint8_t const *tud_descriptor_configuration_cb(uint8_t index)
{
    (void)index;
    return desc_configuration;
}

/* ── String descriptors ──────────────────────────────────────────────────── */

static char const *string_desc_arr[] = {
    "\x09\x04",         /* 0: language — English (0x0409) */
    "STM32 Audio EQ",  /* 1: manufacturer                 */
    "Debug CDC",        /* 2: product                      */
    NULL,               /* 3: serial — uses chip unique ID */
    "CDC ACM Port",     /* 4: CDC interface string         */
};

static uint16_t _desc_str[32 + 1];

uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
    (void)langid;

    size_t chr_count;

    if (index == 0) {
        /* Language ID */
        memcpy(&_desc_str[1], string_desc_arr[0], 2);
        chr_count = 1;
    } else if (index == 3) {
        /* Serial: build from the 96-bit unique device ID fused into every STM32 */
        uint32_t const *uid = (uint32_t const *)0x1FFF7A10;
        chr_count = (uint16_t)snprintf((char *)(_desc_str + 1),
                                       sizeof(_desc_str) - 2,
                                       "%08lX%08lX%08lX",
                                       uid[0], uid[1], uid[2]);
    } else {
        if (index >= sizeof(string_desc_arr) / sizeof(string_desc_arr[0])) return NULL;
        char const *str = string_desc_arr[index];
        chr_count = strlen(str);
        size_t const max = sizeof(_desc_str) / sizeof(_desc_str[0]) - 1;
        if (chr_count > max) chr_count = max;
        for (size_t i = 0; i < chr_count; i++) _desc_str[1 + i] = str[i];
    }

    _desc_str[0] = (uint16_t)((TUSB_DESC_STRING << 8) | (2 * chr_count + 2));
    return _desc_str;
}
