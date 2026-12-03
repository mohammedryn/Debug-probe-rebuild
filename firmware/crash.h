#ifndef ARGUS_CRASH_H
#define ARGUS_CRASH_H

#include "mailbox.h"

enum { ARGUS_CRASH_BASE = ARGUS_MAILBOX_BASE + 0x100, ARGUS_CRASH_WORDS = 80 };
enum crash_state { CRASH_VALID, CRASH_ABSENT, CRASH_INCOMPLETE, CRASH_INVALID, CRASH_UNAVAILABLE };

enum crash_state crash_frame(const uint32_t *, uint32_t before, uint32_t after);
enum crash_state crash_read(mailbox_read_words, void *, uint32_t *);

#endif
