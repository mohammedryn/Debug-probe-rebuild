#include "dap.h"
#include <assert.h>
uint8_t dap_access(struct dap *d, uint8_t op, uint32_t *word)
{
    assert(d->connected && op == 0xf);
    *word = 0x12345678;
    return SWD_OK;
}
int main(void)
{
    struct dap d = {.connected = true};
    uint8_t r[64];
    assert(dap_transfer(&d, (uint8_t[]){6, 0, 2, 0, 0xf}, 5, r, true) == 12);
    assert(r[1] == 2 && r[2] == 0 && r[3] == SWD_OK && dap_get32(r + 8) == 0x12345678);
}
