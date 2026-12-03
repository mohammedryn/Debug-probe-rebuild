#ifndef ARGUS_USB_CREDIT_H
#define ARGUS_USB_CREDIT_H
#include "dap.h"

enum { PROBE_SLOTS = DAP_PACKET_COUNT + 1 };

static inline bool usb_can_arm(uint32_t epoch, uint32_t ready, unsigned queued,
                               unsigned outstanding)
{
    return epoch == ready && queued < PROBE_SLOTS && outstanding < PROBE_SLOTS;
}
#endif
