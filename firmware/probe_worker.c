#include "probe_pipe.h"
#include "probe_power.h"
#include "wire.h"
#include "dap_shape.h"
#include "memap.h"
#include "pico/time.h"
#include "hardware/sync.h"

static uint32_t worker_epoch;
static uint32_t worker_id;

static bool aborted(void)
{
    return worker_epoch != atomic_load(&probe_epoch) ||
           (worker_id && worker_id == atomic_load(&probe_cancelled));
}

static void send_atomic(struct dap *dap, const struct probe_packet *request, bool execute)
{
    if (request->epoch != atomic_load(&probe_epoch))
        return;
    struct probe_packet reply = {.epoch = request->epoch, .id = request->id, .length = 2,
                                 .data = {0x7f, 0}};
    worker_id = request->id;
    atomic_store(&probe_active, worker_id);
    if (execute)
        reply.length = dap_atomic(dap, request->data, request->length, reply.data);
    atomic_store(&probe_active, 0);
    worker_id = 0;
    if (request->epoch == atomic_load(&probe_epoch))
        queue_add_blocking(&probe_replies, &reply);
}

void probe_worker(void)
{
    struct dap dap;
    wire_init(&dap);
    dap.aborted = aborted;
    struct probe_packet pending[DAP_PACKET_COUNT];
    unsigned queued = 0;
    for (;;) {
        struct probe_packet request;
        if (probe_monitor_running()) {
            probe_monitor_tick(&dap);
            if (!queue_try_remove(&probe_requests, &request)) {
                sleep_ms(2);
                continue;
            }
        } else {
            queue_remove_blocking(&probe_requests, &request);
        }
        uint32_t current = atomic_load(&probe_epoch);
        if (worker_epoch != current) {
            dap.enable(false);
            dap.connected = false;
            worker_epoch = current;
            probe_monitor_stop();
            queued = 0;
            atomic_store(&probe_ready_epoch, worker_epoch);
            __sev();
        }
        if (!request.length || request.epoch != current)
            continue;

        bool batch_packet = request.data[0] == 0x7e || request.data[0] == 0x7f;
        if (batch_packet || queued)
            probe_monitor_stop();
        if (request.data[0] == 0x7e && queued < DAP_PACKET_COUNT) {
            pending[queued++] = request;
            continue;
        }
        bool overflow = request.data[0] == 0x7e;
        for (unsigned i = 0; i < queued; ++i)
            send_atomic(&dap, &pending[i], !overflow);
        queued = 0;
        if (batch_packet) {
            send_atomic(&dap, &request, !overflow);
            continue;
        }

        struct probe_packet reply = {.epoch = current, .id = request.id};
        worker_id = request.id;
        atomic_store(&probe_active, worker_id);
        if (request.data[0] == 0x80) {
            reply.data[0] = 0x80;
            reply.data[1] = 0xff;
            reply.length = request.length >= 2 ? probe_sample(&dap, request.data[1], reply.data) : 2;
        } else if (request.data[0] == 0x81) {
            reply.data[0] = 0x81;
            reply.data[1] = 0xff;
            reply.length = request.length >= 3 ? probe_crash(&dap, request.data[1], request.data[2], reply.data) : 2;
        } else if (request.data[0] == 0x82) {
            reply.data[0] = 0x82;
            reply.data[1] = 0xff;
            reply.length = probe_monitor_running() ? probe_monitor_status(reply.data) : 2;
        } else if (request.data[0] == 0x83) {
            reply.data[0] = 0x83;
            reply.data[1] = 0xff;
            if (dap.connected && request.length >= 2) {
                probe_monitor_begin(request.data[1]);
                reply.data[1] = 0;
            }
            reply.length = 2;
        } else if (request.data[0] == 0x84) {
            reply.data[0] = 0x84;
            reply.length = probe_monitor_last(reply.data);
        } else if (request.data[0] == 0x85) {
            reply.data[0] = 0x85;
            reply.data[1] = 0xff;
            if (request.length == 3) {
                uint16_t ms = request.data[1] | (uint16_t)request.data[2] << 8;
                if (probe_power_cycle(&dap, current, ms))
                    reply.data[1] = 0;
            }
            reply.length = 2;
        } else {
            probe_monitor_stop();
            reply.length = dap_execute(&dap, request.data, request.length, reply.data);
        }
        atomic_store(&probe_active, 0);
        worker_id = 0;
        if (reply.length && current == atomic_load(&probe_epoch))
            queue_add_blocking(&probe_replies, &reply);
    }
}
