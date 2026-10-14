#include "../src/sensor.h"
#include "../src/sleep.h"
#include "../src/bthome.h"
#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
struct fixture {
    uint8_t pm[256];
    uint16_t fdc[256];
    int calls, fail_at, delays;
    bool timeout, bad_crc, unsafe_mode, heater;
    int32_t input_ff[2];
    struct sensor_fault fault;
    unsigned now_ms, fdc_ready_ms, adc_busy_ms, off_delay_ms;
    unsigned watchdog_ms;
    bool stuck_on, watchdog_expired, timer_stuck;
};
static int transfer(void *ctx, uint8_t addr, const uint8_t *w, size_t nw, uint8_t *r, size_t nr) {
    struct fixture *f = ctx;
    if (++f->calls == f->fail_at)
        return -EIO;
    if (addr == 0x74) {
        assert(nw >= 1);
        if (nr) {
            assert(nr == 1);
            *r = f->pm[w[0]];
            return 0;
        }
        for (size_t i = 1; i < nw; i++)
            f->pm[w[0] + i - 1] = w[i];
        if (w[0] == 0xd8) f->pm[0xd9] = f->pm[0xd7];
        if (w[0] == 0xb1) {
            f->pm[0xb7] = 0;
            f->watchdog_ms = 0;
        }
        if (w[0] == 0xb0) {
            f->pm[0xb7] = f->timer_stuck ? 0 : 1;
            unsigned ticks = (f->pm[0xb4] << 16) | (f->pm[0xb5] << 8) | f->pm[0xb6];
            f->watchdog_ms = ((uint64_t)(ticks + 1) * 1000) / 64;
        }
        if (w[0] == 0xb2 && f->pm[0xb7])
            f->watchdog_ms = 20000;
        if (w[0] == 0x06)
            f->pm[1] &= ~w[1];
        if (w[0] == 0x90) {
            assert(!(f->pm[0x9d] & 3)); /* A busy ADC ignores a new trigger. */
            if (!f->timeout)
                f->pm[1] |= f->pm[0x91] == 4 ? 8 : 1;
        }
        if (w[0] == 0x69) {
            if (w[1])
                f->pm[0x6e] = 6;
            else if (!f->off_delay_ms && !f->stuck_on)
                f->pm[0x6e] &= ~0x0c; /* SW may remain set while disabled. */
        }
        return 0;
    }
    if (addr == 0x50) {
        assert(f->pm[0x69] == 1 && f->pm[0x24] == 1);
        if (nr) {
            assert(nw == 1 && nr == 2);
            if (*w == 12 && !f->timeout && f->now_ms >= f->fdc_ready_ms)
                f->fdc[12] |= 8;
            r[0] = f->fdc[*w] >> 8;
            r[1] = f->fdc[*w];
            return 0;
        }
        assert(nw == 3);
        uint16_t v = (w[1] << 8) | w[2];
        f->fdc[w[0]] = v;
        if (w[0] == 8 || w[0] == 9)
            f->unsafe_mode |= ((v >> 10) & 7) != 4;
        if (w[0] == 12 && (v & 0x80)) {
            int ch = f->fdc[8] >> 13;
            int dac = (f->fdc[8] >> 5) & 31;
            int64_t val = (int64_t)(f->input_ff[ch] - dac * 3125) * 524288 / 1000;
            if (val > 8388607)
                val = 8388607;
            if (val < -8388608)
                val = -8388608;
            uint32_t raw = (uint32_t)val & 0xffffff;
            f->fdc[0] = raw >> 8;
            f->fdc[1] = (raw & 255) << 8;
            f->fdc_ready_ms = f->now_ms + 10; /* 100 samples/s, not instantaneous. */
        }
        return 0;
    }
    assert(addr == 0x44);
    if (nw) {
        assert(nw == 1);
        f->heater |= *w != 0xfd;
        return 0;
    }
    assert(nr == 6);
    r[0] = 0x66;
    r[1] = 0x66;
    r[2] = sensor_crc(r, 2);
    r[3] = 0x80;
    r[4] = 0;
    r[5] = sensor_crc(r + 3, 2);
    if (f->bad_crc)
        r[5] ^= 1;
    return 0;
}
static void delay(void *ctx, unsigned ms) {
    struct fixture *f = ctx;
    f->delays += ms;
    f->now_ms += ms;
    if (f->adc_busy_ms) {
        if (ms >= f->adc_busy_ms)
            f->pm[0x9d] &= ~3;
        f->adc_busy_ms = ms >= f->adc_busy_ms ? 0 : f->adc_busy_ms - ms;
    }
    if (!f->pm[0x69] && !f->stuck_on && f->off_delay_ms) {
        if (ms >= f->off_delay_ms)
            f->pm[0x6e] &= ~0x0c;
        f->off_delay_ms = ms >= f->off_delay_ms ? 0 : f->off_delay_ms - ms;
    }
    if (f->pm[0xb7]) {
        if (ms >= f->watchdog_ms) {
            f->watchdog_expired = true;
            f->watchdog_ms = 0;
        } else {
            f->watchdog_ms -= ms;
        }
    }
}
static void init(struct fixture *f) {
    memset(f, 0, sizeof(*f));
    f->pm[0x96] = 240;
    f->pm[0x99] = 255;
    f->fdc[0xfe] = 0x5449;
    f->fdc[0xff] = 0x1004;
    f->input_ff[0] = 52000;
    f->input_ff[1] = 9000;
}
struct wake_fixture { struct fixture *bus; int error; int transfers; uint64_t us; };
static int prepare_wake(void *ctx, uint64_t us) {
    struct wake_fixture *w = ctx;
    w->us = us;
    w->transfers = w->bus->calls;
    return w->error;
}
struct sleep_actions_fixture { unsigned offs, waits, feeds, reboots; };
static void action_off(void *ctx) { ((struct sleep_actions_fixture *)ctx)->offs++; }
static void action_wait(void *ctx) { ((struct sleep_actions_fixture *)ctx)->waits++; }
static void action_feed(void *ctx) { ((struct sleep_actions_fixture *)ctx)->feeds++; }
static void action_reboot(void *ctx) { ((struct sleep_actions_fixture *)ctx)->reboots++; }
int main(void) {
    struct fixture f;
    struct sensor_sample s;
    struct sensor_bus b = {&f, transfer, delay, &f.fault};
    uint8_t check[] = {0xbe, 0xef};
    assert(sensor_crc(check, 2) == 0x92);
    init(&f);
    assert(sensor_start(&b, &s) == 0);
    assert(s.battery_mv == 3000 && s.output_mv >= 3290);
    assert(f.pm[0x22] == 30 && f.pm[0x23] == 1 && f.pm[0x24] == 1);
    assert(f.pm[0x6f] == 0x14 && f.pm[0x6c] == 1 && f.pm[0xb3] == 2);
    assert(sensor_measure(&b, &s) == 0);
    assert(s.temperature_cc == 2500 && s.humidity_cpct == 5650);
    assert(s.capacitance_ff[0] >= 51998 && s.capacitance_ff[0] <= 52001);
    assert(s.capacitance_ff[1] >= 8998 && s.capacitance_ff[1] <= 9001);
    assert(!f.unsafe_mode && !f.heater);
    assert(sensor_radio_start(&b) == 0);
    assert(!f.pm[0x69] && !f.pm[0x24] && f.pm[0xb7]);
    assert(sensor_stop(&b) == 0 && !f.pm[0x69] && !f.pm[0xb7] && !f.pm[0x24]);
    int total = f.calls;
    /* A single transient bus failure at every transaction must remain recoverable. */
    for (int i = 1; i <= total; i++) {
        init(&f);
        f.fail_at = i;
        int rc = sensor_start(&b, &s);
        if (!rc)
            rc = sensor_measure(&b, &s);
        if (!rc)
            rc = sensor_radio_start(&b);
        int stop = sensor_stop(&b);
        if (stop) {
            f.fail_at = 0;
            assert(sensor_stop(&b) == 0);
        }
        assert(!f.pm[0x69] && !f.unsafe_mode && !f.heater);
    }
    init(&f);
    f.pm[0x96] = 63; /* 787 mV: below the board input floor. */
    assert(sensor_start(&b, &s) == -ERANGE);
    assert(!f.pm[0x69]);
    assert(sensor_stop(&b) == 0);
    /* Sensing is allowed only at/above the board floor. */
    const uint8_t allowed_battery[] = {144, 152, 160, 240};
    for (unsigned i = 0; i < sizeof(allowed_battery); i++) {
        init(&f);
        f.pm[0x96] = allowed_battery[i];
        assert(sensor_start(&b, &s) == 0);
        assert(sensor_measure(&b, &s) == 0);
        assert(sensor_radio_start(&b) == 0);
        assert(sensor_stop(&b) == 0);
    }
    init(&f);
    assert(sensor_start(&b, &s) == 0);
    f.pm[0x96] = 63; /* Input collapse during sensing suppresses the reading. */
    assert(sensor_measure(&b, &s) == -ERANGE);
    assert(sensor_stop(&b) == 0);
    init(&f);
    assert(sensor_start(&b, &s) == 0);
    f.pm[0x99] = 200; /* Auto-mode rail below 3.15 V must reject radio start. */
    assert(sensor_radio_start(&b) == -ERANGE);
    assert(!f.pm[0x69] && !f.pm[0x24] && f.pm[0xb7]);
    assert(sensor_stop(&b) == 0);
    init(&f);
    assert(sensor_start(&b, &s) == 0);
    assert(sensor_radio_start(&b) == 0);
    /* A connected Measure-now request returns to HP only for sensing. */
    assert(sensor_start(&b, &s) == 0 && f.pm[0x24] == 1);
    assert(sensor_measure(&b, &s) == 0);
    assert(sensor_radio_start(&b) == 0 && !f.pm[0x24]);
    assert(sensor_stop(&b) == 0);
    init(&f);
    f.timeout = true;
    assert(sensor_start(&b, &s) == -ETIMEDOUT);
    assert(f.fault.address == 0x74 && f.fault.reg == 0x01 && f.fault.mask == 1);
    assert(f.delays < 200);
    assert(sensor_stop(&b) == 0);
    init(&f);
    assert(sensor_start(&b, &s) == 0);
    f.timeout = true;
    assert(sensor_measure(&b, &s) == -ETIMEDOUT);
    assert(f.fault.address == 0x50 && f.fault.reg == 0x0c && f.fault.observed == 0x480);
    assert(f.delays < 500);
    assert(sensor_stop(&b) == 0);
    assert(f.fault.address == 0x50); /* Cleanup must retain the failing chip/register. */
    init(&f);
    assert(sensor_start(&b, &s) == 0);
    f.bad_crc = true;
    assert(sensor_measure(&b, &s) == -EBADMSG);
    assert(sensor_stop(&b) == 0);
    init(&f);
    assert(sensor_start(&b, &s) == 0);
    f.input_ff[0] = 130000;
    assert(sensor_measure(&b, &s) == -ERANGE);
    assert(sensor_stop(&b) == 0);
    init(&f);
    f.pm[0x34] = 1; /* PMIC reports LP despite accepted force-HP setting. */
    assert(sensor_start(&b, &s) == -ETIMEDOUT);
    assert(f.fault.reg == 0x34 && f.fault.observed == 1 && f.fault.expected == 0);
    assert(!f.pm[0x69]);
    assert(sensor_stop(&b) == 0);
    init(&f);
    f.pm[0x9d] = 2;
    f.adc_busy_ms = 7; /* Conversion survived an MCU reset. */
    assert(sensor_start(&b, &s) == 0);
    assert(sensor_stop(&b) == 0);
    init(&f);
    f.pm[0x9d] = 2; /* ADC never becomes available. */
    assert(sensor_start(&b, &s) == -ETIMEDOUT);
    assert(f.fault.reg == 0x9d && !f.pm[0x90]);
    assert(sensor_stop(&b) == 0);
    init(&f);
    assert(sensor_start(&b, &s) == 0);
    f.off_delay_ms = 7;
    unsigned before = f.now_ms;
    assert(sensor_sensors_off(&b) == 0);
    assert(f.now_ms >= before + 7 && f.pm[0x6e] == 2);
    assert(f.pm[0xb7] && f.pm[0x24]);
    assert(sensor_radio_start(&b) == 0);
    /* A five-minute BLE window must not trip the independent 20 s watchdog. */
    for (unsigned i = 0; i < 300; i++) {
        assert(sensor_watchdog_feed(&b) == 0);
        delay(&f, 1000);
        assert(!f.pm[0x69] && !f.pm[0x24] && !f.watchdog_expired);
    }
    assert(sensor_stop(&b) == 0);
    delay(&f, 60000);
    assert(!f.watchdog_expired);
    init(&f);
    assert(sensor_start(&b, &s) == 0);
    assert(sensor_sensors_off(&b) == 0);
    delay(&f, 20000); /* A stalled foreground must still power-cycle. */
    assert(f.watchdog_expired);
    init(&f);
    assert(sensor_start(&b, &s) == 0);
    f.stuck_on = true;
    assert(sensor_radio_start(&b) == -ETIMEDOUT);
    assert(f.pm[0x24] && f.pm[0xb7]);
    assert(sensor_stop(&b) == -ETIMEDOUT);
    assert(f.fault.reg == 0x6e && f.pm[0xb7] && f.pm[0x24]);
    f.stuck_on = false;
    assert(sensor_stop(&b) == 0);
    init(&f);
    f.fail_at = 1;
    assert(sensor_watchdog_feed(&b) == -EIO);
    assert(f.fault.address == 0x74 && f.fault.reg == 0xb2 && f.fault.mask == 0);
    init(&f);
    assert(!sensor_watchdog_start(&b, 60));
    assert(f.pm[0xb3] == 2 && f.pm[0xb7] == 1);
    assert(f.pm[0xb4] == 0 && f.pm[0xb5] == 14 && f.pm[0xb6] == 255);
    int watchdog_calls = f.calls;
    assert(sensor_watchdog_start(&b, 0) == -EINVAL);
    assert(sensor_watchdog_start(&b, 262145) == -EINVAL);
    assert(f.calls == watchdog_calls);
    for (int fail = 1; fail <= watchdog_calls; fail++) {
        init(&f); f.fail_at = fail;
        assert(sensor_watchdog_start(&b, 60) < 0);
    }
    assert(!sensor_power_allowed(1799, SENSOR_POWER_CLEAN));
    assert(sensor_power_allowed(1800, SENSOR_POWER_CLEAN));
    assert(!sensor_power_allowed(1999, SENSOR_POWER_BLOCKED));
    assert(sensor_power_allowed(2000, SENSOR_POWER_BLOCKED));
    init(&f);
    uint16_t mv;
    f.pm[0x96] = 64;
    assert(!sensor_power_probe(&b, &mv) && mv == 800);
    assert(!f.pm[0x69] && !f.pm[0x24] && !f.pm[0xb7]);
    assert(!sensor_retained_state(&b, SENSOR_POWER_ATTEMPT));
    uint8_t saved = f.pm[0xd9];
    init(&f); /* PMIC power-cycle reset preserves the VBAT-domain scratch. */
    f.pm[0xd9] = saved;
    uint8_t state, stage, reset;
    assert(!sensor_retained_read(&b, &state, &stage, &reset));
    assert(state == SENSOR_POWER_ATTEMPT);
    assert(!sensor_hibernate(&b, 3600));
    assert(f.pm[0xd9] == SENSOR_POWER_BLOCKED && f.pm[0xb3] == 3);
    assert(f.pm[0xb4] == 3 && f.pm[0xb5] == 0x83 && f.pm[0xb6] == 0xff);
    assert(f.pm[0xc8] == 1 && !f.pm[0x69] && !f.pm[0x24]);
    int hibernate_calls = f.calls;
    assert(sensor_hibernate(&b, 0) == -EINVAL);
    assert(sensor_hibernate(&b, 262145) == -EINVAL);
    assert(f.calls == hibernate_calls);
    init(&f);
    assert(!sensor_hibernate(&b, 60));
    hibernate_calls = f.calls;
    for (int fail = 1; fail <= hibernate_calls; fail++) {
        init(&f); f.fail_at = fail;
        assert(sensor_hibernate(&b, 60) < 0);
        assert(!f.pm[0xc8]); /* Never enter hibernate with an unverified timer. */
    }
    init(&f);
    assert(!sensor_power_probe(&b, &mv));
    int probe_calls = f.calls;
    for (int fail = 1; fail <= probe_calls; fail++) {
        init(&f); f.fail_at = fail;
        assert(sensor_power_probe(&b, &mv) < 0);
        assert(!f.pm[0x69] && !f.pm[0x24]);
    }
    /* A humidity CRC failure must retain valid capacitance and voltage. */
    init(&f);
    s = (struct sensor_sample){0};
    assert(!sensor_start(&b, &s));
    f.bad_crc = true;
    assert(sensor_measure_partial(&b, &s) == -EBADMSG);
    assert(s.valid == (SENSOR_VALID_BATTERY | SENSOR_VALID_SENSE1 | SENSOR_VALID_SENSE2));
    assert(f.fault.address == 0x44 && f.fault.reg == 0xfd);
    assert(f.fault.mask == 0xff && f.fault.observed != f.fault.expected);
    assert(s.battery_mv == 3000 && s.capacitance_ff[0] == 52000);
    assert(!sensor_radio_start(&b)); /* Radio safe after a component failure. */
    struct board_bthome_values packet = {.valid = s.valid, .battery_mv = s.battery_mv,
        .error = EBADMSG, .moisture1_cpct = 123, .moisture2_cpct = 456};
    uint8_t payload[BOARD_BTHOME_PAYLOAD_LEN];
    assert(board_bthome_encode(&packet, payload, sizeof payload) == 20);
    assert(payload[8] == 0x14 && payload[14] == 0x3d);
    assert(!sensor_stop(&b));
    /* First probe out of range does not prevent probe 2 or ambient readings. */
    init(&f); assert(!sensor_start(&b, &s)); f.input_ff[0] = 130000;
    assert(sensor_measure_partial(&b, &s) == -ERANGE);
    assert(s.valid == (SENSOR_VALID_ALL & ~SENSOR_VALID_SENSE1));
    assert(!sensor_stop(&b));
    init(&f); assert(!sensor_start(&b, &s)); f.input_ff[1] = 130000;
    assert(sensor_measure_partial(&b, &s) == -ERANGE);
    assert(s.valid == (SENSOR_VALID_ALL & ~SENSOR_VALID_SENSE2));
    assert(!sensor_stop(&b));
    /* Missing FDC must still report environment and a freshly checked battery. */
    init(&f); assert(!sensor_start(&b, &s)); f.fdc[0xfe] = 0;
    assert(sensor_measure_partial(&b, &s) == -ENODEV);
    assert(s.valid == (SENSOR_VALID_BATTERY | SENSOR_VALID_ENVIRONMENT));
    assert(!sensor_stop(&b));
    /* Even after a prior successful sample, undervoltage clears battery validity. */
    init(&f); assert(!sensor_start(&b, &s)); assert(!sensor_measure_partial(&b, &s));
    f.pm[0x96] = 63;
    assert(sensor_measure_partial(&b, &s) == -ERANGE);
    assert(!(s.valid & SENSOR_VALID_BATTERY));
    assert(!sensor_stop(&b));
    /* Wake setup failure leaves a verified independent timer armed. */
    init(&f); assert(!sensor_stop(&b));
    struct wake_fixture wake = {&f, -EIO, 0, 0};
    struct sensor_sleep_result asleep = sensor_sleep_prepare(&b, 900, prepare_wake, &wake);
    assert(asleep.wake_error == -EIO && !asleep.backup_error);
    assert(sensor_sleep_can_poweroff(asleep));
    assert(f.pm[0xb7] && f.pm[0xb3] == 2 && !f.pm[0x69] && !f.pm[0x24]);
    assert(wake.us == 900000000 && f.calls == wake.transfers);
    assert(f.watchdog_ms == 1185000);
    delay(&f, 1185000);
    assert(f.watchdog_expired); /* No permanent sleep even without GRTC. */
    /* GRTC alone is sufficient if backup programming fails. */
    init(&f); f.fail_at = 1; wake.error = 0;
    asleep = sensor_sleep_prepare(&b, 60, prepare_wake, &wake);
    assert(asleep.backup_error && !asleep.wake_error && sensor_sleep_can_poweroff(asleep));
    assert(f.calls == wake.transfers);
    /* PMIC silently ignores timer start: require readback, not ATT/I2C success. */
    init(&f); f.timer_stuck = true; wake.error = -EIO;
    asleep = sensor_sleep_prepare(&b, 60, prepare_wake, &wake);
    assert(asleep.backup_error == -ETIMEDOUT && asleep.wake_error);
    assert(!sensor_sleep_can_poweroff(asleep));
    assert(f.calls == wake.transfers); /* No I2C after GRTC disabled kernel timers. */
    /* Long configured sleeps remain bounded by the independent timer. */
    init(&f); wake.error = 0;
    asleep = sensor_sleep_prepare(&b, 604800, prepare_wake, &wake);
    assert(sensor_sleep_can_poweroff(asleep) && f.watchdog_ms == 262144000);
    assert(wake.us == UINT64_C(604800000000));
    /* A failed write at every backup transaction must still try GRTC exactly
     * once, with no later I2C calls. Existing first-fault evidence survives. */
    init(&f); wake.error = 0;
    asleep = sensor_sleep_prepare(&b, 900, prepare_wake, &wake);
    int backup_calls = wake.transfers;
    for (int i = 1; i <= backup_calls; i++) {
        init(&f); f.fail_at = i; wake.error = -EIO;
        asleep = sensor_sleep_prepare(&b, 900, prepare_wake, &wake);
        assert(asleep.backup_error && asleep.wake_error && !sensor_sleep_can_poweroff(asleep));
        assert(f.calls == wake.transfers);
    }
    /* Sleep setup must not overwrite a retained sensor-error stage. */
    init(&f); f.pm[0xda] = 61; wake.error = -EIO;
    asleep = sensor_sleep_prepare(&b, 900, prepare_wake, &wake);
    assert(f.pm[0xda] == 61 && sensor_sleep_can_poweroff(asleep));
    /* Execute the same final handoff policy used by main and MCUboot. */
    struct sleep_actions_fixture observed = {0};
    struct sensor_sleep_actions actions = {&observed, action_off, action_wait, action_feed, action_reboot};
    asleep = (struct sensor_sleep_result){.backup_error = -EIO, .wake_error = -EIO};
    sensor_sleep_finish(asleep, 60, &actions);
    assert(!observed.offs && observed.waits == 600 && observed.feeds == 600 && observed.reboots == 1);
    observed = (struct sleep_actions_fixture){0};
    asleep.backup_error = 0;
    sensor_sleep_finish(asleep, 60, &actions);
    assert(observed.offs == 1 && !observed.waits && !observed.reboots);
    observed = (struct sleep_actions_fixture){0};
    asleep.backup_error = -EIO; asleep.wake_error = 0;
    sensor_sleep_finish(asleep, 60, &actions);
    assert(observed.offs == 1 && !observed.waits && !observed.reboots);
    puts("sensor: measurements, CRC, range, bounded waits and bus-fault cleanup passed");
}
