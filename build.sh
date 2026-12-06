#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"
BUILD="$ROOT/build"
OBJ="$BUILD/obj"
OUT="$BUILD/EFI/BOOT/BOOTX64.EFI"
MODULE_OUT="$BUILD/modules/libmultitask.a"
FONT_OUT="$BUILD/generated/font_atlas_generated.hpp"
CC="${CC:-clang}"
CXX="${CXX:-clang++}"
LD="${LD:-lld-link}"
AR="${AR:-llvm-ar}"

mkdir -p "$OBJ" "$(dirname "$OUT")" "$(dirname "$MODULE_OUT")" "$(dirname "$FONT_OUT")"

# Segoe UI is used when available on the build host. No proprietary font file
# is copied into the repository; the embedded Lato atlas is the redistributable fallback.
FONT_SOURCE="${CALIX_FONT_PATH:-}"
if [[ -z "$FONT_SOURCE" || ! -f "$FONT_SOURCE" ]]; then
  for candidate in /mnt/c/Windows/Fonts/segoeui.ttf /mnt/c/Windows/Fonts/SEGOEUI.TTF; do
    if [[ -f "$candidate" ]]; then FONT_SOURCE="$candidate"; break; fi
  done
fi
if [[ -n "$FONT_SOURCE" && -f "$FONT_SOURCE" ]] && python3 -c 'from PIL import ImageFont' >/dev/null 2>&1; then
  python3 "$ROOT/tools/generate_font.py" --font "$FONT_SOURCE" --output "$FONT_OUT" --size 18 --family "Segoe UI"
else
  cp "$ROOT/kernel/graphics/font_atlas_lato.hpp" "$FONT_OUT"
  if [[ -n "$FONT_SOURCE" && -f "$FONT_SOURCE" ]]; then
    echo "Pillow is missing; using the embedded Lato fallback. Install python3-pil to rasterize Segoe UI."
  else
    echo "Segoe UI not found; using the embedded antialiased Lato fallback."
  fi
fi

COMMON=(
  --target=x86_64-pc-windows-msvc
  -ffreestanding -fno-stack-protector -fno-builtin -mno-red-zone
  -fno-unwind-tables -fno-asynchronous-unwind-tables
  -DCALIX_ARCH_X86_64=1 -I"$ROOT/include" -I"$BUILD/generated"
  -O2 -Wall -Wextra
)
CXXFLAGS=("${COMMON[@]}" -std=c++20 -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit)

compile_c() { "$CC" "${COMMON[@]}" -c "$ROOT/$1" -o "$OBJ/$2"; }
compile_cxx() { "$CXX" "${CXXFLAGS[@]}" -c "$ROOT/$1" -o "$OBJ/$2"; }
compile_asm() { "$CC" --target=x86_64-pc-windows-msvc -mno-red-zone -c "$ROOT/$1" -o "$OBJ/$2"; }

compile_c boot/uefi/entry.c entry.obj
compile_c kernel/runtime.c runtime.obj
compile_cxx kernel/main.cpp main.obj
compile_cxx kernel/log.cpp log.obj
compile_cxx kernel/framebuffer.cpp framebuffer.obj
compile_cxx kernel/console.cpp console.obj
compile_cxx kernel/graphics/font.cpp font.obj
compile_cxx kernel/graphics/multitask.cpp multitask_module.obj
compile_cxx kernel/fs/vfs.cpp vfs.obj
compile_cxx kernel/memory/physical.cpp physical.obj
compile_cxx kernel/scheduler/scheduler.cpp scheduler.obj
compile_cxx kernel/drivers/serial.cpp serial.obj
compile_cxx kernel/drivers/registry.cpp registry.obj
compile_cxx kernel/arch/x86_64.cpp x86_64.obj
compile_asm arch/x86_64/gdt_idt.S gdt_idt.obj
compile_asm arch/x86_64/interrupts.S interrupts.obj
compile_asm arch/x86_64/context.S context.obj

# The kernel image intentionally does NOT link multitask_module.obj.
"$LD" \
  /subsystem:efi_application /entry:efi_main /machine:x64 /nodefaultlib \
  /dynamicbase /nxcompat /stack:0x100000,0x100000 "/out:$OUT" \
  "$OBJ/entry.obj" "$OBJ/runtime.obj" "$OBJ/main.obj" "$OBJ/log.obj" \
  "$OBJ/framebuffer.obj" "$OBJ/console.obj" "$OBJ/font.obj" "$OBJ/vfs.obj" \
  "$OBJ/physical.obj" "$OBJ/scheduler.obj" "$OBJ/serial.obj" "$OBJ/registry.obj" \
  "$OBJ/x86_64.obj" "$OBJ/gdt_idt.obj" "$OBJ/interrupts.obj" "$OBJ/context.obj"

"$AR" rcs "$MODULE_OUT" "$OBJ/multitask_module.obj"
printf '\nCalix 0.5.0-dev UEFI image created: %s\n' "$OUT"
printf 'Optional Multitask archive created: %s\n' "$MODULE_OUT"
printf 'UI font atlas: %s\n' "$(grep -m1 'kFamily' "$FONT_OUT" | sed 's/.*= //;s/;//')"
