#include "triage.h"

enum boot_result triage_update(struct triage *t, uint64_t elapsed, enum mailbox_state state,
                              const struct mailbox_sample *s, bool exception)
{
    if (exception)
        return BOOT_EXCEPTION;
    if (state == MAILBOX_UNAVAILABLE)
        return BOOT_UNAVAILABLE;
    if (state == MAILBOX_INCOMPLETE)
        return BOOT_INCOMPLETE;
    if (state == MAILBOX_UNRECOGNIZED || state == MAILBOX_UNPUBLISHED)
        return !t->have_sample && elapsed >= t->boot_timeout_us ? BOOT_MARKER_MISSING : BOOT_PENDING;
    if (!t->have_sample || s->boot_tick != t->last.boot_tick) {
        t->last = *s;
        t->last_progress_us = elapsed;
        t->have_sample = true;
        t->healthy = false;
    } else if (s->heartbeat > t->last.heartbeat && s->tick > t->last.tick && s->milestone == 2) {
        t->last = *s;
        t->last_progress_us = elapsed;
        t->healthy = true;
    } else if (elapsed - t->last_progress_us >= t->progress_timeout_us) {
        return BOOT_STALLED;
    }
    return t->healthy ? BOOT_HEALTHY : BOOT_PENDING;
}
