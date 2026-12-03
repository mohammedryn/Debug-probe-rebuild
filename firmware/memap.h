#ifndef ARGUS_MEMAP_H
#define ARGUS_MEMAP_H

#include "dap.h"

struct memap {
    struct dap *dap;
    uint8_t index;
};

bool memap_system_type(uint32_t idr);
int memap_read(void *, uint32_t address, uint32_t *, unsigned words);

size_t probe_sample(struct dap *, uint8_t ap, uint8_t *reply);
size_t probe_crash(struct dap *, uint8_t ap, uint8_t offset, uint8_t *reply);
void probe_monitor_reset(void);
size_t probe_monitor(struct dap *, uint8_t ap, uint8_t *reply);
#endif
