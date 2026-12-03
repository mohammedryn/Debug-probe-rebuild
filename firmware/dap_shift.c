#include "dap.h"

bool dap_shift(const struct swd_wire *wire, uint8_t *bytes, unsigned bits, bool input)
{
    while (bits) {
        unsigned count = bits > 32 ? 32 : bits;
        unsigned length = (count + 7) / 8;
        uint32_t word = 0;
        if (input) {
            if (!wire->read(wire->context, count, &word))
                goto failed;
            if (count != 32)
                word &= (UINT32_C(1) << count) - 1;
            for (unsigned i = 0; i < length; ++i)
                bytes[i] = (uint8_t)(word >> (8 * i));
        } else {
            for (unsigned i = 0; i < length; ++i)
                word |= (uint32_t)bytes[i] << (8 * i);
            if (!wire->write(wire->context, count, word))
                goto failed;
        }
        bits -= count;
        bytes += length;
    }
    return true;
failed:
    if (wire->recover)
        wire->recover(wire->context);
    return false;
}
