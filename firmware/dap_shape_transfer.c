#include "dap_shape.h"

bool dap_transfer_shape(const uint8_t *q, size_t n, struct dap_shape *s)
{
    if (!n)
        return false;
    bool block = q[0] == 6;
    size_t in = block ? 5 : 3, out = block ? 4 : 3;
    if (n < in || q[1] != 0)
        return false;
    unsigned count = block ? q[2] | (unsigned)q[3] << 8 : q[2];
    for (unsigned i = 0; i < count; ++i) {
        if (!block && in >= n)
            return false;
        uint8_t operation = block ? q[4] : q[in++];
        if (operation & 0xf0)
            return false;
        if (operation & 2)
            out += 4;
        else
            in += 4;
        if (in > n || out > DAP_PACKET_SIZE)
            return false;
    }
    *s = (struct dap_shape){in, out};
    return true;
}
