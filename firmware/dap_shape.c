#include "dap_shape.h"

bool dap_shape(const uint8_t *q, size_t n, struct dap_shape *s)
{
    static const uint8_t lengths[] = {
        [0] = 2, [1] = 3, [2] = 2, [3] = 1, [4] = 6, [8] = 6,
        [9] = 3, [0x0a] = 1, [0x10] = 7, [0x11] = 5, [0x13] = 2,
    };
    if (!n)
        return false;
    uint8_t id = q[0];
    unsigned length = id < sizeof(lengths) ? lengths[id] : 0;
    if (!length)
        return dap_variable_shape(q, n, s);
    if (n < length)
        return false;
    *s = (struct dap_shape){length, 2};
    if (id == 0x0a)
        s->response = 3;
    if (id == 0) {
        switch (q[1]) {
        case 1: case 4: s->response = 8; break;
        case 2: s->response = 18; break;
        case 0xf0: case 0xfe: s->response = 3; break;
        case 0xff: s->response = 4; break;
        }
    }
    return true;
}
