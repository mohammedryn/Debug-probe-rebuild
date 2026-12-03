#ifndef ARGUS_PROBE_POWER_H
#define ARGUS_PROBE_POWER_H
#include "dap.h"

enum { ARGUS_POWER_OFF_PIN = 6 };
bool probe_power_cycle(struct dap *, uint32_t epoch, uint16_t off_ms);

#endif
