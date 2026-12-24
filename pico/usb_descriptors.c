// USB descriptors for a generic HID boot mouse, matching usb-mouse-gadget.sh.
#include <string.h>

#include "pico/unique_id.h"
#include "tusb.h"

enum { STR_LANG, STR_MANUFACTURER, STR_PRODUCT, STR_SERIAL, STR_CONFIG };

static const tusb_desc_device_t device_desc = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200,
    .bDeviceClass = 0x00,  // class defined per-interface (HID)
    .bDeviceSubClass = 0x00,
    .bDeviceProtocol = 0x00,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = 0x1d6b,
    .idProduct = 0x0104,
    .bcdDevice = 0x0100,
    .iManufacturer = STR_MANUFACTURER,
    .iProduct = STR_PRODUCT,
    .iSerialNumber = STR_SERIAL,
    .bNumConfigurations = 1,
};

// 3 buttons, X, Y, wheel (relative, -127..127): standard boot-compatible mouse
static const uint8_t report_desc[] = {
    0x05, 0x01, 0x09, 0x02, 0xa1, 0x01, 0x09, 0x01, 0xa1, 0x00, 0x05, 0x09, 0x19,
    0x01, 0x29, 0x03, 0x15, 0x00, 0x25, 0x01, 0x95, 0x03, 0x75, 0x01, 0x81, 0x02,
    0x95, 0x01, 0x75, 0x05, 0x81, 0x03, 0x05, 0x01, 0x09, 0x30, 0x09, 0x31, 0x09,
    0x38, 0x15, 0x81, 0x25, 0x7f, 0x75, 0x08, 0x95, 0x03, 0x81, 0x06, 0xc0, 0xc0,
};

static const uint8_t config_desc[] = {
    // bus powered, no remote wakeup, 100 mA
    TUD_CONFIG_DESCRIPTOR(1, 1, STR_CONFIG, TUD_CONFIG_DESC_LEN + TUD_HID_DESC_LEN, 0, 100),
    // boot mouse on endpoint 1 IN, polled every 10 ms
    TUD_HID_DESCRIPTOR(0, 0, HID_ITF_PROTOCOL_MOUSE, sizeof(report_desc), 0x81,
                       CFG_TUD_HID_EP_BUFSIZE, 10),
};

const uint8_t *tud_descriptor_device_cb(void) {
    return (const uint8_t *)&device_desc;
}

const uint8_t *tud_descriptor_configuration_cb(uint8_t index) {
    (void)index;
    return config_desc;
}

const uint8_t *tud_hid_descriptor_report_cb(uint8_t instance) {
    (void)instance;
    return report_desc;
}

const uint16_t *tud_descriptor_string_cb(uint8_t index, uint16_t langid) {
    (void)langid;
    static uint16_t desc[32];  // header word, then UTF-16 characters
    char serial[2 * PICO_UNIQUE_BOARD_ID_SIZE_BYTES + 1];
    const char *str;
    size_t len;

    switch (index) {
    case STR_LANG:
        desc[0] = (TUSB_DESC_STRING << 8) | 4;
        desc[1] = 0x0409;  // US English
        return desc;
    case STR_MANUFACTURER:
        str = "Generic";
        break;
    case STR_PRODUCT:
        str = "USB Optical Mouse";
        break;
    case STR_SERIAL:
        // stable per-device serial: last 8 hex digits of the chip ID
        pico_get_unique_board_id_string(serial, sizeof(serial));
        str = serial + strlen(serial) - 8;
        break;
    case STR_CONFIG:
        str = "Mouse";
        break;
    default:
        return NULL;
    }

    len = strlen(str);
    for (size_t i = 0; i < len; i++) desc[1 + i] = (uint8_t)str[i];
    desc[0] = (uint16_t)((TUSB_DESC_STRING << 8) | (2 * len + 2));
    return desc;
}
