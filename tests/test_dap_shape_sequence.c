#include "dap_shape.h"
#include <assert.h>
int main(void)
{
    struct dap_shape s;
    assert(!dap_variable_shape(0, 0, &s));
    uint8_t q[] = {0x1d, 2, 0x88, 8, 0xff};
    assert(dap_variable_shape(q, sizeof q, &s) && s.request == 5 && s.response == 3);
    assert(!dap_variable_shape(q, 4, &s));
    assert(!dap_variable_shape((uint8_t[]){0x12, 0, 0xff}, 3, &s));
}
