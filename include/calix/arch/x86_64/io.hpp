#ifndef CALIX_X86_64_IO_HPP
#define CALIX_X86_64_IO_HPP

#include "calix/types.h"

namespace calix::arch::x86_64 {
static inline void out8(calix_u16 port, calix_u8 value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}
static inline calix_u8 in8(calix_u16 port) {
    calix_u8 value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}
static inline void disable_interrupts() {
    __asm__ volatile ("cli" ::: "memory");
}
static inline void halt() {
    for (;;) __asm__ volatile ("hlt");
}
}

#endif
