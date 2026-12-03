#include "dap.h"
#include <assert.h>
static uint8_t pins(uint8_t output, uint8_t mask, uint32_t us)
{
    assert(output == 0x80 && mask == 0x80 && us == 123);
    return 0x82;
}
int main(void)
{
    struct dap d = {.pins = pins};
    uint8_t r[64];
    uint8_t q[] = {0x10, 0x80, 0x80, 123, 0, 0, 0};
    assert(dap_execute(&d, q, sizeof q, r) == 2 && r[1] == 0x82);
}
