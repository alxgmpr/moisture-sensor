#ifndef BOARD_POWER_H
#define BOARD_POWER_H
#include "sensor.h"
/* Stop MCUboot's boot watchdog and apply the input-voltage gate. Does not
 * return below the gate: the PMIC hibernates and the board cold-boots later. */
int board_power_init(void);
/* One gated measurement. Leaves the sensor rail off, boost in Auto and the
 * PMIC timer stopped. Returns the first error; valid fields are kept. */
int board_sample(struct sensor_sample *sample);
/* Read at boot: retained power state, stage, PMIC reset reason, battery mV.
 * Stage after a hibernate says who asked for it: 0xe1 MCU watchdog reset,
 * 0xe2 PMIC watchdog power cycle, 0xe3 reset during a sample or boot, 0xd0
 * guard supply gate (all from MCUboot's guard); 0xf1 app supply gate, 0xf2
 * sensor rail not confirmed off, 0xf3 battery reading invalid (app). */
extern uint16_t board_boot[4];
/* Battery mV from the last board_sample(), read before the boost is forced to
 * high power and the sensors are switched on. sample->battery_mv is the loaded value. */
extern uint16_t board_battery_rest_mv;
const struct sensor_fault *board_fault(void);
#endif
