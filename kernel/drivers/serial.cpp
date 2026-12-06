#include "calix/serial.hpp"
#include "calix/arch/x86_64/io.hpp"

namespace calix::serial {
static constexpr calix_u16 kCom1 = 0x3F8;

void initialize() {
    using calix::arch::x86_64::out8;
    out8(kCom1 + 1, 0x00);
    out8(kCom1 + 3, 0x80);
    out8(kCom1 + 0, 0x01); /* 115200 baud divisor: 1 */
    out8(kCom1 + 1, 0x00);
    out8(kCom1 + 3, 0x03); /* 8 data bits, no parity, one stop bit */
    out8(kCom1 + 2, 0xC7);
    out8(kCom1 + 4, 0x0B);
}

void write(const char* text) {
    using calix::arch::x86_64::in8;
    using calix::arch::x86_64::out8;
    if (!text) return;
    while (*text) {
        unsigned spins = 0;
        while ((in8(kCom1 + 5) & 0x20U) == 0 && spins++ < 100000U) { }
        if (spins < 100000U) out8(kCom1, (calix_u8)*text);
        ++text;
    }
}
}
