#include "crash.h"
#include "memap.h"
#include "triage.h"
#include "pico/time.h"

static struct triage monitor;
static uint64_t start, next_sample;
static uint8_t monitor_ap;
static bool running;
static uint8_t last_status[12];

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

void probe_monitor_begin(uint8_t ap)
{
    probe_monitor_reset();
    monitor_ap = ap;
    next_sample = start;
    for (size_t i = 1; i < sizeof last_status; ++i)
        last_status[i] = 0;
    last_status[2] = MAILBOX_UNAVAILABLE;
    last_status[3] = CRASH_UNAVAILABLE;
    running = true;
}

bool probe_monitor_running(void)
{
    return running;
}

void probe_monitor_stop(void)
{
    running = false;
}

void probe_monitor_tick(struct dap *dap)
{
    uint64_t now = time_us_64();
    if (!running || now < next_sample)
        return;
    next_sample = now + 350000;
    probe_monitor(dap, monitor_ap, last_status);
}

size_t probe_monitor_status(uint8_t *reply)
{
    for (size_t i = 1; i < sizeof last_status; ++i)
        reply[i] = last_status[i];
    return sizeof last_status;
}

size_t probe_monitor_last(uint8_t *reply)
{
    if (monitor.have_sample)
        return probe_encode_sample(&monitor.last, reply);
    reply[1] = MAILBOX_UNAVAILABLE;
    return 2;
}
