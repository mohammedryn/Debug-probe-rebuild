#include "dap.h"
#include <assert.h>

int main(void)
{
    struct dap dap = {0};
    uint8_t r[DAP_PACKET_SIZE];
    assert(dap_execute(&dap, (uint8_t[]){0, 0xff}, 2, r) == 4);
    assert(r[0] == 0 && r[1] == 2 && r[2] == 64 && r[3] == 0);
    assert(dap_execute(&dap, (uint8_t[]){0, 0xfe}, 2, r) == 3);
    assert(r[2] == DAP_PACKET_COUNT);
    assert(dap_execute(&dap, (uint8_t[]){0, 0xf0}, 2, r) == 3 && r[2] == 0x11);
    assert(dap_execute(&dap, (uint8_t[]){0}, 1, r) == 2 && r[1] == 0);
}
