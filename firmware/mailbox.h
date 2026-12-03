#ifndef ARGUS_MAILBOX_H
#define ARGUS_MAILBOX_H

#include <stdint.h>

enum { ARGUS_MAILBOX_WORDS = 16, ARGUS_MAILBOX_BASE = 0x00100000 };
enum mailbox_state { MAILBOX_VALID, MAILBOX_INCOMPLETE, MAILBOX_UNRECOGNIZED, MAILBOX_UNAVAILABLE, MAILBOX_UNPUBLISHED };

static inline enum mailbox_state mailbox_frame(const uint32_t *slot,
                                               uint32_t before, uint32_t after)
{
    if (!before || (before & 1) || before != slot[0] || before != after)
        return MAILBOX_INCOMPLETE;
    if (slot[1] != 0x53554752 || slot[2] != 1)
        return MAILBOX_UNRECOGNIZED;
    return MAILBOX_VALID;
}

struct mailbox_sample {
    uint32_t sequence, milestone, frequency;
    uint64_t heartbeat, tick, boot_tick;
};

enum mailbox_state mailbox_decode(const uint32_t *, uint32_t, uint32_t, struct mailbox_sample *);

typedef int (*mailbox_read_words)(void *, uint32_t, uint32_t *, unsigned);
enum mailbox_state mailbox_read(mailbox_read_words, void *, uint32_t, struct mailbox_sample *);

#endif
