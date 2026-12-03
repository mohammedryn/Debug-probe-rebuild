#include "dap.h"
size_t dap_transfer(struct dap *d, const uint8_t *q, size_t n, uint8_t *r, bool block)
{
    size_t in = 3, out = 3;
    unsigned done = 0;
    uint8_t status = SWD_ERROR;
    if (d->connected && n >= in && q[1] == 0 && !block) {
        for (; done < q[2]; ++done) {
            if (in >= n)
                break;
            uint8_t op = q[in++];
            bool read = (op & 2) != 0;
            if ((op & 0xf0) || (read ? DAP_PACKET_SIZE - out < 4 : n - in < 4)) {
                status = SWD_ERROR;
                break;
            }
            uint32_t word = read ? 0 : dap_get32(q + in);
            status = dap_access(d, op, &word);
            if (status != SWD_OK)
                break;
            if (read) {
                dap_put32(r + out, word);
                out += 4;
            } else {
                in += 4;
            }
        }
    }
    r[1] = done;
    r[2] = status;
    return out;
}
