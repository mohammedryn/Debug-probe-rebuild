#ifndef ARGUS_SWD_REQUEST_H
#define ARGUS_SWD_REQUEST_H

#include <stdint.h>

static inline uint8_t swd_request_byte(uint8_t operation)
{
    uint8_t fields = operation & 0x0f;
    uint8_t parity = fields ^ (fields >> 2);
    parity = (parity ^ (parity >> 1)) & 1;
    return 0x81 | (fields << 1) | (parity << 5);
}

#endif
