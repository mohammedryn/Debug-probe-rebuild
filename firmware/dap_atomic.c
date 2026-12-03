#include "dap_shape.h"
#include <string.h>
size_t dap_atomic(struct dap *d, const uint8_t *q, size_t n, uint8_t *r)
{
    r[0] = 0x7f;
    r[1] = 0;
    if (n < 2)
        return 2;
    size_t in = 2, out = 2;
    struct dap_shape shape;
    for (unsigned i = 0; i < q[1]; ++i) {
        if (!dap_shape(q + in, n - in, &shape) || shape.response > DAP_PACKET_SIZE - out)
            return 2;
        in += shape.request;
        out += shape.response;
    }
    in = out = 2;
    while (r[1] < q[1]) {
        uint8_t reply[DAP_PACKET_SIZE];
        if (!dap_shape(q + in, n - in, &shape))
            break;
        size_t length = dap_execute(d, q + in, shape.request, reply);
        if (length > shape.response || length > DAP_PACKET_SIZE - out)
            break;
        memcpy(r + out, reply, length);
        in += shape.request;
        out += length;
        ++r[1];
    }
    return out;
}
