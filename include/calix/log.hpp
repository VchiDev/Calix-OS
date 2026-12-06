#ifndef CALIX_LOG_HPP
#define CALIX_LOG_HPP

#include "calix/types.h"

namespace calix::log {
void write(const char* text);
void line(const char* text);
void hex(const char* label, calix_u64 value);
void decimal(const char* label, calix_u64 value);
}

#endif
