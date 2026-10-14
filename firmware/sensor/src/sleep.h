#ifndef SENSOR_SLEEP_H
#define SENSOR_SLEEP_H
#include "sensor.h"
struct sensor_sleep_result {
    int backup_error, wake_error;
};
/* No I2C or timeout-dependent operation follows prepare_wake. */
struct sensor_sleep_result sensor_sleep_prepare(const struct sensor_bus *, uint32_t,
    int (*prepare_wake)(void *, uint64_t), void *);
bool sensor_sleep_can_poweroff(struct sensor_sleep_result);
struct sensor_sleep_actions {
    void *ctx;
    void (*poweroff)(void *);
    void (*wait_100ms)(void *);
    void (*feed)(void *);
    void (*reboot)(void *);
};
void sensor_sleep_finish(struct sensor_sleep_result, uint32_t retry_seconds,
                         const struct sensor_sleep_actions *);
#endif
