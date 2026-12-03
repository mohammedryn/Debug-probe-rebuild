#include "wire.h"
#include "pico/stdlib.h"

void wire_delay(uint32_t us)
{
    sleep_us(us);
}

uint8_t wire_pins(uint8_t output, uint8_t mask, uint32_t wait_us)
{
    if (mask & 0x80)
        gpio_set_dir(ARGUS_NRESET, (output & 0x80) ? GPIO_IN : GPIO_OUT);
    absolute_time_t end = make_timeout_time_us(wait_us > 3000000 ? 3000000 : wait_us);
    uint8_t current;
    do {
        current = (gpio_get(ARGUS_SWCLK) ? 1 : 0) |
                  (gpio_get(ARGUS_SWDIO) ? 2 : 0) |
                  (gpio_get(ARGUS_NRESET) ? 0x80 : 0);
        if ((current & mask) == (output & mask))
            break;
        tight_loop_contents();
    } while (!time_reached(end));
    return current;
}
