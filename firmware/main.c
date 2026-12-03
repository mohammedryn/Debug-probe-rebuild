#include "probe_pipe.h"
#include "usb_ids.h"
#include "pico/multicore.h"
#include "tusb.h"

int main(void)
{
    probe_pipe_init();
    multicore_launch_core1(probe_worker);
    tusb_init();
    for (;;) {
        tud_task_ext(0, false);
        usb_poll();
        __wfe();
    }
}
