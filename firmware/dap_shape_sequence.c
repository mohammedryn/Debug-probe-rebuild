#include "dap_shape.h"

bool dap_variable_shape(const uint8_t *q, size_t n, struct dap_shape *s)
{
    if (q[0] == 5 || q[0] == 6)
        return dap_transfer_shape(q, n, s);
    if (n < 2)
        return false;
    size_t in = 2, out = 2;
    if (q[0] == 0x12) {
        in += q[1] ? (q[1] + 7u) / 8 : 32;
    } else if (q[0] == 0x1d) {
        for (unsigned i = 0; i < q[1]; ++i) {
            if (in >= n)
                return false;
            uint8_t flags = q[in++];
            unsigned bits = flags & 63;
            unsigned width = bits ? (bits + 7) / 8 : 8;
            if (flags & 0x80)
                out += width;
            else
                in += width;
        }
    } else {
        return false;
    }
    *s = (struct dap_shape){in, out};
    return in <= n && out <= DAP_PACKET_SIZE;
}
