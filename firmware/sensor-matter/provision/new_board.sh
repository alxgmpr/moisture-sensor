#!/bin/sh
# Generate per-board Matter factory data: own serial, passcode, discriminator, salt.
# Usage: new_board.sh <serial>   (needs OrbStack running: `orb start`)
# Output: provision/<serial>/factory_data.{hex,json,txt,png}. The .txt/.png hold the
# pairing code; the directory is git-ignored.
set -e
[ -n "$1" ] || { echo "usage: $0 <serial>"; exit 1; }
S=$(cd "$(dirname "$0")" && pwd); SN=$1
[ -e "$S/$SN" ] && { echo "$S/$SN already exists; refusing to change a board's identity"; exit 1; }
mkdir "$S/$SN"
M=/workdir/modules/lib/matter
docker run --rm -v ncs-src:/workdir -v "$S/$SN":/out ghcr.io/nrfconnect/sdk-nrf-toolchain:v3.2.2 "
set -e
eval \$(python3 - <<PY
import secrets, base64
bad = {0, 11111111, 22222222, 33333333, 44444444, 55555555, 66666666, 77777777, 88888888, 99999999, 12345678, 87654321}
p = 0
while p in bad: p = secrets.randbelow(99999998) + 1
print(f'PASS={p} DISC={secrets.randbelow(4096)} SALT={base64.b64encode(secrets.token_bytes(32)).decode()}')
PY
)
python3 $M/scripts/tools/nrfconnect/generate_nrfconnect_chip_factory_data.py \
  --sn '$SN' --date \$(date +%F) --vendor_id 65521 --product_id 32781 \
  --vendor_name 'Nordic Semiconductor ASA' --product_name 'Soil Sensor' --hw_ver 0 --hw_ver_str prerelease \
  --dac_cert $M/credentials/development/attestation/Matter-Development-DAC-FFF1-800D-Cert.der \
  --dac_key $M/credentials/development/attestation/Matter-Development-DAC-FFF1-800D-Key.der \
  --pai_cert $M/credentials/development/attestation/Matter-Development-PAI-FFF1-noPID-Cert.der \
  --spake2_it 1000 --spake2_salt \$SALT --discriminator \$DISC --passcode \$PASS --include_passcode --overwrite \
  --product_finish other --generate_onboarding --enable_key 00112233445566778899AABBCCDDEEFF \
  -o /out/factory_data -s $M/scripts/tools/nrfconnect/nrfconnect_factory_data.schema \
  --offset 0x165000 --size 0x1000 >/out/generate.log 2>&1 || { tail -5 /out/generate.log; exit 1; }
" 2>&1 | grep -v "requested image" || true
[ -s "$S/$SN/factory_data.hex" ] || { echo "generation failed"; exit 1; }
echo "generated $S/$SN (pairing code in factory_data.txt / factory_data.png)"
