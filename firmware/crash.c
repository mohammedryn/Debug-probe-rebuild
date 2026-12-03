#include "crash.h"

enum crash_state crash_frame(const uint32_t *p, uint32_t before, uint32_t after)
{
    if (!before && !after)
        return CRASH_ABSENT;
    if ((before & 1) || before != p[0] || before != after)
        return CRASH_INCOMPLETE;
    if (p[1] != 0x200 || p[14] != 0x58454752 || p[15] != 1 || p[10] > 1 || p[11])
        return CRASH_INVALID;
    if (!p[10] && (p[12] || p[13]))
        return CRASH_INVALID;
    return CRASH_VALID;
}

enum crash_state crash_read(mailbox_read_words read, void *context, uint32_t *record)
{
    uint32_t before, after;
    if (!read(context, ARGUS_CRASH_BASE, &before, 1))
        return CRASH_UNAVAILABLE;
    if (!before)
        return CRASH_ABSENT;
    if (before & 1)
        return CRASH_INCOMPLETE;
    if (!read(context, ARGUS_CRASH_BASE, record, ARGUS_CRASH_WORDS) ||
        !read(context, ARGUS_CRASH_BASE, &after, 1))
        return CRASH_UNAVAILABLE;
    return crash_frame(record, before, after);
}
