#include "crash.h"
#include <assert.h>
int main(void)
{
    uint32_t record[ARGUS_CRASH_WORDS] = {2, 0x200};
    record[14] = 0x58454752;
    record[15] = 1;
    assert(crash_frame(record, 2, 2) == CRASH_VALID);
    assert(crash_frame(record, 1, 2) == CRASH_INCOMPLETE);
    assert(crash_frame(record, 0, 0) == CRASH_ABSENT);
    record[12] = 1;
    assert(crash_frame(record, 2, 2) == CRASH_INVALID);
}
