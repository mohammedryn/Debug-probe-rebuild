#include "mailbox.h"
#include <assert.h>
static unsigned reads;
static int read_words(void *unused, uint32_t address, uint32_t *words, unsigned n)
{
    (void)unused;
    assert(address == ARGUS_MAILBOX_BASE);
    for (unsigned i = 0; i < n; ++i)
        words[i] = 0;
    words[0] = ++reads == 3 ? 6 : 4;
    return 1;
}
int main(void)
{
    struct mailbox_sample sample;
    assert(mailbox_read(read_words, 0, ARGUS_MAILBOX_BASE, &sample) == MAILBOX_INCOMPLETE);
    assert(reads == 3);
}
