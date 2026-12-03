#include "usb_credit.h"
#include <assert.h>
int main(void)
{
    assert(!usb_can_arm(2, 1, 0, 0));
    assert(!usb_can_arm(2, 2, PROBE_SLOTS, 0));
    assert(!usb_can_arm(2, 2, 0, PROBE_SLOTS));
    assert(usb_can_arm(2, 2, PROBE_SLOTS - 1, 0));
    assert(usb_can_arm(2, 2, 0, DAP_PACKET_COUNT + 1));
}
