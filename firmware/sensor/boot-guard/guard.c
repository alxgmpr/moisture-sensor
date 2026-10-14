/* Board power gate, before MCUboot performs image hashing, RSA, or swapping.
 * This does not bypass image verification or change the trusted signing key. */
#include "sensor.h"
#include "sleep.h"
#include <zephyr/drivers/hwinfo.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/timer/nrf_grtc_timer.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/poweroff.h>
#include <zephyr/sys/reboot.h>

static int transfer(void *ctx, uint8_t address, const uint8_t *w, size_t nw,
                    uint8_t *r, size_t nr)
{
    const struct device *dev = ctx;
    if (nw && nr)
        return i2c_write_read(dev, address, w, nw, r, nr);
    if (nw)
        return i2c_write(dev, w, nw, address);
    return i2c_read(dev, r, nr, address);
}

static void delay(void *ctx, unsigned ms)
{
    ARG_UNUSED(ctx);
    k_msleep(ms);
}

static int prepare_wake(void *ctx, uint64_t us)
{
    ARG_UNUSED(ctx);
    return z_nrf_grtc_wakeup_prepare(us);
}

static void sleep_poweroff(void *ctx) { ARG_UNUSED(ctx); sys_poweroff(); }
static void sleep_wait(void *ctx) { ARG_UNUSED(ctx); k_busy_wait(100000); }
static void sleep_reboot(void *ctx) { ARG_UNUSED(ctx); sys_reboot(SYS_REBOOT_COLD); }

static int guard(void)
{
    const struct device *dev = DEVICE_DT_GET(DT_NODELABEL(i2c22));
    struct sensor_fault fault = {0};
    struct sensor_bus bus = {(void *)dev, transfer, delay, &fault};
    uint16_t mv = 0;
    uint8_t retained = 0, stage = 0, pmic = 0;
    uint32_t cause = 0;
    (void)hwinfo_get_reset_cause(&cause); /* Application still needs these flags. */
    int rc = device_is_ready(dev) ?
        sensor_retained_read(&bus, &retained, &stage, &pmic) : -ENODEV;
    if (!rc)
        rc = sensor_power_probe(&bus, &mv);
    bool planned = (cause & RESET_SOFTWARE) && mv >= SENSOR_RECOVER_BATTERY_MV;
    /* An explicit software reset at a healthy supply is also used by SWD
     * bootloader updates. Watchdog/power-cycle resets must still back off. */
    bool interrupted = !planned && (retained == SENSOR_POWER_BOOTING ||
                                    retained == SENSOR_POWER_ATTEMPT);
    if (!rc && !interrupted && sensor_power_allowed(mv, retained)) {
        rc = sensor_retained_state(&bus, SENSOR_POWER_BOOTING);
        if (!rc)
            rc = sensor_watchdog_start(&bus, 60);
        if (!rc)
            return 0;
    }
    if (device_is_ready(dev)) {
        uint8_t reason = cause & RESET_WATCHDOG ? 0xe1 :
                         ((pmic >> 1) & 15) == 5 ? 0xe2 :
                         interrupted ? 0xe3 : 0xd0;
        (void)sensor_retained_stage(&bus, reason);
        (void)sensor_hibernate(&bus, CONFIG_SENSOR_BOOT_RETRY_SECONDS);
        k_msleep(20);
        (void)sensor_stop(&bus);
    }
    /* If PMIC communication is unavailable, remove the MCU load anyway.
     * After GRTC preparation, use no I2C, logging, or kernel timeouts. */
    struct sensor_sleep_result sleep = sensor_sleep_prepare(device_is_ready(dev) ? &bus : NULL,
        CONFIG_SENSOR_BOOT_RETRY_SECONDS, prepare_wake, NULL);
    const struct sensor_sleep_actions actions = {
        .poweroff = sleep_poweroff, .wait_100ms = sleep_wait, .reboot = sleep_reboot,
    };
    sensor_sleep_finish(sleep, CONFIG_SENSOR_BOOT_RETRY_SECONDS, &actions);
    return 0;
}

SYS_INIT(guard, APPLICATION, 0);
