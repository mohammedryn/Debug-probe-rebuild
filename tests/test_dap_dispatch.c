#include "dap.h"
#include <assert.h>
size_t dap_transfer(struct dap *d, const uint8_t *q, size_t n, uint8_t *r, bool block)
{
    assert(d && n == 2 && (q[0] == 6) == block);
    r[1] = 1;
    return 2;
}
int main(void)
{
    struct dap d = {0};
    uint8_t r[64];
    assert(dap_execute(&d, (uint8_t[]){5, 0}, 2, r) == 2 && r[0] == 5 && r[1] == 1);
    assert(dap_execute(&d, (uint8_t[]){6, 0}, 2, r) == 2 && r[0] == 6 && r[1] == 1);
}
