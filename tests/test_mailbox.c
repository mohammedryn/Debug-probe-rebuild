#include "mailbox.h"
#include <assert.h>

int main(void)
{
    uint32_t slot[ARGUS_MAILBOX_WORDS] = {4, 0x53554752, 1, 2};
    assert(mailbox_frame(slot, 4, 4) == MAILBOX_VALID);
    assert(mailbox_frame(slot, 4, 6) == MAILBOX_INCOMPLETE);
    assert(mailbox_frame(slot, 3, 3) == MAILBOX_INCOMPLETE);
    slot[2] = 8;
    assert(mailbox_frame(slot, 4, 4) == MAILBOX_UNRECOGNIZED);
}
