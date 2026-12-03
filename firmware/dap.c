#include "dap.h"
#include <string.h>

static size_t info(uint8_t id, uint8_t *r)
{
    const char *label;
    switch (id) {
    case 1: label = "ARGUS"; break;
    case 2: label = "ARGUS CMSIS-DAP"; break;
    case 0xf0: r[1] = 1; r[2] = 0x11; return 3;
    case 4: label = "2.0.0"; break;
    case 0xfe: r[1] = 1; r[2] = DAP_PACKET_COUNT; return 3;
    case 0xff: r[1] = 2; r[2] = DAP_PACKET_SIZE; r[3] = 0; return 4;
    default: r[1] = 0; return 2;
    }
    r[1] = (uint8_t)(strlen(label) + 1);
    memcpy(r + 2, label, r[1]);
    return r[1] + 2;
}

size_t dap_execute(struct dap *dap, const uint8_t *q, size_t n, uint8_t r[DAP_PACKET_SIZE])
{
    if (!n) {
        r[0] = 0xff;
        return 1;
    }
    r[0] = q[0];
    r[1] = 0;
    if (q[0] == 0)
        return info(n >= 2 ? q[1] : 0, r);
    if (q[0] == 2) {
        if (n < 2 || q[1] > 1)
            return 2;
        dap->enable(true);
        dap->connected = true;
        dap->swd = (struct swd_config){.turnaround = 1};
        r[1] = 1;
        return 2;
    }
    if (q[0] == 3) {
        dap->enable(false);
        dap->connected = false;
        return 2;
    }
    switch (q[0]) {
    case 1:
        r[1] = n >= 3 ? 0 : 0xff;
        return 2;
    case 4:
        if (n >= 6) {
            dap->swd.idle_cycles = q[1];
            dap->wait_retries = q[2] | (uint16_t)q[3] << 8;
        }
        r[1] = n >= 6 ? 0 : 0xff;
        return 2;
    case 5:
    case 6:
        return dap_transfer(dap, q, n, r, q[0] == 6);
    case 8: {
        uint32_t word = n >= 6 ? dap_get32(q + 2) : 0;
        r[1] = n >= 6 && q[1] == 0 && dap->connected && dap_access(dap, 0, &word) == SWD_OK ? 0 : 0xff;
        return 2;
    }
    case 9:
        if (n >= 3 && dap->delay)
            dap->delay(q[1] | (uint32_t)q[2] << 8);
        r[1] = n >= 3 ? 0 : 0xff;
        return 2;
    case 0x0a:
        r[2] = 0; // No device-specific reset sequence.
        return 3;
    case 0x10:
        r[1] = n >= 7 && dap->pins ? dap->pins(q[1], q[2], dap_get32(q + 3)) : 0xff;
        return 2;
    case 0x11:
        r[1] = n >= 5 && dap->clock(dap_get32(q + 1)) ? 0 : 0xff;
        return 2;
    case 0x12:
    case 0x1d:
        return dap_sequence(dap, q, n, r);
    case 0x13:
        if (n >= 2) {
            dap->swd.turnaround = (q[1] & 3) + 1;
            dap->swd.data_phase = (q[1] & 4) != 0;
        }
        r[1] = n >= 2 ? 0 : 0xff;
        return 2;
    }
    r[0] = 0xff;
    return 1;
}
