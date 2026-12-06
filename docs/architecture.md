# Calix 0.5 architecture

## Boot path

UEFI loads `BOOTX64.EFI`, the boot entry discovers GOP and ACPI data, captures the final memory map, and transfers control to `calix_kernel_main`. The kernel validates the handoff, installs the x86-64 descriptor/interrupt structures, initializes memory and RAMFS, and parks in its cooperative idle loop.

The kernel creates no demonstration worker tasks during boot. Real service code must register actual work. The idle path uses `pause` between cooperative scheduler checks; preemptive scheduling and interrupt-driven wakeups remain future work.

## Console and graphics ownership

The minimal console renders antialiased text to the UEFI framebuffer. Its scrollback is fixed-size. `calix::console::set_visible(false)` allows an OS graphics service to claim the framebuffer; serial output remains active. If graphics startup fails, the service can restore the console.

Multitask is compiled separately into `build/modules/libmultitask.a` and is not linked into the generic kernel EFI image. The archive is link-time code, not a runtime-loadable module.

## Shared font contract

`calix::font::glyph()` returns a grayscale coverage bitmap plus bearings and advance. `ascent()`, `descent()`, and `line_height()` provide common layout metrics. The build generator rasterizes Segoe UI if explicitly found on the build host; otherwise the included antialiased Lato atlas is used.

## Memory and filesystems

The physical allocator manages eligible UEFI memory descriptors. The VFS currently mounts RAMFS at `/`. Persistent storage requires a block layer and a device driver and is not yet available.

## Limitations

Only x86-64 UEFI is implemented. The scheduler is cooperative, the kernel remains in ring 0, and no VM, process isolation, syscall interface, module loader, keyboard/pointer driver, APIC/SMP bring-up, or persistent filesystem exists yet.
