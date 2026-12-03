#include "triage.h"
#include <assert.h>
int main(void)
{
    struct triage t = {.boot_timeout_us = 2000000, .progress_timeout_us = 500000};
    struct mailbox_sample sample = {.milestone = 2, .heartbeat = 1, .tick = 10};
    assert(triage_update(&t, 250000, MAILBOX_VALID, &sample, false) == BOOT_PENDING);
    sample.heartbeat++;
    sample.tick++;
    assert(triage_update(&t, 500000, MAILBOX_VALID, &sample, false) == BOOT_HEALTHY);
    assert(triage_update(&t, 1000000, MAILBOX_VALID, &sample, false) == BOOT_STALLED);
    assert(triage_update(&t, 1000001, MAILBOX_UNAVAILABLE, 0, false) == BOOT_UNAVAILABLE);
    assert(triage_update(&t, 1000002, MAILBOX_VALID, &sample, true) == BOOT_EXCEPTION);
}
