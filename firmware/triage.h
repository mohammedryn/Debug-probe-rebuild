#ifndef ARGUS_TRIAGE_H
#define ARGUS_TRIAGE_H
#include "mailbox.h"
#include <stdbool.h>

enum boot_result { BOOT_PENDING, BOOT_HEALTHY, BOOT_STALLED, BOOT_EXCEPTION,
                   BOOT_UNAVAILABLE, BOOT_INCOMPLETE, BOOT_MARKER_MISSING };

struct triage {
    uint64_t boot_timeout_us, progress_timeout_us, last_progress_us;
    struct mailbox_sample last;
    bool have_sample, healthy;
};

enum boot_result triage_update(struct triage *, uint64_t elapsed_us,
                              enum mailbox_state, const struct mailbox_sample *, bool);
#endif
