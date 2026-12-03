#include "probe_pipe.h"

queue_t probe_requests;
queue_t probe_replies;
_Atomic uint32_t probe_epoch = 1;
_Atomic uint32_t probe_ready_epoch;
_Atomic uint32_t probe_active;
_Atomic uint32_t probe_cancelled;

void probe_pipe_init(void)
{
    queue_init(&probe_requests, sizeof(struct probe_packet), PROBE_SLOTS);
    queue_init(&probe_replies, sizeof(struct probe_packet), PROBE_SLOTS);
}

void probe_pipe_reset(void)
{
    struct probe_packet control = {0};
    control.epoch = atomic_load(&probe_epoch) + 1;
    atomic_store(&probe_epoch, control.epoch);
    queue_try_add(&probe_requests, &control);
}

void probe_pipe_abort(void)
{
    atomic_store(&probe_cancelled, atomic_load(&probe_active));
}
