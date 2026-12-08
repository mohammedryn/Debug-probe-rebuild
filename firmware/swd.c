#include "swd.h"
#include "swd_request.h"

static bool input_data(const struct swd_wire *w, uint32_t *word, uint32_t *parity)
{
    if (w->read_data)
        return w->read_data(w->context, word, parity);
    return w->read(w->context, 32, word) && w->read(w->context, 1, parity);
}

uint8_t swd_transfer(const struct swd_wire *w, struct swd_config cfg,
                     uint8_t op, uint32_t *value)
{
    uint32_t ack, word, parity;
    bool input = (op & 2) != 0;
    if (!w->write(w->context, 8, swd_request_byte(op)) ||
        !w->read(w->context, cfg.turnaround + 3, &ack))
        goto timeout;
    // The read releases SWDIO before sampling. The low bits are turnaround.
    ack >>= cfg.turnaround;
    if (ack != SWD_OK && ack != SWD_WAIT && ack != SWD_FAULT) {
        if (!w->release(w->context, 33 + cfg.turnaround))
            goto timeout;
        return SWD_NO_ACK;
    }
    bool phase = ack == SWD_OK || cfg.data_phase;
    if (phase && input && !input_data(w, &word, &parity))
        goto timeout;
    if (!w->release(w->context, cfg.turnaround))
        goto timeout;
    if (phase && !input) {
        word = ack == SWD_OK ? *value : 0;
        if (!w->write(w->context, 32, word) ||
            !w->write(w->context, 1, __builtin_parity(word)))
            goto timeout;
    }
    if (ack == SWD_OK && cfg.idle_cycles && !w->write(w->context, cfg.idle_cycles, 0))
        goto timeout;
    if (ack == SWD_OK && input) {
        if (parity != (uint32_t)__builtin_parity(word))
            return SWD_ERROR;
        *value = word;
    }
    return ack;
timeout:
    w->recover(w->context);
    return SWD_ERROR;
}
