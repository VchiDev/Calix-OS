-- Declarative service policy. The Lua VM is not embedded in this kernel build.
local core_services = {
    { name = "device-manager", phase = "early" },
    { name = "vfs", phase = "core" },
    { name = "init", phase = "userspace" },
}

local optional_services = {
    multitask = {
        name = "multitaskd",
        module = "multitask",
        enabled_by_default = false,
        start_on_request = "graphical-session",
        restart = "on-failure",
    },
}

return {
    name = "calix-init",
    core_services = core_services,
    optional_services = optional_services,
    console = "antialiased-text",
    graphics_default = "console",
}
