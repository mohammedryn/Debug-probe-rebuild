#include "mailbox.h"
#include "memap.h"

static void put64(uint8_t *p, uint64_t value)
{
    dap_put32(p, (uint32_t)value);
    dap_put32(p + 4, (uint32_t)(value >> 32));
}

size_t probe_sample(struct dap *d, uint8_t ap, uint8_t *r)
{
    struct memap access = {d, ap};
    struct mailbox_sample sample;
    r[1] = mailbox_read(memap_read, &access, ARGUS_MAILBOX_BASE, &sample);
    if (r[1] != MAILBOX_VALID)
        return 2;
    return probe_encode_sample(&sample, r);
}

size_t probe_encode_sample(const struct mailbox_sample *sample, uint8_t *r)
{
    r[1] = MAILBOX_VALID;
    dap_put32(r + 2, sample->sequence);
    dap_put32(r + 6, sample->milestone);
    dap_put32(r + 10, sample->frequency);
    put64(r + 14, sample->heartbeat);
    put64(r + 22, sample->tick);
    put64(r + 30, sample->boot_tick);
    return 38;
}
