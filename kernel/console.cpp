#include "calix/console.hpp"
#include "calix/framebuffer.hpp"
#include "calix/font.hpp"
#include "calix/types.h"

namespace calix::console {
namespace {
static constexpr calix_u32 MaxLines = 16;
static constexpr calix_u32 MaxColumns = 96;
static constexpr calix_i32 MarginX = 10;
static constexpr calix_i32 MarginY = 10;
static constexpr calix_u32 TextColor = 0xD5DEE8U;
static char g_lines[MaxLines][MaxColumns];
static calix_u32 g_count = 0;
static bool g_ready = false;
static bool g_visible = true;

static calix_u32 visible_rows() {
    if (!framebuffer::available() || framebuffer::height() <= (calix_u32)MarginY * 2U)
        return 0;
    const calix_u32 rows = (framebuffer::height() - (calix_u32)MarginY * 2U) / font::line_height();
    return rows < MaxLines ? rows : MaxLines;
}

static void draw_text(calix_i32 x, calix_i32 y, const char* text) {
    if (!text) return;
    const calix_i32 baseline = y + (calix_i32)font::ascent();
    while (*text) {
        const font::Glyph glyph = font::glyph(*text++);
        for (calix_u32 row = 0; row < glyph.height; ++row) {
            for (calix_u32 col = 0; col < glyph.width; ++col) {
                const calix_u8 alpha = glyph.coverage[row * glyph.width + col];
                if (alpha) framebuffer::blend_pixel(x + glyph.bearing_x + (calix_i32)col,
                    baseline + glyph.bearing_y + (calix_i32)row, TextColor, alpha);
            }
        }
        x += glyph.advance;
        if (x >= (calix_i32)framebuffer::width() - 12) break;
    }
}

static void render() {
    if (!g_ready || !g_visible || !framebuffer::available()) return;
    framebuffer::fill(0, 0, 0);
    const calix_u32 rows = visible_rows();
    const calix_u32 start = g_count > rows ? g_count - rows : 0U;
    calix_i32 y = MarginY;
    for (calix_u32 i = start; i < g_count; ++i) {
        draw_text(MarginX, y, g_lines[i]);
        y += (calix_i32)font::line_height();
    }
}
}

void initialize() {
    if (!framebuffer::available()) return;
    for (calix_u32 i = 0; i < MaxLines; ++i) g_lines[i][0] = 0;
    g_count = 0;
    g_visible = true;
    g_ready = true;
    render();
}

bool available() { return g_ready; }

void set_visible(bool visible) {
    if (!g_ready || g_visible == visible) return;
    g_visible = visible;
    if (g_visible) render();
}

void write_line(const char* text) {
    if (!g_ready || !text) return;
    bool must_redraw = false;
    if (g_count == MaxLines) {
        for (calix_u32 i = 1; i < MaxLines; ++i)
            for (calix_u32 c = 0; c < MaxColumns; ++c)
                g_lines[i - 1][c] = g_lines[i][c];
        --g_count;
        must_redraw = true;
    }

    char* out = g_lines[g_count];
    calix_u32 i = 0;
    while (text[i] && i + 1U < MaxColumns) {
        out[i] = text[i];
        ++i;
    }
    out[i] = 0;
    const calix_u32 inserted = g_count++;

    if (!g_visible) return;
    if (!must_redraw && inserted < visible_rows()) {
        draw_text(MarginX, MarginY + (calix_i32)(inserted * font::line_height()), out);
    } else {
        render();
    }
}
}
