#include "dap.h"
#include <assert.h>
static bool recovered;
static void recover(void *unused) { (void)unused; recovered = true; }
static bool write(void *unused, unsigned n, uint32_t value)
{
    (void)unused;
    return n == 17 && value == 0x1abcd;
}
static bool read(void *unused, unsigned n, uint32_t *value)
{
    (void)unused;
    *value = 0xffffffff;
    return n == 9;
}
int main(void)
{
    struct swd_wire w = {.read = read, .write = write, .recover = recover};
    uint8_t bytes[] = {0xcd, 0xab, 1};
    assert(dap_shift(&w, bytes, 17, false));
    assert(dap_shift(&w, bytes, 9, true));
    assert(bytes[0] == 255 && bytes[1] == 1 && bytes[2] == 1);
    assert(!dap_shift(&w, bytes, 8, true) && recovered);
}
