#!/bin/sh
# Hold 2: dump RAM without resetting, print the soak log. Pass "restore" to reflash release after.
S=$(cd "$(dirname "$0")" && pwd)
rm -f "$S/soak.bin"
printf 'connect\nh\nsavebin %s/soak.bin 0x20000000 0x40000\ng\nexit\n' "$S" | JLinkExe -NoGui 1 -Device NRF54L15_M33 -If SWD -Speed 4000 -AutoConnect 1 >/dev/null 2>&1
uv run --no-project python "$S/soak_parse.py" "$S/soak.bin"
if [ "$1" = restore ]; then
  i=0; until nrfutil device program --serial-number 802008541 --firmware /Users/alex/moisture-sensor/firmware/sensor-matter/build-release/zephyr.signed.hex --options chip_erase_mode=ERASE_RANGES_TOUCHED_BY_FIRMWARE,verify=VERIFY_READ,reset=RESET_SYSTEM >"$S/flash.out" 2>&1; do
    i=$((i+1)); [ $i -ge 40 ] && { echo "restore failed"; exit 1; }; sleep 0.5; done; echo "restored release"
fi
