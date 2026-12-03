#include "dap.h"
#include <assert.h>
uint8_t dap_access(struct dap *d, uint8_t op, uint32_t *word)
{
    assert(d->connected && op == 2);
    *word = 0x12345678;
    return SWD_OK;
}
uint8_t dap_posted_burst(struct dap *d, uint8_t op, uint32_t *words, unsigned n, unsigned *done)
{
    (void)d; (void)op; (void)words; (void)n; (void)done;
    assert(0);
    return SWD_ERROR;
}
int main(void)
{
    struct dap d = {.connected = true};
    uint8_t r[64];
    assert(dap_transfer(&d, (uint8_t[]){5, 0, 1, 2}, 4, r, false) == 7);
    assert(r[1] == 1 && r[2] == SWD_OK && dap_get32(r + 3) == 0x12345678);
    assert(dap_transfer(&d, (uint8_t[]){5, 0, 1, 0}, 4, r, false) == 3);
    assert(r[1] == 0 && r[2] == SWD_ERROR);
}
