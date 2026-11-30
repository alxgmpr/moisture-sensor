#!/bin/sh
# One probe hold (~40 s): bring up a board with MCUboot + release app + its factory data.
# A full flash first erases the settings/factory/spare area so no old pairing or data survives.
# Usage: flash_board.sh <serial> [factory-only]
[ -s "$(dirname "$0")/$1/factory_data.hex" ] || { echo "usage: $0 <serial> [factory-only]  (run new_board.sh first)"; exit 1; }
S=$(cd "$(dirname "$0")" && pwd)
J="JLinkExe -NoGui 1 -Device NRF54L15_M33 -If SWD -Speed 4000 -AutoConnect 1"
prog() { i=0; until nrfutil device program --serial-number 802008541 --firmware "$1" --options chip_erase_mode=ERASE_RANGES_TOUCHED_BY_FIRMWARE,verify=VERIFY_READ,reset=$2 >"$S/flash.out" 2>&1; do
  i=$((i+1)); [ $i -ge 30 ] && { echo "flash failed: $1"; tail -3 "$S/flash.out"; return 1; }; sleep 0.5; done; echo "flashed $(basename "$1") ($i retries)"; }
if [ "$2" != factory-only ]; then
  t0=$(date +%s); ok=0
  while [ $(( $(date +%s) - t0 )) -lt 20 ]; do
    rm -f "$S/area.bin"
    printf 'connect\nh\nerase 0x164000 0x17d000\nsavebin %s/area.bin 0x164000 0x19000\nexit\n' "$S" | $J >"$S/flash.out" 2>&1
    [ -s "$S/area.bin" ] && { ok=1; break; }; sleep 1
  done
  [ $ok = 1 ] || { echo "connect failed"; exit 1; }
  [ "$(tr -d '\377' <"$S/area.bin" | wc -c | tr -d ' ')" = 0 ] && echo "data area erased" || { echo "data area erase FAILED"; rm -f "$S/area.bin"; exit 1; }
  rm -f "$S/area.bin"
  prog "$S/../build-release/merged.hex" RESET_NONE || exit 1
fi
prog "$S/$1/factory_data.hex" RESET_SYSTEM || exit 1
rm -f "$S/flash.out"
