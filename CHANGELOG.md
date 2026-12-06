# Calix changelog

## 0.5.0-dev

- Replaced the 5x7 bitmap font with a compact antialiased glyph atlas.
- Build prefers the host's Segoe UI font when available; embedded Lato atlas is the redistributable fallback.
- Added the shared font metrics/coverage API for the minimal console and Multitask.
- Updated the shared Multitask renderer to use antialiased text and distro-supplied wallpaper/branding.
- Added framebuffer RGB565 cover blitting and faster opaque rectangle/fill paths.
- Made kernel console output incremental and suppressible when a graphical session owns the framebuffer.
- Removed decorative/demo boot workers and shortened boot logging.
- Kernel remains a text-console boot by default; Multitask is still excluded from BOOTX64.EFI and built as an optional archive.
- Updated build scripts for WSL/Linux and Windows PowerShell.

## 0.4.0-dev

- Minimal monochrome kernel console and separate optional Multitask archive.
- Initial RAMFS/VFS and x86-64 UEFI boot target.
