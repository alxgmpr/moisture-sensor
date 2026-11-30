#!/bin/sh
# Hold 1: flash the soak image and leave it running.
S=$(cd "$(dirname "$0")" && pwd)
i=0; until nrfutil device program --serial-number 802008541 --firmware /Users/alex/moisture-sensor/firmware/sensor-matter/build-rtt/zephyr.signed.hex --options chip_erase_mode=ERASE_RANGES_TOUCHED_BY_FIRMWARE,verify=VERIFY_READ,reset=RESET_SYSTEM >"$S/flash.out" 2>&1; do
  i=$((i+1)); [ $i -ge 40 ] && { echo "flash failed"; tail -3 "$S/flash.out"; exit 1; }; sleep 0.5; done; echo "flashed soak ($i retries)"
