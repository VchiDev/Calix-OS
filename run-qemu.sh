#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
EFI="$ROOT/build/EFI/BOOT/BOOTX64.EFI"
ESP="$ROOT/build/esp"
VARS="$ROOT/build/OVMF_VARS.fd"

if [[ ! -f "$EFI" ]]; then
  echo "Calix EFI image not found. Build it first with: ./build.sh" >&2
  exit 1
fi
if ! command -v qemu-system-x86_64 >/dev/null 2>&1; then
  echo "QEMU is missing. Install it with: sudo apt install qemu-system-x86 ovmf" >&2
  exit 1
fi

find_firmware() {
  local candidate
  for candidate in "$@"; do
    if [[ -f "$candidate" ]]; then
      printf '%s\n' "$candidate"
      return 0
    fi
  done
  return 1
}

OVMF_CODE="${OVMF_CODE:-$(find_firmware \
  /usr/share/OVMF/OVMF_CODE_4M.fd \
  /usr/share/OVMF/OVMF_CODE.fd \
  /usr/share/edk2/x64/OVMF_CODE.fd \
  /usr/share/qemu/OVMF_CODE.fd || true)}"
OVMF_VARS_TEMPLATE="${OVMF_VARS_TEMPLATE:-$(find_firmware \
  /usr/share/OVMF/OVMF_VARS_4M.fd \
  /usr/share/OVMF/OVMF_VARS.fd \
  /usr/share/edk2/x64/OVMF_VARS.fd \
  /usr/share/qemu/OVMF_VARS.fd || true)}"

if [[ -z "$OVMF_CODE" || ! -f "$OVMF_CODE" ]]; then
  echo "Could not locate OVMF_CODE firmware. Install ovmf or set OVMF_CODE." >&2
  exit 1
fi
if [[ -z "$OVMF_VARS_TEMPLATE" || ! -f "$OVMF_VARS_TEMPLATE" ]]; then
  echo "Could not locate OVMF_VARS firmware. Install ovmf or set OVMF_VARS_TEMPLATE." >&2
  exit 1
fi

mkdir -p "$ESP/EFI/BOOT"
cp "$EFI" "$ESP/EFI/BOOT/BOOTX64.EFI"
if [[ ! -f "$VARS" ]]; then
  cp "$OVMF_VARS_TEMPLATE" "$VARS"
fi

DISPLAY_BACKEND="${CALIX_DISPLAY:-gtk}"
exec qemu-system-x86_64 \
  -machine q35 \
  -cpu max \
  -m 1024 \
  -drive "if=pflash,format=raw,readonly=on,file=$OVMF_CODE" \
  -drive "if=pflash,format=raw,file=$VARS" \
  -drive "format=raw,file=fat:rw:$ESP" \
  -display "$DISPLAY_BACKEND" \
  -serial stdio \
  -monitor none
