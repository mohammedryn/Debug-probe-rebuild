#include "crash.h"
#include "memap.h"
#include "triage.h"
#include "pico/time.h"

static struct triage monitor;
static uint64_t start;

void probe_monitor_reset(void)
{
    monitor = (struct triage){.boot_timeout_us = 8000000, .progress_timeout_us = 2000000};
    start = time_us_64();
}

size_t probe_monitor(struct dap *dap, uint8_t ap, uint8_t *r)
{
    struct memap access = {dap, ap};
    struct mailbox_sample sample;
    uint32_t crash[ARGUS_CRASH_WORDS];
    enum mailbox_state mailbox = mailbox_read(memap_read, &access, ARGUS_MAILBOX_BASE, &sample);
    enum crash_state exception = CRASH_UNAVAILABLE;
    if (mailbox == MAILBOX_VALID || monitor.have_sample)
        exception = crash_read(memap_read, &access, crash);
    uint64_t tick = mailbox == MAILBOX_VALID ? sample.boot_tick : monitor.last.boot_tick;
    bool matched = exception == CRASH_VALID && (crash[8] | (uint64_t)crash[9] << 32) == tick;
    uint64_t elapsed = time_us_64() - start;
    r[1] = triage_update(&monitor, elapsed, mailbox, &sample, matched);
    r[2] = mailbox;
    r[3] = matched ? CRASH_VALID : exception == CRASH_VALID ? CRASH_INVALID : exception;
    dap_put32(r + 4, elapsed);
    dap_put32(r + 8, elapsed >> 32);
    return 12;
}
