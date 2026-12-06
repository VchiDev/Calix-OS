# Calix Kernel 0.5.0-dev

Calix is a modular x86-64 UEFI kernel prototype with a FreeBSD-inspired architecture. Calix and CLIX distributions share its kernel-facing interfaces. Multitask is an optional graphics/windowing subsystem; the generic kernel does not load it automatically.

## What's new in 0.5.0-dev

- **Antialiased typography:** the compact glyph atlas replaces the 5x7 bitmap font. Builds prefer Segoe UI from the build host when accessible. The repository contains a Lato-derived antialiased atlas as a redistributable fallback; it does not redistribute Microsoft's Segoe UI font file.
- **Shared rendering API:** both the minimal framebuffer console and Multitask use the same font metrics and grayscale coverage glyphs.
- **Framebuffer improvements:** added RGB565 cover blitting, row-oriented opaque rectangle fills, opaque-alpha fast path, and precomputed horizontal wallpaper sampling.
- **Faster kernel startup path:** removed demonstration worker tasks, shortened log output, and avoided unnecessary full-screen text-console repaints while appending lines.
- **Display ownership:** a distro graphics service can hide the kernel text console while Multitask owns the framebuffer; serial logging remains available.
- **Optional graphics:** `BOOTX64.EFI` still excludes Multitask. `build/modules/libmultitask.a` contains the optional graphics implementation.

## Current kernel capability

- x86-64 UEFI entry, GOP discovery, ACPI RSDP capture, and UEFI memory-map handoff.
- GDT/IDT setup and exception stubs.
- COM1 serial logging and a minimal antialiased framebuffer console.
- Physical page-range allocator over UEFI memory descriptors.
- Cooperative round-robin scheduler and x86-64 context switching.
- RAMFS/VFS with path lookup, directories, file operations, and metadata.
- Multitask C ABI: windows, surfaces, compositor, text rendering, desktop wallpaper and branding, and normalized event queue.

## Build

Requirements: Clang/Clang++, `lld-link`, `llvm-ar`, Bash or PowerShell. For Segoe UI rasterization, install Python Pillow and build where the Segoe UI font file is legally available.

On Ubuntu/WSL2:

```bash
sudo apt update
sudo apt install -y clang lld llvm python3-pil qemu-system-x86 ovmf
./build.sh
./run-qemu.sh
```

Build output:

```text
build/EFI/BOOT/BOOTX64.EFI       # generic Calix kernel, no Multitask code
build/modules/libmultitask.a    # optional link-time graphics archive
```

On Windows PowerShell, run `./build.ps1` from this directory after installing the LLVM toolchain.

## Important limitations

This is a kernel prototype, not a production OS. Only x86-64 UEFI is implemented. Scheduling is cooperative; there is no virtual-memory subsystem, user mode, syscall boundary, runtime module loader, interrupt-driven preemption, keyboard/pointer hardware driver, block-device layer, or persistent disk filesystem yet. The Lua files are declarative policy; Lua is not embedded in the kernel.

`libmultitask.a` is a link-time archive, not a dynamically loadable runtime module. A distribution must link it with the shared Calix framebuffer/font services and call its service startup hook.
