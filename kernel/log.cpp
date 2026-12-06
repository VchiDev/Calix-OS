#include "calix/log.hpp"
#include "calix/serial.hpp"
#include "calix/console.hpp"

namespace calix::log {
void write(const char* text) { serial::write(text); }
void line(const char* text) {
    serial::write(text);
    serial::write("\r\n");
    console::write_line(text);
}
void hex(const char* label, calix_u64 value) {
    static const char digits[] = "0123456789ABCDEF";
    char buffer[19];
    buffer[0] = '0'; buffer[1] = 'x';
    for (unsigned i = 0; i < 16; ++i)
        buffer[2 + i] = digits[(value >> ((15U - i) * 4U)) & 0xFULL];
    buffer[18] = 0;
    if (label) serial::write(label);
    serial::write(buffer);
    serial::write("\r\n");
}
void decimal(const char* label, calix_u64 value) {
    char buffer[21];
    unsigned at = sizeof(buffer);
    buffer[--at] = 0;
    do {
        buffer[--at] = (char)('0' + (value % 10U));
        value /= 10U;
    } while (value && at);
    if (label) serial::write(label);
    serial::write(&buffer[at]);
    serial::write("\r\n");
}
}
