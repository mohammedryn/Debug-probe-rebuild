#ifndef ARGUS_PROBE_PIPE_H
#define ARGUS_PROBE_PIPE_H

#include "dap.h"
#include "usb_credit.h"
#include "pico/util/queue.h"
#include "pico/critical_section.h"
#include <stdatomic.h>


struct probe_packet {
    uint32_t epoch;
    uint32_t id;
    uint8_t length;
    uint8_t data[DAP_PACKET_SIZE];
};

extern critical_section_t probe_session_lock;
extern queue_t probe_requests;
extern queue_t probe_replies;
extern _Atomic uint32_t probe_epoch;
extern _Atomic uint32_t probe_ready_epoch;
extern _Atomic uint32_t probe_active;
extern _Atomic uint32_t probe_cancelled;
void probe_pipe_init(void);
void probe_pipe_reset(void);
void probe_pipe_abort(void);
void probe_worker(void);

#endif
