#include "probe_pipe.h"
#include "wire.h"
#include "memap.h"

static uint32_t worker_epoch;
static uint32_t worker_id;

static bool aborted(void)
{
    return worker_epoch != atomic_load(&probe_epoch) ||
           worker_id == atomic_load(&probe_cancelled);
}

void probe_worker(void)
{
    struct dap dap;
    wire_init(&dap);
    dap.aborted = aborted;
    for (;;) {
        struct probe_packet request;
        queue_remove_blocking(&probe_requests, &request);
        uint32_t current = atomic_load(&probe_epoch);
        if (worker_epoch != current) {
            dap.enable(false);
            dap.connected = false;
            worker_epoch = current;
            probe_monitor_reset();
        }
        if (!request.length || request.epoch != current)
            continue;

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
            reply.length = request.length >= 2 ? probe_monitor(&dap, request.data[1], reply.data) : 2;
        } else if (request.data[0] == 0x83) {
            probe_monitor_reset();
            reply.data[0] = 0x83;
            reply.data[1] = 0;
            reply.length = 2;
        } else {
            reply.length = dap_execute(&dap, request.data, request.length, reply.data);
        }
        atomic_store(&probe_active, 0);
        if (reply.length && current == atomic_load(&probe_epoch))
            queue_add_blocking(&probe_replies, &reply);
    }
}
