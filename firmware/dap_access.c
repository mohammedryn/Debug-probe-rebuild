#include "dap.h"

static uint8_t transaction(struct dap *d, uint8_t op, uint32_t *word)
{
    unsigned retry = d->wait_retries;
    uint8_t status;
    do {
        if (d->aborted && d->aborted())
            return SWD_ERROR;
        status = swd_transfer(&d->wire, d->swd, op, word);
    } while (status == SWD_WAIT && retry--);
    return status;
}

uint8_t dap_access(struct dap *d, uint8_t op, uint32_t *word)
{
    uint8_t status = transaction(d, op, word);
    // An AP read posts a request; DP RDBUFF returns this request's data.
    if (status == SWD_OK && (op & 3) == 3)
        return transaction(d, 0x0e, word);
    return status;
}
