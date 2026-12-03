#include "dap_shape.h"
#include <assert.h>
bool dap_variable_shape(const uint8_t *q, size_t n, struct dap_shape *s)
{
    (void)q; (void)n; (void)s;
    return false;
}
int main(void)
{
    struct dap_shape s;
    assert(dap_shape((uint8_t[]){9, 0, 0}, 3, &s) && s.request == 3 && s.response == 2);
    assert(!dap_shape((uint8_t[]){0x10, 0}, 2, &s));
    assert(!dap_shape((uint8_t[]){0x7f, 0}, 2, &s));
}
