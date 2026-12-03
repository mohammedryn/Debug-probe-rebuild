#include "mailbox.h"
#include <assert.h>
int main(void)
{
    struct mailbox_sample s;
    uint32_t slot[ARGUS_MAILBOX_WORDS] = {
        4, 0x53554752, 1, 2, 1, 0, 0x00f08083, 0, 0x21556, 0, 62500000, 2
    };
    assert(mailbox_decode(slot, 4, 4, &s) == MAILBOX_VALID);
    assert(s.heartbeat == 1 && s.tick == 0x00f08083);
    slot[14] = 1;
    assert(mailbox_decode(slot, 4, 4, &s) == MAILBOX_UNRECOGNIZED);
}
