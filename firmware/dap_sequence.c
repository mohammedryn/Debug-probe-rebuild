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
    for (unsigned i = 0; i < q[1]; ++i) {
        if (in == n)
            return 2;
        uint8_t flags = q[in++];
        unsigned bits = flags & 63;
        bits = bits ? bits : 64;
        unsigned bytes = (bits + 7) / 8;
        bool input = flags & 0x80;
        if (input) {
            if (DAP_PACKET_SIZE - out < bytes || !dap_shift(&d->wire, r + out, bits, true))
                return 2;
            out += bytes;
        } else {
            uint8_t payload[8];
            if (n - in < bytes)
                return 2;
            memcpy(payload, q + in, bytes);
            if (!dap_shift(&d->wire, payload, bits, false))
                return 2;
            in += bytes;
        }
    }
    r[1] = 0;
    return out;
}
