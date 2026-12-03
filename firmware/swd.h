#ifndef ARGUS_SWD_H
#define ARGUS_SWD_H

#include <stdbool.h>
#include <stdint.h>

enum { SWD_OK = 1, SWD_WAIT = 2, SWD_FAULT = 4, SWD_NO_ACK = 7, SWD_ERROR = 8 };

struct swd_wire {
    void *context;
    bool (*write)(void *, unsigned bits, uint32_t value);
    bool (*read)(void *, unsigned bits, uint32_t *value);
    bool (*release)(void *, unsigned clocks);
    void (*recover)(void *);
    bool (*read_data)(void *, uint32_t *word, uint32_t *parity);
};

struct swd_config {
    uint8_t turnaround;
    uint8_t idle_cycles;
    bool data_phase;
};

uint8_t swd_transfer(const struct swd_wire *, struct swd_config, uint8_t, uint32_t *);

#endif
