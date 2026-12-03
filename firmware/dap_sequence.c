#include "dap.h"
#include <string.h>

size_t dap_sequence(struct dap *d, const uint8_t *q, size_t n, uint8_t *r)
{
    size_t in = 2, out = 2;
    r[1] = 0xff;
    if (!d->connected || n < in)
        return out;
    if (q[0] == 0x12) {
        unsigned bits = q[1] ? q[1] : 256;
        unsigned bytes = (bits + 7) / 8;
        if (n - in >= bytes) {
            uint8_t payload[32];
            memcpy(payload, q + in, bytes);
            r[1] = dap_shift(&d->wire, payload, bits, false) ? 0 : 0xff;
        }
        return out;
    }
    return out;
}
