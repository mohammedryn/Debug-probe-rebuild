#include "usb_ids.h"
#include "dap.h"
#include "tusb.h"
#include <string.h>

static const tusb_desc_device_t device = {
    .bLength = sizeof(device), .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200, .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = 0xcafe, .idProduct = 0x4010, .bcdDevice = 0x0100,
    .iManufacturer = 1, .iProduct = 2, .bNumConfigurations = 1
};

static const uint8_t config[] = {
    TUD_CONFIG_DESCRIPTOR(1, 1, 0, TUD_CONFIG_DESC_LEN + TUD_VENDOR_DESC_LEN, 0, 100),
    TUD_VENDOR_DESCRIPTOR(ARGUS_DAP_INTERFACE, 2, ARGUS_EP_OUT, ARGUS_EP_IN, DAP_PACKET_SIZE)
};

const uint8_t *tud_descriptor_device_cb(void)
{
    return (const uint8_t *)&device;
}

const uint8_t *tud_descriptor_configuration_cb(uint8_t index)
{
    return index == 0 ? config : NULL;
}

const uint16_t *tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
    (void)langid;
    static uint16_t descriptor[32];
    static const char *const strings[] = {NULL, "ARGUS", "ARGUS CMSIS-DAP"};
    if (index >= sizeof(strings) / sizeof(strings[0]))
        return NULL;
    size_t count = index ? strlen(strings[index]) : 1;
    descriptor[0] = (TUSB_DESC_STRING << 8) | (2 * count + 2);
    if (!index)
        descriptor[1] = 0x0409;
    else
        for (size_t i = 0; i < count; ++i)
            descriptor[i + 1] = (uint8_t)strings[index][i];
    return descriptor;
}
