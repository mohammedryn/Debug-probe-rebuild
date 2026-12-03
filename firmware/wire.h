#ifndef ARGUS_WIRE_H
#define ARGUS_WIRE_H

#include "dap.h"

enum { ARGUS_SWCLK = 2, ARGUS_SWDIO = 3, ARGUS_NRESET = 1 };

void wire_init(struct dap *);
struct swd_wire wire_phases(unsigned offset);
void wire_enable(bool enabled);
bool wire_clock(uint32_t hz);
void wire_clear_pin_overrides(void);
void wire_delay(uint32_t us);
uint8_t wire_pins(uint8_t output, uint8_t mask, uint32_t wait_us);

#endif
