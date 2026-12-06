#include "calix/framebuffer.hpp"
#include "calix/log.hpp"

namespace calix::framebuffer {
static volatile calix_u8* g_pixels = nullptr;
static calix_u32 g_width = 0;
static calix_u32 g_height = 0;
static calix_u32 g_pitch = 0;
static calix_u32 g_format = 0;
static calix_u32 g_red_mask = 0;
static calix_u32 g_green_mask = 0;
static calix_u32 g_blue_mask = 0;
static calix_u32 g_reserved_mask = 0;

static unsigned mask_shift(calix_u32 mask) {
    if (!mask) return 0;
    unsigned shift = 0;
    while ((mask & 1U) == 0U) { mask >>= 1U; ++shift; }
    return shift;
}
static calix_u32 channel_bits(calix_u8 channel, calix_u32 mask) {
    if (!mask) return 0;
    unsigned shift = mask_shift(mask);
    calix_u32 maximum = mask >> shift;
    return ((((calix_u32)channel * maximum + 127U) / 255U) << shift) & mask;
}
bool initialize(const CalixBootInfo* boot) {
    if (!boot || !boot->framebuffer_base || !boot->framebuffer_width ||
        !boot->framebuffer_height || boot->pixels_per_scanline < boot->framebuffer_width)
        return false;
    if (boot->pixel_format == 3U) return false;
    const calix_u64 required_bytes =
        (calix_u64)boot->pixels_per_scanline * boot->framebuffer_height * 4U;
    if (required_bytes > boot->framebuffer_size) return false;
    g_pixels = (volatile calix_u8*)(uintptr_t)boot->framebuffer_base;
    g_width = boot->framebuffer_width; g_height = boot->framebuffer_height;
    g_pitch = boot->pixels_per_scanline; g_format = boot->pixel_format;
    g_red_mask = boot->red_mask; g_green_mask = boot->green_mask;
    g_blue_mask = boot->blue_mask; g_reserved_mask = boot->reserved_mask;
    log::line("[gfx] UEFI GOP framebuffer online");
    log::decimal("[gfx] width: ", g_width);
    log::decimal("[gfx] height: ", g_height);
    return true;
}
bool available() { return g_pixels != nullptr; }
calix_u32 width() { return g_width; }
calix_u32 height() { return g_height; }
void put_pixel(calix_i32 x, calix_i32 y, calix_u32 color) {
    if (!g_pixels || x < 0 || y < 0 || (calix_u32)x >= g_width || (calix_u32)y >= g_height) return;
    calix_u8 r = (calix_u8)(color >> 16U);
    calix_u8 g = (calix_u8)(color >> 8U);
    calix_u8 b = (calix_u8)color;
    volatile calix_u8* destination = g_pixels + (((calix_u64)(calix_u32)y * g_pitch + (calix_u32)x) * 4U);
    if (g_format == 0U) {
        destination[0] = r; destination[1] = g; destination[2] = b; destination[3] = 0;
    } else if (g_format == 1U) {
        destination[0] = b; destination[1] = g; destination[2] = r; destination[3] = 0;
    } else {
        calix_u32 packed = channel_bits(r, g_red_mask) | channel_bits(g, g_green_mask) |
                           channel_bits(b, g_blue_mask) | g_reserved_mask;
        *(volatile calix_u32*)destination = packed;
    }
}
void blit_rgb565_cover(const calix_u16* pixels, calix_u32 source_width, calix_u32 source_height) {
    if (!g_pixels || !pixels || !source_width || !source_height ||
        !g_width || !g_height || g_width > 8192U) return;

    // Compute horizontal sampling once. The old renderer performed two integer
    // divisions for every destination pixel and repeated the wallpaper blit for
    // each window created during desktop startup.
    static calix_u32 x_map[8192];
    const calix_u64 lhs = (calix_u64)g_width * source_height;
    const calix_u64 rhs = (calix_u64)g_height * source_width;
    calix_u32 scaled_width = g_width;
    calix_u32 scaled_height = g_height;
    calix_u32 crop_left = 0;
    calix_u32 crop_top = 0;
    if (lhs >= rhs) {
        scaled_height = (calix_u32)(((calix_u64)source_height * g_width) / source_width);
        if (scaled_height > g_height) crop_top = (scaled_height - g_height) / 2U;
    } else {
        scaled_width = (calix_u32)(((calix_u64)source_width * g_height) / source_height);
        if (scaled_width > g_width) crop_left = (scaled_width - g_width) / 2U;
    }
    if (!scaled_width || !scaled_height) return;
    for (calix_u32 x = 0; x < g_width; ++x) {
        const calix_u32 sample_x = lhs >= rhs
            ? (calix_u32)(((calix_u64)x * source_width) / g_width)
            : (calix_u32)(((calix_u64)(x + crop_left) * source_width) / scaled_width);
        x_map[x] = sample_x < source_width ? sample_x : source_width - 1U;
    }

    for (calix_u32 y = 0; y < g_height; ++y) {
        const calix_u32 sample_y = lhs >= rhs
            ? (calix_u32)(((calix_u64)(y + crop_top) * source_height) / scaled_height)
            : (calix_u32)(((calix_u64)y * source_height) / g_height);
        const calix_u32 safe_y = sample_y < source_height ? sample_y : source_height - 1U;
        const calix_u16* source = pixels + (calix_u64)safe_y * source_width;
        volatile calix_u8* destination = g_pixels + (calix_u64)y * g_pitch * 4U;

        if (g_format == 0U || g_format == 1U) {
            for (calix_u32 x = 0; x < g_width; ++x) {
                const calix_u16 p = source[x_map[x]];
                const calix_u8 r5 = (calix_u8)((p >> 11U) & 0x1FU);
                const calix_u8 g6 = (calix_u8)((p >> 5U) & 0x3FU);
                const calix_u8 b5 = (calix_u8)(p & 0x1FU);
                const calix_u8 r = (calix_u8)((r5 << 3U) | (r5 >> 2U));
                const calix_u8 g = (calix_u8)((g6 << 2U) | (g6 >> 4U));
                const calix_u8 b = (calix_u8)((b5 << 3U) | (b5 >> 2U));
                volatile calix_u8* out = destination + (calix_u64)x * 4U;
                if (g_format == 0U) {
                    out[0] = r; out[1] = g; out[2] = b; out[3] = 0;
                } else {
                    out[0] = b; out[1] = g; out[2] = r; out[3] = 0;
                }
            }
        } else {
            for (calix_u32 x = 0; x < g_width; ++x) {
                const calix_u16 p = source[x_map[x]];
                const calix_u8 r5 = (calix_u8)((p >> 11U) & 0x1FU);
                const calix_u8 g6 = (calix_u8)((p >> 5U) & 0x3FU);
                const calix_u8 b5 = (calix_u8)(p & 0x1FU);
                const calix_u8 r = (calix_u8)((r5 << 3U) | (r5 >> 2U));
                const calix_u8 g = (calix_u8)((g6 << 2U) | (g6 >> 4U));
                const calix_u8 b = (calix_u8)((b5 << 3U) | (b5 >> 2U));
                const calix_u32 packed = channel_bits(r, g_red_mask) |
                    channel_bits(g, g_green_mask) | channel_bits(b, g_blue_mask) | g_reserved_mask;
                *(volatile calix_u32*)(destination + (calix_u64)x * 4U) = packed;
            }
        }
    }
}

void fill_rect(calix_i32 x, calix_i32 y, calix_i32 width, calix_i32 height, calix_u32 color) {
    if (!g_pixels || width <= 0 || height <= 0) return;

    const calix_i64 left64 = x < 0 ? 0 : (calix_i64)x;
    const calix_i64 top64 = y < 0 ? 0 : (calix_i64)y;
    calix_i64 right64 = (calix_i64)x + width;
    calix_i64 bottom64 = (calix_i64)y + height;
    if (right64 > g_width) right64 = g_width;
    if (bottom64 > g_height) bottom64 = g_height;
    if (right64 <= left64 || bottom64 <= top64) return;

    const calix_u32 left = (calix_u32)left64;
    const calix_u32 right = (calix_u32)right64;
    const calix_u8 red = (calix_u8)(color >> 16U);
    const calix_u8 green = (calix_u8)(color >> 8U);
    const calix_u8 blue = (calix_u8)color;

    for (calix_u32 py = (calix_u32)top64; py < (calix_u32)bottom64; ++py) {
        volatile calix_u8* row = g_pixels + (calix_u64)py * g_pitch * 4U;
        if (g_format == 0U || g_format == 1U) {
            for (calix_u32 px = left; px < right; ++px) {
                volatile calix_u8* out = row + (calix_u64)px * 4U;
                if (g_format == 0U) {
                    out[0] = red; out[1] = green; out[2] = blue; out[3] = 0;
                } else {
                    out[0] = blue; out[1] = green; out[2] = red; out[3] = 0;
                }
            }
        } else {
            const calix_u32 packed = channel_bits(red, g_red_mask) |
                channel_bits(green, g_green_mask) | channel_bits(blue, g_blue_mask) | g_reserved_mask;
            volatile calix_u32* out = (volatile calix_u32*)row;
            for (calix_u32 px = left; px < right; ++px) out[px] = packed;
        }
    }
}
static calix_u8 unpack_channel(calix_u32 packed, calix_u32 mask) {
    if (!mask) return 0;
    const unsigned shift = mask_shift(mask);
    const calix_u32 maximum = mask >> shift;
    const calix_u32 value = (packed & mask) >> shift;
    return (calix_u8)((value * 255U + maximum / 2U) / maximum);
}

static calix_u32 get_pixel(calix_i32 x, calix_i32 y) {
    if (!g_pixels || x < 0 || y < 0 || (calix_u32)x >= g_width || (calix_u32)y >= g_height)
        return 0;
    volatile calix_u8* source = g_pixels + (((calix_u64)(calix_u32)y * g_pitch + (calix_u32)x) * 4U);
    calix_u8 r, g, b;
    if (g_format == 0U) {
        r = source[0]; g = source[1]; b = source[2];
    } else if (g_format == 1U) {
        b = source[0]; g = source[1]; r = source[2];
    } else {
        const calix_u32 packed = *(volatile calix_u32*)source;
        r = unpack_channel(packed, g_red_mask);
        g = unpack_channel(packed, g_green_mask);
        b = unpack_channel(packed, g_blue_mask);
    }
    return ((calix_u32)r << 16U) | ((calix_u32)g << 8U) | b;
}

static bool inside_rounded(calix_i32 px, calix_i32 py,
                           calix_i32 width, calix_i32 height, calix_i32 radius) {
    if (px < 0 || py < 0 || px >= width || py >= height) return false;
    if (radius <= 0) return true;
    const calix_i32 r = radius;
    calix_i32 cx = px < r ? r : (px >= width - r ? width - r - 1 : px);
    calix_i32 cy = py < r ? r : (py >= height - r ? height - r - 1 : py);
    if (cx == px || cy == py) return true;
    const calix_i64 dx = (calix_i64)px - cx;
    const calix_i64 dy = (calix_i64)py - cy;
    return dx * dx + dy * dy <= (calix_i64)r * r;
}

void fill_rounded_rect(calix_i32 x, calix_i32 y, calix_i32 width,
                       calix_i32 height, calix_u32 radius, calix_u32 color) {
    if (!g_pixels || width <= 0 || height <= 0) return;
    calix_i32 r = (calix_i32)radius;
    const calix_i32 max_radius = (width < height ? width : height) / 2;
    if (r > max_radius) r = max_radius;
    calix_i32 left = x < 0 ? 0 : x;
    calix_i32 top = y < 0 ? 0 : y;
    calix_i32 right = x + width;
    calix_i32 bottom = y + height;
    if (right > (calix_i32)g_width) right = (calix_i32)g_width;
    if (bottom > (calix_i32)g_height) bottom = (calix_i32)g_height;
    for (calix_i32 py = top; py < bottom; ++py)
        for (calix_i32 px = left; px < right; ++px)
            if (inside_rounded(px - x, py - y, width, height, r)) put_pixel(px, py, color);
}

void blend_pixel(calix_i32 x, calix_i32 y, calix_u32 color, calix_u8 alpha) {
    if (!alpha) return;
    color &= 0x00FFFFFFU;
    if (alpha == 255U) { put_pixel(x, y, color); return; }
    const calix_u32 destination = get_pixel(x, y);
    const calix_u32 inverse = 255U - alpha;
    const calix_u32 sr = (color >> 16U) & 0xFFU;
    const calix_u32 sg = (color >> 8U) & 0xFFU;
    const calix_u32 sb = color & 0xFFU;
    const calix_u32 dr = (destination >> 16U) & 0xFFU;
    const calix_u32 dg = (destination >> 8U) & 0xFFU;
    const calix_u32 db = destination & 0xFFU;
    const calix_u32 r = (sr * alpha + dr * inverse + 127U) / 255U;
    const calix_u32 g = (sg * alpha + dg * inverse + 127U) / 255U;
    const calix_u32 b = (sb * alpha + db * inverse + 127U) / 255U;
    put_pixel(x, y, (r << 16U) | (g << 8U) | b);
}

void blend_rect(calix_i32 x, calix_i32 y, calix_i32 width, calix_i32 height,
                calix_u32 color, calix_u8 alpha) {
    if (!g_pixels || width <= 0 || height <= 0 || !alpha) return;
    if (alpha == 255U) { fill_rect(x, y, width, height, color); return; }
    calix_i32 left = x < 0 ? 0 : x;
    calix_i32 top = y < 0 ? 0 : y;
    calix_i32 right = x + width;
    calix_i32 bottom = y + height;
    if (right > (calix_i32)g_width) right = (calix_i32)g_width;
    if (bottom > (calix_i32)g_height) bottom = (calix_i32)g_height;
    for (calix_i32 py = top; py < bottom; ++py)
        for (calix_i32 px = left; px < right; ++px) blend_pixel(px, py, color, alpha);
}

void blend_rounded_rect(calix_i32 x, calix_i32 y, calix_i32 width,
                        calix_i32 height, calix_u32 radius,
                        calix_u32 color, calix_u8 alpha) {
    if (!g_pixels || width <= 0 || height <= 0 || !alpha) return;
    calix_i32 r = (calix_i32)radius;
    const calix_i32 max_radius = (width < height ? width : height) / 2;
    if (r > max_radius) r = max_radius;
    calix_i32 left = x < 0 ? 0 : x;
    calix_i32 top = y < 0 ? 0 : y;
    calix_i32 right = x + width;
    calix_i32 bottom = y + height;
    if (right > (calix_i32)g_width) right = (calix_i32)g_width;
    if (bottom > (calix_i32)g_height) bottom = (calix_i32)g_height;
    for (calix_i32 py = top; py < bottom; ++py)
        for (calix_i32 px = left; px < right; ++px)
            if (inside_rounded(px - x, py - y, width, height, r))
                blend_pixel(px, py, color, alpha);
}

void fill(calix_u8 red, calix_u8 green, calix_u8 blue) {
    if (!g_pixels) return;
    if (g_format == 0U || g_format == 1U) {
        for (calix_u32 y = 0; y < g_height; ++y) {
            volatile calix_u8* row = g_pixels + (calix_u64)y * g_pitch * 4U;
            for (calix_u32 x = 0; x < g_width; ++x) {
                volatile calix_u8* out = row + (calix_u64)x * 4U;
                if (g_format == 0U) {
                    out[0] = red; out[1] = green; out[2] = blue; out[3] = 0;
                } else {
                    out[0] = blue; out[1] = green; out[2] = red; out[3] = 0;
                }
            }
        }
        return;
    }
    const calix_u32 packed = channel_bits(red, g_red_mask) |
        channel_bits(green, g_green_mask) | channel_bits(blue, g_blue_mask) | g_reserved_mask;
    for (calix_u32 y = 0; y < g_height; ++y) {
        volatile calix_u32* row = (volatile calix_u32*)(g_pixels + (calix_u64)y * g_pitch * 4U);
        for (calix_u32 x = 0; x < g_width; ++x) row[x] = packed;
    }
}
}
