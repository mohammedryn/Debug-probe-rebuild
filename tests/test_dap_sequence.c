#include "dap.h"
#include <assert.h>
static bool read(void *unused, unsigned bits, uint32_t *word)
{
    (void)unused;
    *word = 0xa5;
    return bits == 8;
}
int main(void)
{
    struct dap d = {.connected = true, .wire = {.read = read}};
    uint8_t r[64];
    assert(dap_sequence(&d, (uint8_t[]){0x1d, 1, 0x88}, 3, r) == 3);
    assert(r[1] == 0 && r[2] == 0xa5);
    assert(dap_sequence(&d, (uint8_t[]){0x12, 9, 1}, 3, r) == 2 && r[1] == 0xff);
}
