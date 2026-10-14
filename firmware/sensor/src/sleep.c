#include "sleep.h"
#include <errno.h>
struct sensor_sleep_result sensor_sleep_prepare(const struct sensor_bus *bus,
    uint32_t seconds, int (*prepare_wake)(void *, uint64_t), void *ctx)
{
    /* The PMIC runs independently of GRTC in MCU System OFF. Its power-cycle
     * action supplies recovery even if the GRTC setup disables kernel timers.
     * Long low-battery schedules may be shortened to the PMIC timer limit. */
    /* Worst-case PMIC timer clock is 20% fast. Add 25% plus a minute so
     * the backup cannot preempt an ordinary GRTC wake within timer range. */
    uint64_t target = ((uint64_t)seconds * 5 + 3) / 4 + 60;
    uint32_t backup = target > 262144 ? 262144 : (uint32_t)target;
    struct sensor_sleep_result result;
    result.backup_error = bus ? sensor_watchdog_start(bus, backup) : -ENODEV;
    result.wake_error = prepare_wake(ctx, (uint64_t)seconds * 1000000);
    return result;
}
bool sensor_sleep_can_poweroff(struct sensor_sleep_result result)
{
    return !result.backup_error || !result.wake_error;
}

void sensor_sleep_finish(struct sensor_sleep_result result, uint32_t retry_seconds,
                         const struct sensor_sleep_actions *actions)
{
    if (sensor_sleep_can_poweroff(result)) {
        actions->poweroff(actions->ctx);
        return;
    }
    /* prepare_wake may have disabled every kernel timeout even on failure. */
    for (uint64_t i = 0; i < (uint64_t)retry_seconds * 10; i++) {
        if (actions->feed) actions->feed(actions->ctx);
        actions->wait_100ms(actions->ctx);
    }
    actions->reboot(actions->ctx);
}
