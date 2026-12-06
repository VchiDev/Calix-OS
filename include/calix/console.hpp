#ifndef CALIX_CONSOLE_HPP
#define CALIX_CONSOLE_HPP

namespace calix::console {
void initialize();
bool available();
void write_line(const char* text);
// A graphics session may claim the framebuffer while serial diagnostics remain active.
void set_visible(bool visible);
}

#endif
