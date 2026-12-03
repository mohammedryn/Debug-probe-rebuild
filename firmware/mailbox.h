#ifndef ARGUS_MAILBOX_H
#define ARGUS_MAILBOX_H

#include <stdint.h>

enum { ARGUS_MAILBOX_WORDS = 16, ARGUS_MAILBOX_BASE = 0x00100000 };
enum mailbox_state { MAILBOX_VALID, MAILBOX_INCOMPLETE, MAILBOX_UNRECOGNIZED, MAILBOX_UNAVAILABLE };

static inline enum mailbox_state mailbox_frame(const uint32_t *slot,
                                               uint32_t before, uint32_t after)
{
    if (!before || (before & 1) || before != slot[0] || before != after)
        return MAILBOX_INCOMPLETE;
    if (slot[1] != 0x53554752 || slot[2] != 1)
        return MAILBOX_UNRECOGNIZED;
    return MAILBOX_VALID;
}

#endif
