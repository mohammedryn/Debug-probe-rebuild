#include "probe_power.h"
#include "probe_pipe.h"
#include "memap.h"
#include "pico/stdlib.h"

bool probe_power_cycle(struct dap *dap, uint32_t epoch, uint16_t off_ms)
{
#if ARGUS_ENABLE_POWER_GATE
    if (off_ms < 1000 || off_ms > 10000)
        return false;
    probe_monitor_stop();
    dap->enable(false);
    dap->connected = false;
    critical_section_enter_blocking(&probe_session_lock);
    if (epoch != atomic_load(&probe_epoch)) {
        critical_section_exit(&probe_session_lock);
        return false;
    }
    gpio_init(ARGUS_POWER_OFF_PIN);
    gpio_put(ARGUS_POWER_OFF_PIN, false);
    gpio_set_dir(ARGUS_POWER_OFF_PIN, GPIO_OUT);
    critical_section_exit(&probe_session_lock);
    sleep_ms(off_ms);
    gpio_set_dir(ARGUS_POWER_OFF_PIN, GPIO_IN);
    return true;
#else
    (void)dap;
    (void)epoch;
    (void)off_ms;
    return false;
#endif
}
