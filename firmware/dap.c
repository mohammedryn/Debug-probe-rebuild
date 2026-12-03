#include "dap.h"
#include <string.h>

static size_t info(uint8_t id, uint8_t *r)
{
    const char *label;
    switch (id) {
    case 1: label = "ARGUS"; break;
    case 2: label = "ARGUS CMSIS-DAP"; break;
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
    r[0] = 0xff;
    return 1;
}
