#ifndef ARGUS_MEMAP_H
#define ARGUS_MEMAP_H

#include "dap.h"

struct memap {
    struct dap *dap;
    uint8_t index;
};

bool memap_system_type(uint32_t idr);
int memap_read(void *, uint32_t address, uint32_t *, unsigned words);

#endif
