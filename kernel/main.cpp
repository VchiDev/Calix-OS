#include "calix/boot_info.h"
#include "calix/arch.hpp"
#include "calix/console.hpp"
#include "calix/framebuffer.hpp"
#include "calix/log.hpp"
#include "calix/memory.hpp"
#include "calix/scheduler.hpp"
#include "calix/serial.hpp"
#include "calix/vfs.hpp"

extern "C" [[noreturn]] void calix_kernel_main(CalixBootInfo* boot) {
    calix::serial::initialize();

    if (!boot || boot->magic != CALIX_BOOT_MAGIC ||
        boot->version != CALIX_BOOT_VERSION ||
        boot->structure_size < sizeof(CalixBootInfo)) {
        calix::log::line("[boot] invalid UEFI handoff; halted");
        for (;;) calix::arch::halt_forever();
    }

    calix::arch::early_initialize();

    if (calix::framebuffer::initialize(boot)) {
        calix::console::initialize();
        calix::log::line("[console] Calix minimal console online");
    } else {
        calix::log::line("[console] GOP framebuffer unavailable; serial only");
    }

    if (!calix::memory::initialize(boot)) {
        calix::log::line("[mm] physical memory initialization failed; halted");
        for (;;) calix::arch::halt_forever();
    }
    calix::log::line("[mm] physical page allocator ready");

    if (!calix::vfs::initialize()) {
        calix::log::line("[vfs] RAMFS initialization failed");
    } else {
        calix::log::line("[vfs] RAMFS mounted as root");
    }

    calix::scheduler::initialize();
    calix::log::line("[kernel] Calix core ready; graphics remain OS-optional");

    // No demonstration tasks are created during boot. Real services register
    // work when their driver or OS session is started. Keep the bootstrap CPU
    // in a small pause loop until the interrupt-driven scheduler is available.
    for (;;) {
        calix::scheduler::yield();
        __asm__ volatile ("pause");
    }
}
