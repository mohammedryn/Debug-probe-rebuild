#include "dap.h"
#include <assert.h>
static unsigned n;
static uint8_t operations[4];
uint8_t swd_transfer(const struct swd_wire *w, struct swd_config c, uint8_t op, uint32_t *word)
{
    (void)w; (void)c;
    operations[n++] = op;
    *word = 100 + n;
    return SWD_OK;
}
int main(void)
{
    struct dap d = {0};
    uint32_t words[3];
    unsigned done = 0;
    assert(dap_posted_burst(&d, 15, words, 3, &done) == SWD_OK);
    assert(done == 3 && n == 4 && operations[3] == 14);
    assert(words[0] == 102 && words[1] == 103 && words[2] == 104);
}
