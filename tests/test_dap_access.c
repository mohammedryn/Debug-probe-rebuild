#include "dap.h"
#include <assert.h>

static unsigned count;
static uint8_t ops[4];
uint8_t swd_transfer(const struct swd_wire *w, struct swd_config c, uint8_t op, uint32_t *value)
{
    (void)w; (void)c;
    ops[count++] = op;
    *value = 42;
    return count == 1 ? SWD_WAIT : SWD_OK;
}
int main(void)
{
    struct dap d = {.wait_retries = 1};
    uint32_t value = 0;
    assert(dap_access(&d, 3, &value) == SWD_OK && value == 42);
    assert(count == 3 && ops[0] == 3 && ops[1] == 3 && ops[2] == 14);
}
