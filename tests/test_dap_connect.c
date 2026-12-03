#include "dap.h"
#include <assert.h>
static bool enabled;
static void enable(bool on) { enabled = on; }
int main(void)
{
    struct dap dap = {.enable = enable};
    uint8_t r[DAP_PACKET_SIZE];
    assert(dap_execute(&dap, (uint8_t[]){2, 0}, 2, r) == 2 && r[1] == 1 && enabled);
    assert(dap.connected && dap.swd.turnaround == 1);
    assert(dap_execute(&dap, (uint8_t[]){3}, 1, r) == 2 && r[1] == 0 && !enabled);
    assert(dap_execute(&dap, (uint8_t[]){2, 2}, 2, r) == 2 && r[1] == 0);
}
