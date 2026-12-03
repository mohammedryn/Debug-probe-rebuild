#include "crash.h"
#include "memap.h"

size_t probe_crash(struct dap *dap, uint8_t ap, uint8_t offset, uint8_t *r)
{
    uint32_t record[ARGUS_CRASH_WORDS];
    struct memap access = {dap, ap};
    r[2] = offset;
    r[1] = offset < ARGUS_CRASH_WORDS ? crash_read(memap_read, &access, record) : CRASH_INVALID;
    if (r[1] != CRASH_VALID) {
        r[3] = 0;
        return 4;
    }
    unsigned count = ARGUS_CRASH_WORDS - offset;
    if (count > (DAP_PACKET_SIZE - 4) / 4)
        count = (DAP_PACKET_SIZE - 4) / 4;
    r[3] = count;
    for (unsigned i = 0; i < count; ++i)
        dap_put32(r + 4 + 4 * i, record[offset + i]);
    return 4 + 4 * count;
}
