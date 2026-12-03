#ifndef ARGUS_DAP_H
#define ARGUS_DAP_H

#include "swd.h"
#include <stddef.h>

enum { DAP_PACKET_SIZE = 64, DAP_PACKET_COUNT = 4 };

struct dap {
    struct swd_wire wire;
    struct swd_config swd;
    uint16_t wait_retries;
    bool connected;
    bool (*clock)(uint32_t);
    void (*enable)(bool);
    uint8_t (*pins)(uint8_t output, uint8_t mask, uint32_t wait_us);
    void (*delay)(uint32_t us);
    bool (*aborted)(void);
};

size_t dap_execute(struct dap *, const uint8_t *, size_t, uint8_t[DAP_PACKET_SIZE]);
uint8_t dap_access(struct dap *, uint8_t, uint32_t *);
uint8_t dap_posted_burst(struct dap *, uint8_t, uint32_t *, unsigned, unsigned *);
bool dap_shift(const struct swd_wire *, uint8_t *, unsigned, bool);
size_t dap_sequence(struct dap *, const uint8_t *, size_t, uint8_t *);
size_t dap_transfer(struct dap *, const uint8_t *, size_t, uint8_t *, bool block);

static inline uint32_t dap_get32(const uint8_t *p)
{
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static inline void dap_put32(uint8_t *p, uint32_t value)
{
    for (unsigned i = 0; i < 4; ++i)
        p[i] = (uint8_t)(value >> (8 * i));
}

#endif
