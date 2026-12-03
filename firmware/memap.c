#include "memap.h"
static bool write_ap_register(struct dap *dap, uint8_t op, uint32_t word)
{
    return dap_access(dap, op, &word) == SWD_OK;
}

int memap_read(void *context, uint32_t address, uint32_t *words, unsigned count)
{
    struct memap *ap = context;
    struct dap *d = ap->dap;
    uint32_t bank = (uint32_t)ap->index << 24;
    uint32_t idr, config, csw;
    if (!d->connected || !count || (address & 3) || count > (1024 - (address & 1023)) / 4)
        return false;
    if (!write_ap_register(d, 8, bank | 0xf0) || dap_access(d, 15, &idr) != SWD_OK ||
        !memap_system_type(idr) || dap_access(d, 7, &config) != SWD_OK ||
        !write_ap_register(d, 8, bank) || dap_access(d, 3, &csw) != SWD_OK || !(csw & 0x40))
        return false;
    if ((config & 2) && !write_ap_register(d, 9, 0))
        return false;
    unsigned done = 0;
    return write_ap_register(d, 1, (csw & ~0x37u) | 0x12) &&
           write_ap_register(d, 5, address) &&
           dap_posted_burst(d, 15, words, count, &done) == SWD_OK && done == count;
}
