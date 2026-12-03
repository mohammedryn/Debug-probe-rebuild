#include "wire.h"
#include "wire.pio.h"
#include "hardware/clocks.h"
#include "hardware/pio.h"

static unsigned offset;
static uint32_t requested_hz = 1000000;

bool wire_clock(uint32_t hz)
{
    if (hz < 1000)
        return false;
    uint64_t divisor = (clock_get_hz(clk_sys) * UINT64_C(64) + hz - 1) / hz;
    if (divisor < 256)
        divisor = 256;
    pio_sm_set_clkdiv_int_frac(pio0, 0, divisor >> 8, divisor & 255);
    requested_hz = hz;
    return true;
}

void wire_enable(bool enabled)
{
    wire_clear_pin_overrides();
    pio_sm_set_enabled(pio0, 0, false);
    if (!enabled) {
        gpio_init(ARGUS_SWCLK);
        gpio_init(ARGUS_SWDIO);
        gpio_disable_pulls(ARGUS_SWDIO);
        gpio_set_dir(ARGUS_NRESET, GPIO_IN);
        return;
    }
    pio_sm_config config = argus_wire_program_get_default_config(offset);
    sm_config_set_out_pins(&config, ARGUS_SWDIO, 1);
    sm_config_set_in_pins(&config, ARGUS_SWDIO);
    sm_config_set_sideset_pins(&config, ARGUS_SWCLK);
    sm_config_set_out_shift(&config, true, false, 32);
    sm_config_set_in_shift(&config, true, false, 32);
    pio_sm_init(pio0, 0, offset, &config);
    pio_sm_set_pins_with_mask(pio0, 0, 0, 1u << ARGUS_SWCLK);
    pio_sm_set_consecutive_pindirs(pio0, 0, ARGUS_SWCLK, 1, true);
    pio_sm_set_consecutive_pindirs(pio0, 0, ARGUS_SWDIO, 1, false);
    pio_gpio_init(pio0, ARGUS_SWCLK);
    pio_gpio_init(pio0, ARGUS_SWDIO);
    gpio_pull_up(ARGUS_SWDIO);
    wire_clock(requested_hz);
    pio_sm_set_enabled(pio0, 0, true);
}

void wire_init(struct dap *dap)
{
    pio_sm_claim(pio0, 0);
    offset = pio_add_program(pio0, &argus_wire_program);
    gpio_init(ARGUS_NRESET);
    gpio_put(ARGUS_NRESET, false);
    gpio_pull_up(ARGUS_NRESET);
    wire_enable(false);
    *dap = (struct dap){
        .wire = wire_phases(offset), .clock = wire_clock, .enable = wire_enable,
        .pins = wire_pins, .delay = wire_delay
    };
}
