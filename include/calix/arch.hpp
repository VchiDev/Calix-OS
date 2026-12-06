#ifndef CALIX_ARCH_HPP
#define CALIX_ARCH_HPP

namespace calix::arch {
void early_initialize();
[[noreturn]] void halt_forever();
}

#endif
