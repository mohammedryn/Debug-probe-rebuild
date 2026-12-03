#include "dap_shape.h"
#include <assert.h>
size_t dap_execute(struct dap *d, const uint8_t *q, size_t n, uint8_t r[64])
{
    assert(d && n == 3 && q[0] != 0);
    r[0] = q[0];
    r[1] = 0;
    return 2;
}
int main(void)
{
    struct dap d = {0};
    uint8_t r[64];
    uint8_t command[] = {0x7e, 2, 9, 0, 0, 1, 0, 0};
    assert(dap_atomic(&d, command, sizeof command - 1, r) == 2 && r[1] == 0);
    assert(dap_atomic(&d, command, sizeof command, r) == 6);
    assert(r[0] == 0x7f && r[1] == 2 && r[2] == 9 && r[4] == 1);
}
