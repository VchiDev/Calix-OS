#ifndef CALIX_FRAMEBUFFER_HPP
#define CALIX_FRAMEBUFFER_HPP

#include "calix/boot_info.h"

namespace calix::framebuffer {
bool initialize(const CalixBootInfo* boot);
bool available();
calix_u32 width();
calix_u32 height();
void fill(calix_u8 red, calix_u8 green, calix_u8 blue);
// High-throughput, aspect-preserving RGB565 wallpaper blit.
void blit_rgb565_cover(const calix_u16* pixels, calix_u32 source_width, calix_u32 source_height);
void put_pixel(calix_i32 x, calix_i32 y, calix_u32 rgb);
void fill_rect(calix_i32 x, calix_i32 y, calix_i32 width, calix_i32 height, calix_u32 rgb);
void fill_rounded_rect(calix_i32 x, calix_i32 y, calix_i32 width, calix_i32 height,
                       calix_u32 radius, calix_u32 rgb);
void blend_pixel(calix_i32 x, calix_i32 y, calix_u32 rgb, calix_u8 alpha);
void blend_rect(calix_i32 x, calix_i32 y, calix_i32 width, calix_i32 height,
                calix_u32 rgb, calix_u8 alpha);
void blend_rounded_rect(calix_i32 x, calix_i32 y, calix_i32 width, calix_i32 height,
                        calix_u32 radius, calix_u32 rgb, calix_u8 alpha);
}

#endif
