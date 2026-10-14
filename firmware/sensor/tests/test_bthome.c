#include "bthome.h"

#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>

int main(void)
{
    const struct board_bthome_values v = {
        .valid = SENSOR_VALID_ALL,
        .previous_stage = SENSOR_STAGE_SLEEP,
        .temperature_cc = -1234,
        .humidity_cpct = 5678,
        .battery_pct = 87,
        .battery_mv = 3012,
        .moisture1_cpct = 2500,
        .moisture2_cpct = 10000,
    };
    const uint8_t expected[] = {
        0xd2, 0xfc, 0x40,
        0x01, 0x57,
        0x02, 0x2e, 0xfb,
        0x03, 0x2e, 0x16,
        0x0c, 0xc4, 0x0b,
        0x14, 0xc4, 0x09,
        0x14, 0x10, 0x27,
        0x3d, 0x0f, 0xe4,
        0x3d, 0x00, 0x00,
    };
    uint8_t actual[BOARD_BTHOME_PAYLOAD_LEN];

    assert(board_bthome_encode(&v, actual, sizeof actual) == (int)sizeof actual);
    assert(memcmp(actual, expected, sizeof expected) == 0);
    assert(board_bthome_encode(NULL, actual, sizeof actual) == -EINVAL);
    assert(board_bthome_encode(&v, actual, sizeof actual - 1) == -EINVAL);
    struct board_bthome_values uncalibrated = v;
    uncalibrated.omit_moisture = true;
    assert(board_bthome_encode(&uncalibrated, actual, sizeof actual) == 20);
    assert(!memcmp(actual, expected, 14));
    assert(actual[15] == (SENSOR_VALID_BATTERY | SENSOR_VALID_ENVIRONMENT));
    /* Environmental failure preserves battery and both probes, omitting T/RH. */
    struct board_bthome_values partial = v;
    partial.valid &= ~SENSOR_VALID_ENVIRONMENT;
    partial.error = 74;
    const uint8_t no_environment[] = {
        0xd2, 0xfc, 0x40, 0x01, 87, 0x0c, 0xc4, 0x0b,
        0x14, 0xc4, 0x09, 0x14, 0x10, 0x27,
        0x3d, 7, 0xe4, 0x3d, 74, 0,
    };
    assert(board_bthome_encode(&partial, actual, sizeof actual) == sizeof no_environment);
    assert(!memcmp(actual, no_environment, sizeof no_environment));
    /* Only probe 2 survives: positional BTHome must not rename it probe 1. */
    partial.valid = SENSOR_VALID_BATTERY | SENSOR_VALID_SENSE2;
    const uint8_t no_probe1[] = {
        0xd2, 0xfc, 0x40, 0x01, 87, 0x0c, 0xc4, 0x0b,
        0x3d, 1, 0xe4, 0x3d, 74, 0,
    };
    assert(board_bthome_encode(&partial, actual, sizeof actual) == sizeof no_probe1);
    assert(!memcmp(actual, no_probe1, sizeof no_probe1));
    partial.valid = 0;
    assert(board_bthome_encode(&partial, actual, sizeof actual) == 9);
    assert(actual[3] == 0x3d && actual[6] == 0x3d);
    /* Full primary advertisement fits exactly in the legacy 31-byte budget. */
    assert(3 + 2 + BOARD_BTHOME_PAYLOAD_LEN == 31);
    return 0;
}
