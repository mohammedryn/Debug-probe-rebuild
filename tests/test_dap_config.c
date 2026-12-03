#include "dap.h"
#include <assert.h>
static uint32_t hz;
static bool clock(uint32_t value) { hz = value; return hz != 0; }
int main(void)
{
    struct dap d = {.clock = clock};
    uint8_t r[64];
    assert(dap_execute(&d, (uint8_t[]){0x11, 0x40, 0x42, 0x0f, 0}, 5, r) == 2);
    assert(r[1] == 0 && hz == 1000000);
    assert(dap_execute(&d, (uint8_t[]){0x13, 7}, 2, r) == 2 && r[1] == 0);
    assert(d.swd.turnaround == 4 && d.swd.data_phase);
    assert(dap_execute(&d, (uint8_t[]){4, 7, 0xff, 1, 0, 0}, 6, r) == 2);
    assert(r[1] == 0 && d.swd.idle_cycles == 7 && d.wait_retries == 511);
}
