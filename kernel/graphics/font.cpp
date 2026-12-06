#include "calix/font.hpp"

#if __has_include(<font_atlas_generated.hpp>)
#include <font_atlas_generated.hpp>
#else
#include "font_atlas_lato.hpp"
#endif

namespace calix::font {
Glyph glyph(char character) {
    unsigned code = (unsigned char)character;
    if (code < 32U || code > 126U) code = (unsigned)'?';
    const generated::GlyphData& data = generated::kGlyphs[code - 32U];
    return {
        generated::kBitmap + data.offset,
        data.bearing_x,
        data.bearing_y,
        data.width,
        data.height,
        data.advance
    };
}

calix_u32 ascent() { return generated::kAscent; }
calix_u32 descent() { return generated::kDescent; }
calix_u32 line_height() { return generated::kLineHeight; }
const char* family_name() { return generated::kFamily; }
}
