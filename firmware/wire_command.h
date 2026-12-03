#ifndef ARGUS_WIRE_COMMAND_H
#define ARGUS_WIRE_COMMAND_H

#include <stdbool.h>
#include <stdint.h>

static inline uint32_t wire_command(unsigned bits, bool drive, unsigned entry)
{
    return (bits - 1) | ((uint32_t)drive << 5) | (entry << 6);
}

#endif
