#ifndef CALIX_FONT_HPP
#define CALIX_FONT_HPP

#include "calix/types.h"

namespace calix::font {
struct Glyph {
    const calix_u8* coverage;
    calix_i16 bearing_x;
    calix_i16 bearing_y;
    calix_u8 width;
    calix_u8 height;
    calix_u8 advance;
};

// Anti-aliased glyph coverage. Coordinates are relative to a line baseline.
Glyph glyph(char character);
calix_u32 ascent();
calix_u32 descent();
calix_u32 line_height();
const char* family_name();
}

#endif
