#include "memap.h"
#include <assert.h>
static bool fail_select, cleared;
uint8_t dap_access(struct dap *d, uint8_t op, uint32_t *word)
{
    assert(d->connected);
    if (op == 8 && fail_select)
        return SWD_FAULT;
    if (op == 0 && *word == 0x1e)
        cleared = true;
    if (op == 15) *word = 0x24770011;
    if (op == 7) *word = 2;
    if (op == 3) *word = 0x40;
    return SWD_OK;
}
uint8_t dap_posted_burst(struct dap *d, uint8_t op, uint32_t *words, unsigned n, unsigned *done)
{
    assert(d->connected && op == 15 && n == 1);
    *done = n;
    words[0] = 123;
    return SWD_OK;
}
int main(void)
{
    struct dap d = {.connected = true};
    struct memap ap = {&d, 1};
    uint32_t word;
    assert(!memap_read(&ap, 0x1003fc, &word, 2));
    assert(memap_read(&ap, 0x100000, &word, 1) && word == 123);
    fail_select = true;
    assert(!memap_read(&ap, 0x100000, &word, 1) && cleared);
}
