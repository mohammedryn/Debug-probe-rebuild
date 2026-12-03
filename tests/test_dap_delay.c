#include "dap.h"
#include <assert.h>
static uint32_t delay_us;
static void delay(uint32_t us) { delay_us = us; }
int main(void)
{
    struct dap d = {.delay = delay};
    uint8_t r[64];
    assert(dap_execute(&d, (uint8_t[]){9, 0x34, 0x12}, 3, r) == 2);
    assert(r[1] == 0 && delay_us == 0x1234);
    assert(dap_execute(&d, (uint8_t[]){0x0a}, 1, r) == 3 && r[2] == 0);
}
