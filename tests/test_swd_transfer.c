#include "swd.h"
#include <assert.h>

struct trace { uint32_t rx[3]; unsigned next, written, released; };
static bool tx(void *p, unsigned n, uint32_t v) { (void)v; ((struct trace *)p)->written += n; return true; }
static bool rx(void *p, unsigned n, uint32_t *v) { (void)n; struct trace *t = p; *v = t->rx[t->next++]; return true; }
static bool release(void *p, unsigned n) { ((struct trace *)p)->released += n; return true; }
static void recover(void *p) { (void)p; assert(0); }

int main(void)
{
    struct trace t = {.rx = {SWD_OK, 0x12345678, 1}};
    struct swd_wire wire = {.context = &t, .write = tx, .read = rx, .release = release, .recover = recover};
    uint32_t value = 0;
    assert(swd_transfer(&wire, (struct swd_config){1, 0, false}, 2, &value) == SWD_OK);
    assert(value == 0x12345678 && t.written == 8 && t.released == 2);
    t = (struct trace){.rx = {SWD_WAIT}};
    assert(swd_transfer(&wire, (struct swd_config){1, 0, false}, 2, &value) == SWD_WAIT);
    t = (struct trace){.rx = {0}};
    assert(swd_transfer(&wire, (struct swd_config){1, 0, false}, 2, &value) == SWD_NO_ACK);
    assert(t.released == 35);
}
