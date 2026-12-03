#include "memap.h"
#include "mailbox.h"
#include <assert.h>
int memap_read(void *context, uint32_t address, uint32_t *words, unsigned n)
{
    struct memap *ap = context;
    assert(ap->index == 1 && address == ARGUS_MAILBOX_BASE);
    uint32_t sample[16] = {4, 0x53554752, 1, 2, 1, 0, 15625000, 0, 0, 0, 62500000, 2};
    for (unsigned i = 0; i < n; ++i) words[i] = sample[i];
    return 1;
}
int main(void)
{
    struct dap d = {.connected = true};
    uint8_t r[64];
    assert(probe_sample(&d, 1, r) == 38);
    assert(r[1] == MAILBOX_VALID && dap_get32(r + 14) == 1);
}
