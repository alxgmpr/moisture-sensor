# Firmware fault reporting and autonomous wake recovery

Production source version: **0.2.30**. Maintenance source version: **0.2.31**.
No device was flashed and no Home Assistant configuration was changed.

## Changes

- Measure the two FDC channels and SHT independently, preserving valid
  components after another component fails. Refresh battery validity after
  measurement; invalid/undervoltage input still suppresses advertising.
- Advertise valid fields and two BTHome diagnostic count objects after safe
  rail shutdown and radio-output checks. Do not fabricate zero measurements.
  If SENSE1 is invalid, omit both positional moisture objects; valid SENSE2
  remains accessible by GATT without renaming it SENSE1. Keep the configured
  low-battery cadence; healthy-voltage component faults retry after 60 seconds.
  A partial sample does not confirm a pending MCUboot test image.
- Arm and read back the independent nPM2100 watchdog power-cycle timer before
  preparing GRTC System OFF. Replace the old disarmed-watchdog handoff in
  both application and MCUboot guard. Include 25% plus a minute of margin for
  the datasheet's worst-case fast timer. No bus transaction or kernel timeout
  runs after GRTC preparation.
- If GRTC preparation fails, the verified PMIC timer still provides a wake.
  If PMIC arming fails but GRTC succeeds, use GRTC. If both fail, do not enter
  System OFF: CPU busy-wait through the quiet retry interval, feeding the MCU
  watchdog when available, then reboot. A physical failure that prevents CPU
  execution or supply delivery remains outside software recovery guarantees.
- Preserve sensor-error stage 61 across sleep rather than replacing it with
  a generic fallback stage. Record planned healthy sleep as retained stage
  0xe4. A later PMIC watchdog reset with that prior stage indicates expiry of
  the sleep backup; it does not uniquely prove the original GRTC errno or
  exclude a CPU hang. A full supply loss may erase even PMIC diagnostics.
- Populate address/register fault evidence for SHT CRC and FDC ID/range
  failures. Read-only GATT status version 2 is 57 bytes: existing reset/stage
  diagnostics, per-component validity, and first-fault address, register,
  observed value, comparison mask, and expected value. The dashboard accepts
  both legacy status v1 and v2, shows partial values and diagnostics, and lets
  a valid individual probe capture calibration despite another sensor's fault.
  Configuration storage and writes remain version 1 with unchanged partitions.

## Receiver contract

Validity bits: battery=1, SENSE1=2, SENSE2=4, temperature/RH=8.
The first 0x3d count is `(previous_stage << 8) | reported_validity`; the second is the
absolute current sample errno, saturated at uint16 maximum. A full healthy
primary advertisement occupies exactly 31 bytes including AD headers/flags.

Home Assistant may preserve an older value for an omitted measurement. A
receiver or automation must use validity before treating that value as fresh.
The broadcast mask clears moisture bits when calibration is disabled or positional identity prevents sending a surviving SENSE2. The GATT mask still describes raw-component validity. The diagnostics make that distinction observable; this change does not add HA
receiver templates or change deployed automations.

The PMIC's 24-bit timer caps the independent backup at 262144 seconds. An
exceptionally long configured sleep can be interrupted earlier, including at
about 58 hours with the fastest specified timer clock. Default 15-minute and
hourly schedules retain their normal GRTC timing. Qualification of sleep
current with the timer active and actual watchdog recovery remains required.

## Validation

- `sh firmware/sensor/tests/run.sh`: passed.
- `CFLAGS='-fsanitize=undefined,address -fno-omit-frame-pointer' sh
  firmware/sensor/tests/run.sh`: passed.
- Sensor-driver tests include SHT CRC rejection with valid probes/battery,
  either probe out of range while other components remain valid, missing FDC,
  clearing stale battery validity on undervoltage, and safe radio preparation
  after a component error.
- Packet tests assert exact partial payload bytes, omission of invalid fields,
  preserved positional probe identity, diagnostic-only encoding, and the
  legacy advertising size budget.
- The application and boot guard share the host-tested sleep policy. Tests
  inject GRTC failure, every PMIC backup transaction failure, a silently
  ignored timer start, both wake sources failing, long intervals, retained
  stage preservation, and the actual final poweroff-versus-delayed-reboot
  callbacks. The fixture checks that no I2C follows GRTC preparation and that
  the independent watchdog expires when GRTC fails.
- Browser protocol tests check v1 compatibility, v2 validity, signed sample
  error, reset/stage diagnostics, detailed fault fields, and malformed lengths.
- Version, source partition map, generated partition map and JS syntax checks
  pass. Normal sensor and maintenance sysbuild compilation checks include the
  modified MCUboot guard.

## Build and deployment boundary

The available local toolchain is NCS **v3.4.1**, rather than the deployed
**v3.2.2**. For compilation checks only, enable
`SB_CONFIG_PARTITION_MANAGER=y` and supply a temporary copy of `pm_static.yml`
with a reserved unused `0x165000..0x17d000` tail to account for the newer SDK's
reported RRAM capacity. All deployed bootloader, application, OTA slot and ZMS
addresses/sizes remain identical, as verified by the partition validator. The
repository partition map was not modified. SDK deprecation warnings remain.
These builds use the SDK development signing key; do not deploy their images.

A release requires the deployed SDK and protected production RSA-2048 key,
existing signed-package validation, and physical qualification of GRTC-error
recovery, PMIC backup expiry, partial reporting, interrupted sensing, preserved
settings, power consumption, and low-voltage behavior. Application OTA cannot
update the installed boot guard; that update needs the existing separate SWD
process with preservation checks and full readback. Existing deployed devices
remain on their current firmware until that work is performed.
