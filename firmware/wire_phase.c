#include "wire.h"
#include "wire_command.h"
#include "wire.pio.h"
#include "hardware/pio.h"
#include "pico/time.h"

static unsigned program_offset;

static bool shift(bool input, bool drive, unsigned bits, uint32_t *word)
{
    wire_clear_pin_overrides();
    absolute_time_t deadline = make_timeout_time_ms(40);
    unsigned entry = input ? argus_wire_offset_receive : argus_wire_offset_transmit;
    pio_sm_put(pio0, 0, wire_command(bits, drive, program_offset + entry));
    if (!input)
        pio_sm_put(pio0, 0, *word);
    while (pio_sm_is_rx_fifo_empty(pio0, 0))
        if (time_reached(deadline))
            return false;
    uint32_t sample = pio_sm_get(pio0, 0);
    if (input)
        *word = sample >> (32 - bits);
    return true;
}

static bool write(void *unused, unsigned bits, uint32_t word)
{
    (void)unused;
    for (; bits > 32; bits -= 32) {
        if (!shift(false, true, 32, &word))
            return false;
        word = 0;
    }
    return shift(false, true, bits, &word);
}

static bool read(void *unused, unsigned bits, uint32_t *word)
{
    (void)unused;
    return shift(true, false, bits, word);
}

static bool release(void *unused, unsigned bits)
{
    (void)unused;
    uint32_t zero = 0;
    return (!bits || (shift(false, false, bits > 32 ? 32 : bits, &zero) &&
                      (bits <= 32 || shift(false, false, bits - 32, &zero))));
}

static void recover(void *unused)
{
    (void)unused;
    wire_enable(false);
    wire_enable(true);
}

static bool read_data(void *unused, uint32_t *word, uint32_t *parity)
{
    (void)unused;
    wire_clear_pin_overrides();
    absolute_time_t deadline = make_timeout_time_ms(40);
    pio_sm_put(pio0, 0, wire_command(32, false, program_offset + argus_wire_offset_receive_data));
    while (pio_sm_get_rx_fifo_level(pio0, 0) < 2)
        if (time_reached(deadline))
            return false;
    *word = pio_sm_get(pio0, 0);
    *parity = pio_sm_get(pio0, 0) >> 31;
    return true;
}

struct swd_wire wire_phases(unsigned offset)
{
    program_offset = offset;
    return (struct swd_wire){.write = write, .read = read, .release = release, .recover = recover,
                             .read_data = read_data};
}
