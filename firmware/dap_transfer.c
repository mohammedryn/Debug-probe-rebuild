#include "dap.h"
size_t dap_transfer(struct dap *d, const uint8_t *q, size_t n, uint8_t *r, bool block)
{
    size_t in = block ? 5 : 3, out = block ? 4 : 3;
    unsigned done = 0;
    bool write_pending = false;
    uint8_t status = SWD_ERROR;
    if (d->connected && n >= in && q[1] == 0) {
        unsigned requested = block ? q[2] | (unsigned)q[3] << 8 : q[2];
        if (block && (q[4] & 0xf3) == 3 &&
            requested <= (DAP_PACKET_SIZE - out) / 4) {
            uint32_t words[(DAP_PACKET_SIZE - 4) / 4];
            status = dap_posted_burst(d, q[4], words, requested, &done);
            for (unsigned i = 0; i < done; ++i) {
                dap_put32(r + out, words[i]);
                out += 4;
            }
            goto response;
        }
        status = SWD_OK;
        for (; done < requested; ++done) {
            if (!block && in >= n) {
                status = SWD_ERROR;
                break;
            }
            uint8_t op = block ? q[4] : q[in++];
            bool read = (op & 2) != 0;
            if ((op & 0xf0) || (read ? DAP_PACKET_SIZE - out < 4 : n - in < 4)) {
                status = SWD_ERROR;
                break;
            }
            uint32_t word = read ? 0 : dap_get32(q + in);
            status = dap_access(d, op, &word);
            if (status != SWD_OK)
                break;
            write_pending = !read;
            if (read) {
                dap_put32(r + out, word);
                out += 4;
            } else {
                in += 4;
            }
        }
    }
    if (status == SWD_OK && write_pending) {
        uint32_t discarded = 0;
        status = dap_access(d, 0x0e, &discarded);
    }
response:
    r[1] = done;
    if (block)
        r[2] = done >> 8;
    r[block ? 3 : 2] = status;
    return out;
}
