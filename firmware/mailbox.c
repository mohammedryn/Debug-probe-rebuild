#include "mailbox.h"

static uint64_t value64(const uint32_t *p)
{
    return p[0] | (uint64_t)p[1] << 32;
}

enum mailbox_state mailbox_decode(const uint32_t *slot, uint32_t before, uint32_t after,
                                  struct mailbox_sample *sample)
{
    enum mailbox_state state = mailbox_frame(slot, before, after);
    if (state != MAILBOX_VALID)
        return state;
    struct mailbox_sample s = {
        .sequence = slot[0], .milestone = slot[3], .frequency = slot[10],
        .heartbeat = value64(slot + 4), .tick = value64(slot + 6), .boot_tick = value64(slot + 8)
    };
    if (slot[11] != 2 || slot[14] || slot[15] || !s.frequency || s.tick < s.boot_tick)
        return MAILBOX_UNRECOGNIZED;
    if (s.milestone == 1 && (s.heartbeat || s.tick != s.boot_tick))
        return MAILBOX_UNRECOGNIZED;
    if (s.milestone == 2 && (!s.heartbeat || s.tick - s.boot_tick < s.frequency / 4))
        return MAILBOX_UNRECOGNIZED;
    if (s.milestone != 1 && s.milestone != 2)
        return MAILBOX_UNRECOGNIZED;
    *sample = s;
    return MAILBOX_VALID;
}

enum mailbox_state mailbox_read(mailbox_read_words read, void *context, uint32_t address,
                                struct mailbox_sample *sample)
{
    uint32_t before, after, slot[ARGUS_MAILBOX_WORDS];
    if (!read(context, address, &before, 1))
        return MAILBOX_UNAVAILABLE;
    if (!before)
        return MAILBOX_UNPUBLISHED;
    if (before & 1)
        return MAILBOX_INCOMPLETE;
    if (!read(context, address, slot, ARGUS_MAILBOX_WORDS) ||
        !read(context, address, &after, 1))
        return MAILBOX_UNAVAILABLE;
    return mailbox_decode(slot, before, after, sample);
}
