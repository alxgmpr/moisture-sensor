#!/bin/sh
# One hold: flash diagnostic Matter image, dump its log from RAM, restore release image.
S=$(cd "$(dirname "$0")" && pwd); FW=/Users/alex/moisture-sensor/firmware
J="JLinkExe -NoGui 1 -Device NRF54L15_M33 -If SWD -Speed 4000 -AutoConnect 1"
prog() { i=0; until nrfutil device program --serial-number 802008541 --firmware "$1" --options chip_erase_mode=ERASE_RANGES_TOUCHED_BY_FIRMWARE,verify=VERIFY_READ,reset=RESET_SYSTEM >"$S/flash.out" 2>&1; do
  i=$((i+1)); [ $i -ge 40 ] && { echo "flash failed: $1"; tail -3 "$S/flash.out"; return 1; }; sleep 0.5; done; echo "flashed $(basename $(dirname $1)) ($i retries)"; }
rm -f "$S/diag.bin"
prog "$FW/sensor-matter/build-rtt/zephyr.signed.hex" || exit 1
sleep 20
printf 'connect\nh\nsavebin %s/diag.bin 0x20000000 0x40000\ng\nexit\n' "$S" | $J >/dev/null 2>&1
strings -a "$S/diag.bin" | grep -a "sample rc\|fdc" | head -20
prog "$FW/sensor-matter/build-release/zephyr.signed.hex"
