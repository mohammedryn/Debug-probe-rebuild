#include "swd.h"
#include <assert.h>
static bool write(void *p, unsigned bits, uint32_t value) { (void)p; (void)value; return bits == 8; }
static bool read(void *p, unsigned bits, uint32_t *word) { (void)p; *word = SWD_OK << 1; return bits == 4; }
static bool release(void *p, unsigned bits) { (void)p; return bits == 1; }
static void recover(void *p) { (void)p; assert(0); }
static bool data(void *p, uint32_t *word, uint32_t *parity)
{
    (void)p;
    *word = 0x12345678;
    *parity = 1;
    return true;
}
int main(void)
{
    struct swd_wire w = {.write = write, .read = read, .release = release, .recover = recover, .read_data = data};
    uint32_t word;
    assert(swd_transfer(&w, (struct swd_config){1, 0, false}, 2, &word) == SWD_OK);
    assert(word == 0x12345678);
}
