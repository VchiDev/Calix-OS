// OS-owned graphics service entry point.
// This file is deliberately not linked into the Calix kernel bootstrap.
// A Calix/CLIX distro builds it into its session service and invokes the start
// function only after the user or distro policy requests a graphical session.
#include "calix/graphics/multitask.h"

extern "C" int calix_graphics_session_start(void) {
    if (calix_multitask_abi_version() != CALIX_MULTITASK_ABI_VERSION)
        return -1;
    return calix_multitask_initialize();
}
