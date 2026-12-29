#!/usr/bin/env bash
# Merge MeshCore + factory into one 16MB flash image for production programming.
#
# Offsets match boards/w14_dual_16MB.csv:
#   0x0       bootloader
#   0x8000    partition table
#   0xe000    otadata (0xFF → prefer ota_0 / MeshCore)
#   0x10000   MeshCore (ota_0)
#   0x650000  factory test (ota_1)
#
# Usage:
#   ./scripts/merge_w14_dual_bin.sh \
#       [--meshcore path/to/firmware.bin] \
#       [--factory  path/to/factory.bin] \
#       [--bootloader path/to/bootloader.bin] \
#       [--partitions path/to/partitions.bin] \
#       [-o out.bin]
#
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${ROOT}/w14_dual_merged.bin"
MESHCORE="${ROOT}/.pio/build/meshnology_w14_companion_radio_ble/firmware.bin"
BOOTLOADER="${ROOT}/.pio/build/meshnology_w14_companion_radio_ble/bootloader.bin"
PARTITIONS="${ROOT}/.pio/build/meshnology_w14_companion_radio_ble/partitions.bin"
FACTORY="${HOME}/esp32/w14/w14/build/factory.bin"
OTADATA=""

while [[ $# -gt 0 ]]; do
  case "$1" in
    --meshcore) MESHCORE="$2"; shift 2 ;;
    --factory) FACTORY="$2"; shift 2 ;;
    --bootloader) BOOTLOADER="$2"; shift 2 ;;
    --partitions) PARTITIONS="$2"; shift 2 ;;
    --otadata) OTADATA="$2"; shift 2 ;;
    -o|--output) OUT="$2"; shift 2 ;;
    -h|--help)
      sed -n '2,20p' "$0"
      exit 0
      ;;
    *)
      echo "Unknown arg: $1" >&2
      exit 1
      ;;
  esac
done

# Prefer factory.bin; fall back to firmware.bin from IDF build.
if [[ ! -f "$FACTORY" && -f "${HOME}/esp32/w14/w14/build/firmware.bin" ]]; then
  FACTORY="${HOME}/esp32/w14/w14/build/firmware.bin"
fi

for f in "$MESHCORE" "$FACTORY" "$BOOTLOADER" "$PARTITIONS"; do
  if [[ ! -f "$f" ]]; then
    echo "Missing file: $f" >&2
    exit 1
  fi
done

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

if [[ -z "$OTADATA" ]]; then
  OTADATA="${TMP}/otadata.bin"
  # 0xFF otadata → bootloader selects ota_0 (MeshCore) by default
  dd if=/dev/zero bs=8192 count=1 status=none | tr '\0' '\377' >"$OTADATA"
fi

ESPTOOL=(esptool.py)
if ! command -v esptool.py >/dev/null 2>&1; then
  if command -v esptool >/dev/null 2>&1; then
    ESPTOOL=(esptool)
  elif [[ -x "${HOME}/.platformio/penv/bin/esptool.py" ]]; then
    ESPTOOL=("${HOME}/.platformio/penv/bin/esptool.py")
  elif [[ -x "${HOME}/.platformio/penv/bin/python" ]]; then
    ESPTOOL=("${HOME}/.platformio/penv/bin/python" -m esptool)
  else
    echo "esptool.py not found" >&2
    exit 1
  fi
fi

"${ESPTOOL[@]}" --chip esp32s3 merge_bin \
  -o "$OUT" \
  --flash_mode qio \
  --flash_freq 80m \
  --flash_size 16MB \
  0x0      "$BOOTLOADER" \
  0x8000   "$PARTITIONS" \
  0xe000   "$OTADATA" \
  0x10000  "$MESHCORE" \
  0x650000 "$FACTORY"

echo "Wrote $OUT"
ls -lh "$OUT"
echo "Flash with:"
echo "  ${ESPTOOL[*]} --chip esp32s3 write_flash 0x0 \"$OUT\""
