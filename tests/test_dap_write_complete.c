#include "dap.h"
#include <assert.h>
static unsigned calls;
uint8_t dap_access(struct dap *d, uint8_t op, uint32_t *word)
{
    assert(d->connected);
    if (!calls++) {
        assert(op == 1 && *word == 42);
        return SWD_OK;
    }
    assert(op == 0x0e);
    return SWD_FAULT;
}
uint8_t dap_posted_burst(struct dap *d, uint8_t op, uint32_t *words, unsigned n, unsigned *done)
{
    (void)d; (void)op; (void)words; (void)n; (void)done;
    return SWD_ERROR;
}
int main(void)
{
    struct dap d = {.connected = true};
    uint8_t q[] = {5, 0, 1, 1, 42, 0, 0, 0};
    uint8_t r[64];
    assert(dap_transfer(&d, q, sizeof q, r, false) == 3);
    assert(r[1] == 1 && r[2] == SWD_FAULT && calls == 2);
}
