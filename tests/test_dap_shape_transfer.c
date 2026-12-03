#include "dap_shape.h"
#include <assert.h>
int main(void)
{
    struct dap_shape s;
    uint8_t mixed[] = {5, 0, 2, 2, 0, 1, 2, 3, 4};
    assert(dap_transfer_shape(mixed, sizeof mixed, &s) && s.request == 9 && s.response == 7);
    assert(!dap_transfer_shape(mixed, sizeof mixed - 1, &s));
    assert(!dap_transfer_shape((uint8_t[]){6, 0, 16, 0, 15}, 5, &s));
}
