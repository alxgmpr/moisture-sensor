/* Always-on counterpart of ../sensor/src/main.c's one-boot-per-cycle power
 * sequence. Call from one thread only: the bus has no locking. */
#include "board_power.h"
#include <zephyr/drivers/i2c.h>
#include <zephyr/kernel.h>
#include <zephyr/pm/device.h>
#include <zephyr/pm/device_runtime.h>
#include <zephyr/sys/reboot.h>

static const struct device *const main_bus = DEVICE_DT_GET(DT_NODELABEL(i2c22));
static const struct device *const fdc_bus = DEVICE_DT_GET(DT_NODELABEL(i2c20));
static struct sensor_fault fault;

static int transfer(void *ctx, uint8_t address, const uint8_t *w, size_t nw, uint8_t *r, size_t nr)
{
    ARG_UNUSED(ctx);
    const struct device *dev = address == 0x50 ? fdc_bus : main_bus;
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

static const struct sensor_bus bus = {NULL, transfer, delay, &fault};

static int fdc_bus_is_asleep(void)
{
    enum pm_device_state state;
    int rc = pm_device_state_get(fdc_bus, &state);
    if (rc)
        return rc;
    return pm_device_runtime_is_enabled(fdc_bus) && state == PM_DEVICE_STATE_SUSPENDED ? 0 : -EBUSY;
}

/* ponytail: PMIC hibernate then reboot; no System OFF/GRTC fallback like the
 * BLE image has. Add it if a PMIC that stops answering shows up in testing. */
static void backoff(uint8_t why)
{
    (void)sensor_retained_stage(&bus, why); /* read back at next boot */
    (void)sensor_hibernate(&bus, CONFIG_SENSOR_UV_RETRY_SECONDS);
    k_msleep(1000); /* VOUT normally disappears during this wait. */
    (void)sensor_stop(&bus);
    sys_reboot(SYS_REBOOT_COLD);
}

uint16_t board_boot[4];
uint16_t board_battery_rest_mv;
const struct sensor_fault *board_fault(void) { return &fault; }

int board_power_init(void)
{
    uint8_t retained = 0, stage, reset;
    uint16_t mv = 0;
    if (!device_is_ready(main_bus) || !device_is_ready(fdc_bus))
        return -ENODEV;
    int rc = fdc_bus_is_asleep();
    if (!rc)
        rc = sensor_retained_read(&bus, &retained, &stage, &reset);
    if (!rc)
        rc = sensor_power_probe(&bus, &mv); /* Also stops MCUboot's 60 s timer. */
    if (rc)
        return rc;
    board_boot[0] = retained; board_boot[1] = stage; board_boot[2] = reset; board_boot[3] = mv;
    const uint8_t clear[] = {0xd1, 1}; /* PMIC reset reason is sticky; clear once read. */
    (void)transfer(NULL, 0x74, clear, 2, NULL, 0);
    if (!sensor_power_allowed(mv, retained))
        backoff(0xf1);
    return sensor_retained_state(&bus, SENSOR_POWER_CLEAN);
}

int board_sample(struct sensor_sample *sample)
{
    fault = (struct sensor_fault){0};
    /* ATTEMPT makes the MCUboot guard back off if the cell collapses under
     * the sensing load. ponytail: a collapse during a radio burst is not
     * marked, so it reboots without backoff; mark radio activity if seen. */
    int rc = sensor_retained_state(&bus, SENSOR_POWER_ATTEMPT);
    if (!rc)
        rc = sensor_start(&bus, sample);
    board_battery_rest_mv = sample->battery_mv; /* sensor_start() reads it before loading the cell */
    if (!rc)
        rc = sensor_measure_partial(&bus, sample);
    int stop = fdc_bus_is_asleep();
    if (!stop)
        stop = sensor_stop(&bus);
    if (stop || !(sample->valid & SENSOR_VALID_BATTERY))
        backoff(stop ? 0xf2 : 0xf3); /* Rail not confirmed off, or input below the floor. */
    stop = sensor_retained_state(&bus, SENSOR_POWER_CLEAN);
    return rc ? rc : stop;
}
