#include "usb_ids.h"
#include "probe_pipe.h"
#include "tusb.h"
#include "device/usbd_pvt.h"
#include <string.h>

static bool opened, out_busy, in_busy;
static unsigned outstanding;
static uint32_t next_id;
static uint8_t ingress[DAP_PACKET_SIZE];
static struct probe_packet outgoing;

static void reset(uint8_t port)
{
    (void)port;
    opened = out_busy = in_busy = false;
    outstanding = 0;
    probe_pipe_reset();
}

static uint16_t open(uint8_t port, const tusb_desc_interface_t *interface, uint16_t length)
{
    const uint16_t used = sizeof(*interface) + 2 * sizeof(tusb_desc_endpoint_t);
    if (length < used || interface->bInterfaceNumber != ARGUS_DAP_INTERFACE ||
        interface->bInterfaceClass != TUSB_CLASS_VENDOR_SPECIFIC || interface->bNumEndpoints != 2)
        return 0;
    const tusb_desc_endpoint_t *out = (const void *)tu_desc_next(interface);
    const tusb_desc_endpoint_t *in = (const void *)tu_desc_next(out);
    if (out->bEndpointAddress != ARGUS_EP_OUT || in->bEndpointAddress != ARGUS_EP_IN ||
        !usbd_edpt_open(port, out) || !usbd_edpt_open(port, in))
        return 0;
    opened = true;
    return used;
}

static bool completed(uint8_t port, uint8_t ep, xfer_result_t result, uint32_t length)
{
    (void)port;
    if (ep == ARGUS_EP_IN) {
        in_busy = false;
        if (outstanding)
            --outstanding;
        return result == XFER_RESULT_SUCCESS;
    }
    if (ep != ARGUS_EP_OUT)
        return false;

    out_busy = false;
    if (result != XFER_RESULT_SUCCESS || !length || length > sizeof(ingress))
        return result == XFER_RESULT_SUCCESS;
    if (ingress[0] == 7) {
        probe_pipe_abort();
        return true;
    }

    struct probe_packet request = {
        .epoch = atomic_load(&probe_epoch), .id = ++next_id, .length = length
    };
    if (!request.id)
        request.id = ++next_id;
    memcpy(request.data, ingress, length);
    if (!queue_try_add(&probe_requests, &request))
        return false;
    ++outstanding;
    return true;
}

static void init(void) {}

static bool control(uint8_t port, uint8_t stage, const tusb_control_request_t *request)
{
    (void)port;
    (void)stage;
    (void)request;
    return false;
}
static const usbd_class_driver_t driver = {
    .name = "ARGUS DAP", .init = init, .reset = reset, .open = open,
    .control_xfer_cb = control, .xfer_cb = completed
};

const usbd_class_driver_t *usbd_app_driver_get_cb(uint8_t *count)
{
    *count = 1;
    return &driver;
}

void usb_poll(void)
{
    static bool buffered;
    uint32_t epoch = atomic_load(&probe_epoch);
    if (in_busy)
        goto arm_out;
    if (buffered && outgoing.epoch != epoch)
        buffered = false;
    while (!buffered && queue_try_remove(&probe_replies, &outgoing))
        buffered = outgoing.epoch == epoch;
    if (opened && tud_ready() && buffered &&
        usbd_edpt_xfer(0, ARGUS_EP_IN, outgoing.data, outgoing.length)) {
        in_busy = true;
        buffered = false;
    }
arm_out:
    if (opened && tud_ready() && !out_busy && usb_can_arm(epoch, atomic_load(&probe_ready_epoch), queue_get_level(&probe_requests), outstanding))
        out_busy = usbd_edpt_xfer(0, ARGUS_EP_OUT, ingress, sizeof(ingress));
}
