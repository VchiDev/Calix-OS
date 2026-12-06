# Multitask graphics subsystem

Multitask is the shared graphics/windowing system intended for Calix and CLIX distributions. It is optional: the generic Calix kernel does not load it during boot.

The C-facing ABI is in `include/calix/graphics/multitask.h`. The current prototype provides bounded window creation/destruction, visibility/position control, drawing surfaces, antialiased text, rounded translucent glass composition, distro-owned desktop wallpaper/branding, and a normalized keyboard/pointer event queue.

The font engine shares the Calix antialiased glyph API. Segoe UI is selected at build time only when a legal local font file is available; otherwise the embedded Lato atlas is used.

The archive is not a runtime module. A distribution links `libmultitask.a` with its kernel services and invokes Multitask only from its own graphics/session service. A future userspace compositor and validated syscall boundary will replace the current kernel-resident bootstrap implementation.
