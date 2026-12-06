-- Calix system policy shared by Calix and CLIX distributions.
-- Lua remains declarative until the kernel embeds a Lua VM.

return {
    system = {
        name = "Calix",
        release = "0.5.0-dev",
        hostname = "calix-node",
        distro_abi = "clix-1",
    },

    boot = {
        default_entry = "calix",
        timeout_seconds = 0,
        console = "antialiased-text",
        autoload_graphics = false,
        optional_graphics_module = "multitask",
        serial = { enabled = true, port = 0x3F8, baud = 115200 },
    },

    kernel = {
        scheduler = "cooperative-idle-ready",
        page_size = 4096,
        maximum_drivers = 64,
        enable_smp = true,
        enable_acpi = true,
        demo_tasks = false,
    },

    graphics = {
        default = "console",
        optional_system = "multitask",
        autoload = false,
        backend = "uefi-gop",
        compositor = "multitask-core",
        max_kernel_windows = 4,
        font_family = "Segoe UI",
        font_fallback = "Lato",
        antialias = true,
        input = { keyboard = "pending-driver", pointer = "pending-driver" },
    },

    filesystems = {
        root = "ramfs",
        mounts = { { path = "/", type = "ramfs", mode = "rw" } },
        planned_persistent_type = "calixfs",
    },

    services = {
        { name = "device-manager", phase = "early" },
        { name = "vfs", phase = "core" },
        { name = "init", phase = "userspace" },
    },
}
