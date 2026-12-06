#include "calix/multitask.hpp"
#include "calix/graphics/multitask.h"
#include "calix/font.hpp"
#include "calix/framebuffer.hpp"
#include "calix/log.hpp"

namespace calix::multitask {
namespace {
static constexpr calix_u32 TitleHeight = 30;
static constexpr calix_u32 Border = 2;
static constexpr calix_u32 EventCapacity = 64;
static constexpr calix_u32 PixelCapacity = MaxSurfaceWidth * MaxSurfaceHeight;

struct WindowState {
    bool used;
    bool visible;
    calix_u16 generation;
    calix_i32 x;
    calix_i32 y;
    calix_u32 width;
    calix_u32 height;
    calix_u32 background;
    char title[48];
    calix_u32 pixels[PixelCapacity];
};

static WindowState g_windows[MaxWindows];
static calix_u8 g_order[MaxWindows];
static calix_u32 g_order_count = 0;
static Event g_events[EventCapacity];
static volatile calix_u32 g_event_read = 0;
static volatile calix_u32 g_event_write = 0;
static bool g_initialized = false;
static calix_u32 g_screen_width = 0;
static calix_u32 g_screen_height = 0;
static Window g_focused = InvalidWindow;
static const calix_u16* g_wallpaper = nullptr;
static calix_u32 g_wallpaper_width = 0;
static calix_u32 g_wallpaper_height = 0;
static char g_desktop_name[48] = "CALIX / MULTITASK";
static char g_dock_labels[48] = "CALIX";
static calix_u32 g_accent_rgb = 0x2386C8U;

static void copy_label(char* destination, calix_u32 capacity, const char* source) {
    if (!destination || !capacity) return;
    calix_u32 i = 0;
    if (source) {
        while (source[i] && i + 1U < capacity) {
            destination[i] = source[i];
            ++i;
        }
    }
    destination[i] = 0;
}

static void draw_wallpaper() {
    if (!g_wallpaper || !g_wallpaper_width || !g_wallpaper_height) {
        framebuffer::fill(7, 16, 29);
        return;
    }
    framebuffer::blit_rgb565_cover(g_wallpaper, g_wallpaper_width, g_wallpaper_height);
}

static calix_u32 rgb(calix_u32 color) { return color & 0x00FFFFFFU; }
static calix_u32 make_handle(calix_u32 index) {
    return ((calix_u32)g_windows[index].generation << 8U) | (index + 1U);
}
static WindowState* lookup(Window handle) {
    if (!handle) return nullptr;
    calix_u32 low = handle & 0xFFU;
    if (!low || low > MaxWindows) return nullptr;
    WindowState* state = &g_windows[low - 1U];
    return state->used && make_handle(low - 1U) == handle ? state : nullptr;
}
static calix_u32 index_of(Window handle) { return (handle & 0xFFU) - 1U; }
static void pixel(WindowState& w, calix_i32 x, calix_i32 y, calix_u32 color) {
    if (x < 0 || y < 0 || (calix_u32)x >= w.width || (calix_u32)y >= w.height) return;
    w.pixels[(calix_u32)y * MaxSurfaceWidth + (calix_u32)x] = 0xFF000000U | rgb(color);
}
static void surface_text(WindowState& w, calix_i32 x, calix_i32 y,
                         const char* text, calix_u32 color) {
    if (!text) return;
    const calix_i32 origin = x;
    while (*text) {
        const char c = *text++;
        if (c == '\n') { x = origin; y += (calix_i32)font::line_height(); continue; }
        const font::Glyph glyph = font::glyph(c);
        const calix_i32 baseline = y + (calix_i32)font::ascent();
        for (calix_u32 row = 0; row < glyph.height; ++row) {
            for (calix_u32 col = 0; col < glyph.width; ++col) {
                const calix_u8 alpha = glyph.coverage[row * glyph.width + col];
                const calix_i32 px = x + glyph.bearing_x + (calix_i32)col;
                const calix_i32 py = baseline + glyph.bearing_y + (calix_i32)row;
                if (!alpha || px < 0 || py < 0 ||
                    (calix_u32)px >= w.width || (calix_u32)py >= w.height) continue;
                w.pixels[(calix_u32)py * MaxSurfaceWidth + (calix_u32)px] =
                    ((calix_u32)alpha << 24U) | rgb(color);
            }
        }
        x += glyph.advance;
        if (x >= (calix_i32)w.width - 12) { x = origin; y += (calix_i32)font::line_height(); }
    }
}

static void screen_text(calix_i32 x, calix_i32 y, const char* text, calix_u32 color) {
    if (!text) return;
    const calix_i32 origin = x;
    while (*text) {
        const char c = *text++;
        if (c == '\n') { x = origin; y += (calix_i32)font::line_height(); continue; }
        const font::Glyph glyph = font::glyph(c);
        const calix_i32 baseline = y + (calix_i32)font::ascent();
        for (calix_u32 row = 0; row < glyph.height; ++row) {
            for (calix_u32 col = 0; col < glyph.width; ++col) {
                const calix_u8 alpha = glyph.coverage[row * glyph.width + col];
                if (!alpha) continue;
                framebuffer::blend_pixel(x + glyph.bearing_x + (calix_i32)col,
                                          baseline + glyph.bearing_y + (calix_i32)row,
                                          color, alpha);
            }
        }
        x += glyph.advance;
        if (x + 12 >= (calix_i32)g_screen_width) {
            x = origin;
            y += (calix_i32)font::line_height();
        }
    }
}

static bool inside_window_round(calix_i32 x, calix_i32 y,
                                calix_i32 width, calix_i32 height,
                                calix_i32 radius) {
    if (x < 0 || y < 0 || x >= width || y >= height) return false;
    calix_i32 cx = x < radius ? radius : (x >= width - radius ? width - radius - 1 : x);
    calix_i32 cy = y < radius ? radius : (y >= height - radius ? height - radius - 1 : y);
    if (cx == x || cy == y) return true;
    const calix_i64 dx = (calix_i64)x - cx;
    const calix_i64 dy = (calix_i64)y - cy;
    return dx * dx + dy * dy <= (calix_i64)radius * radius;
}

static void render_window(WindowState& w) {
    const calix_i32 outer_x = w.x;
    const calix_i32 outer_y = w.y;
    const calix_i32 outer_w = (calix_i32)w.width + (calix_i32)Border * 2;
    const calix_i32 outer_h = (calix_i32)w.height + (calix_i32)TitleHeight + (calix_i32)Border * 2;
    const calix_u32 radius = 15U;
    const bool focused = (&w == lookup(g_focused));

    // Soft shadow, translucent color-tinted glass, and a subtle border preserve
    // the desktop hue underneath each window instead of painting an opaque slab.
    framebuffer::blend_rounded_rect(outer_x + 5, outer_y + 8, outer_w, outer_h,
                                    radius + 2U, 0x00040AU, 105U);
    framebuffer::blend_rounded_rect(outer_x, outer_y, outer_w, outer_h,
                                    radius, 0xA9C7E8U, 74U);
    framebuffer::blend_rounded_rect(outer_x + 1, outer_y + 1, outer_w - 2, outer_h - 2,
                                    radius - 1U, w.background, 164U);

    const calix_u32 title_color = focused ? g_accent_rgb : 0x3B5877U;
    framebuffer::blend_rounded_rect(outer_x + (calix_i32)Border,
                                    outer_y + (calix_i32)Border,
                                    (calix_i32)w.width, (calix_i32)TitleHeight + 8,
                                    11U, title_color, focused ? 220U : 190U);
    framebuffer::blend_rect(outer_x + 12, outer_y + 4,
                            (calix_i32)w.width - 24, 1, 0xD9F1FFU, 44U);

    screen_text(outer_x + 14, outer_y + 6, w.title, 0xF4F8FFU);
    framebuffer::fill_rounded_rect(outer_x + (calix_i32)w.width - 23,
                                   outer_y + 10, 11, 11, 5U, 0xE66B83U);

    const calix_i32 content_x = outer_x + (calix_i32)Border;
    const calix_i32 content_y = outer_y + (calix_i32)TitleHeight + (calix_i32)Border;
    const calix_i32 content_radius = 10;
    for (calix_u32 y = 0; y < w.height; ++y) {
        for (calix_u32 x = 0; x < w.width; ++x) {
            if (!inside_window_round((calix_i32)x, (calix_i32)y,
                                     (calix_i32)w.width, (calix_i32)w.height,
                                     content_radius)) continue;
            const calix_u32 color = w.pixels[y * MaxSurfaceWidth + x];
            const calix_u8 alpha = (calix_u8)(color >> 24U);
            if (!alpha) continue; // untouched surface pixels show the glass panel beneath
            framebuffer::blend_pixel(content_x + (calix_i32)x,
                                     content_y + (calix_i32)y,
                                     color & 0x00FFFFFFU, alpha);
        }
    }
}
static bool valid_size(calix_u32 width, calix_u32 height) {
    return width >= 80U && height >= 48U &&
           width <= MaxSurfaceWidth && height <= MaxSurfaceHeight;
}
}

bool set_wallpaper_rgb565(const calix_u16* pixels, calix_u32 width, calix_u32 height) {
    if (g_initialized || !pixels || !width || !height ||
        (calix_u64)width * height > 4ULL * 1024ULL * 1024ULL) return false;
    g_wallpaper = pixels;
    g_wallpaper_width = width;
    g_wallpaper_height = height;
    return true;
}

bool set_desktop_branding(const char* desktop_name, const char* dock_labels,
                          calix_u32 accent_rgb) {
    if (g_initialized || !desktop_name || !*desktop_name) return false;
    copy_label(g_desktop_name, sizeof(g_desktop_name), desktop_name);
    copy_label(g_dock_labels, sizeof(g_dock_labels), dock_labels ? dock_labels : "");
    g_accent_rgb = rgb(accent_rgb);
    return true;
}

bool initialize() {
    if (!framebuffer::available()) return false;
    g_screen_width = framebuffer::width();
    g_screen_height = framebuffer::height();
    if (g_screen_width < 320U || g_screen_height < 240U) return false;
    for (calix_u32 i = 0; i < MaxWindows; ++i) {
        g_windows[i].used = false;
        g_windows[i].visible = false;
        g_windows[i].generation = 1;
    }
    g_order_count = 0;
    g_event_read = 0;
    g_event_write = 0;
    g_focused = InvalidWindow;
    g_initialized = true;

    // The distro selected Multitask and supplied its own desktop theme.
    // Defer the first full-screen paint until the OS has created all windows.
    log::line("[multitask] graphics/windowing core initialized");
    log::write("[multitask] UI font: ");
    log::line(font::family_name());
    return true;
}

Window create_window(const char* title, calix_i32 x, calix_i32 y,
                     calix_u32 width, calix_u32 height, calix_u32 background_rgb) {
    if (!g_initialized || !valid_size(width, height)) return InvalidWindow;
    for (calix_u32 i = 0; i < MaxWindows; ++i) {
        WindowState& w = g_windows[i];
        if (w.used) continue;
        w.used = true;
        w.visible = true;
        w.x = x < 0 ? 0 : x;
        w.y = y < 44 ? 44 : y;
        w.width = width;
        w.height = height;
        w.background = rgb(background_rgb);
        for (calix_u32 c = 0; c < 47; ++c) {
            w.title[c] = title ? title[c] : 0;
            if (!title || !title[c]) break;
        }
        w.title[47] = 0;
        for (calix_u32 py = 0; py < height; ++py)
            for (calix_u32 px = 0; px < width; ++px)
                w.pixels[py * MaxSurfaceWidth + px] = 0U;
        g_order[g_order_count++] = (calix_u8)i;
        Window handle = make_handle(i);
        g_focused = handle;
        return handle;
    }
    return InvalidWindow;
}

bool destroy_window(Window handle) {
    WindowState* w = lookup(handle);
    if (!w) return false;
    calix_u32 index = index_of(handle);
    for (calix_u32 i = 0; i < g_order_count; ++i) {
        if (g_order[i] != index) continue;
        for (calix_u32 j = i + 1; j < g_order_count; ++j) g_order[j - 1] = g_order[j];
        --g_order_count;
        break;
    }
    w->used = false;
    w->visible = false;
    ++w->generation;
    if (!w->generation) w->generation = 1;
    g_focused = InvalidWindow;
    return present();
}

bool set_window_visible(Window handle, bool visible) {
    WindowState* w = lookup(handle);
    if (!w) return false;
    w->visible = visible;
    return present();
}

bool move_window(Window handle, calix_i32 x, calix_i32 y) {
    WindowState* w = lookup(handle);
    if (!w) return false;
    w->x = x < 0 ? 0 : x;
    w->y = y < 44 ? 44 : y;
    return present();
}

bool fill_window(Window handle, calix_u32 color) {
    WindowState* w = lookup(handle);
    if (!w) return false;
    w->background = rgb(color);
    for (calix_u32 y = 0; y < w->height; ++y)
        for (calix_u32 x = 0; x < w->width; ++x)
            w->pixels[y * MaxSurfaceWidth + x] = 0xFF000000U | w->background;
    return true;
}

bool fill_rect(Window handle, calix_i32 x, calix_i32 y,
               calix_u32 width, calix_u32 height, calix_u32 color) {
    if (!handle) {
        if (!g_initialized) return false;
        framebuffer::fill_rect(x, y, (calix_i32)width, (calix_i32)height, color);
        return true;
    }
    WindowState* w = lookup(handle);
    if (!w) return false;
    for (calix_u32 py = 0; py < height; ++py)
        for (calix_u32 px = 0; px < width; ++px)
            pixel(*w, x + (calix_i32)px, y + (calix_i32)py, color);
    return true;
}

bool draw_text(Window handle, calix_i32 x, calix_i32 y,
               const char* text, calix_u32 foreground_rgb) {
    WindowState* w = lookup(handle);
    if (!w) return false;
    surface_text(*w, x, y, text, rgb(foreground_rgb));
    return true;
}

bool present() {
    if (!g_initialized) return false;
    draw_wallpaper();

    // Minimal translucent desktop chrome; all identity and labels are distro-owned.
    framebuffer::blend_rounded_rect(12, 10, (calix_i32)g_screen_width - 24, 38,
                                    14U, 0x15364DU, 112U);
    screen_text(28, 10, g_desktop_name, 0xF5FBFFU);

    const calix_i32 dock_width = g_screen_width > 420U ? 396 : (calix_i32)g_screen_width - 32;
    const calix_i32 dock_x = ((calix_i32)g_screen_width - dock_width) / 2;
    const calix_i32 dock_y = (calix_i32)g_screen_height - 54;
    framebuffer::blend_rounded_rect(dock_x, dock_y, dock_width, 40,
                                    18U, 0x12364BU, 150U);
    screen_text(dock_x + 18, dock_y + 7, g_dock_labels, 0xF4FAFFU);

    for (calix_u32 i = 0; i < g_order_count; ++i) {
        WindowState& w = g_windows[g_order[i]];
        if (w.used && w.visible) render_window(w);
    }
    return true;
}

bool get_window_info(Window handle, WindowInfo* info) {
    WindowState* w = lookup(handle);
    if (!w || !info) return false;
    info->handle = handle; info->x = w->x; info->y = w->y;
    info->width = w->width; info->height = w->height; info->visible = w->visible;
    return true;
}

bool post_event(const Event* event) {
    if (!event || !g_initialized) return false;
    calix_u32 next = (g_event_write + 1U) % EventCapacity;
    if (next == g_event_read) return false;
    g_events[g_event_write] = *event;
    g_event_write = next;
    return true;
}

bool poll_event(Event* event) {
    if (!event || g_event_read == g_event_write) return false;
    *event = g_events[g_event_read];
    g_event_read = (g_event_read + 1U) % EventCapacity;
    return true;
}

calix_u32 display_width() { return g_screen_width; }
calix_u32 display_height() { return g_screen_height; }
}


extern "C" calix_i32 calix_multitask_set_wallpaper_rgb565(
    const uint16_t* pixels, uint32_t width, uint32_t height) {
    return calix::multitask::set_wallpaper_rgb565(
        (const calix_u16*)pixels, (calix_u32)width, (calix_u32)height) ? 0 : -1;
}
extern "C" calix_i32 calix_multitask_set_desktop_branding(
    const char* desktop_name, const char* dock_labels, uint32_t accent_rgb) {
    return calix::multitask::set_desktop_branding(
        desktop_name, dock_labels, (calix_u32)accent_rgb) ? 0 : -1;
}
extern "C" calix_u32 calix_multitask_abi_version(void) {
    return CALIX_MULTITASK_ABI_VERSION;
}
extern "C" calix_i32 calix_multitask_initialize(void) {
    return calix::multitask::initialize() ? 0 : -1;
}
extern "C" calix_mtk_window_t calix_multitask_window_create(
    const char* title, calix_i32 x, calix_i32 y, calix_u32 width, calix_u32 height, calix_u32 background_rgb) {
    return calix::multitask::create_window(title, x, y, width, height, background_rgb);
}
extern "C" calix_i32 calix_multitask_window_destroy(calix_mtk_window_t window) {
    return calix::multitask::destroy_window(window) ? 0 : -1;
}
extern "C" calix_i32 calix_multitask_window_show(calix_mtk_window_t window, calix_u8 visible) {
    return calix::multitask::set_window_visible(window, visible != 0) ? 0 : -1;
}
extern "C" calix_i32 calix_multitask_window_move(calix_mtk_window_t window, calix_i32 x, calix_i32 y) {
    return calix::multitask::move_window(window, x, y) ? 0 : -1;
}
extern "C" calix_i32 calix_multitask_window_fill(calix_mtk_window_t window, calix_u32 color) {
    return calix::multitask::fill_window(window, color) ? 0 : -1;
}
extern "C" calix_i32 calix_multitask_window_fill_rect(
    calix_mtk_window_t window, calix_i32 x, calix_i32 y,
    calix_u32 width, calix_u32 height, calix_u32 color) {
    return calix::multitask::fill_rect(window, x, y, width, height, color) ? 0 : -1;
}
extern "C" calix_i32 calix_multitask_window_draw_text(
    calix_mtk_window_t window, calix_i32 x, calix_i32 y, const char* text, calix_u32 color) {
    return calix::multitask::draw_text(window, x, y, text, color) ? 0 : -1;
}
extern "C" calix_i32 calix_multitask_present(void) {
    return calix::multitask::present() ? 0 : -1;
}
extern "C" calix_i32 calix_multitask_event_post(const calix_mtk_event_t* event) {
    if (!event) return -1;
    calix::multitask::Event converted{};
    converted.type = (calix::multitask::EventType)event->type;
    converted.modifiers = event->modifiers;
    converted.code = event->code;
    converted.x = event->x;
    converted.y = event->y;
    converted.window = event->window;
    return calix::multitask::post_event(&converted) ? 0 : -1;
}
extern "C" calix_i32 calix_multitask_event_poll(calix_mtk_event_t* event) {
    if (!event) return -1;
    calix::multitask::Event converted{};
    if (!calix::multitask::poll_event(&converted)) return 0;
    event->type = (calix_mtk_event_type_t)converted.type;
    event->modifiers = converted.modifiers;
    event->code = converted.code;
    event->x = converted.x;
    event->y = converted.y;
    event->window = converted.window;
    return 1;
}
extern "C" calix_i32 calix_multitask_window_get_info(
    calix_mtk_window_t window, calix_mtk_window_info_t* info) {
    if (!info) return -1;
    calix::multitask::WindowInfo converted{};
    if (!calix::multitask::get_window_info(window, &converted)) return -1;
    info->handle = converted.handle;
    info->x = converted.x;
    info->y = converted.y;
    info->width = converted.width;
    info->height = converted.height;
    info->visible = converted.visible ? 1 : 0;
    return 0;
}
extern "C" calix_u32 calix_multitask_display_width(void) {
    return calix::multitask::display_width();
}
extern "C" calix_u32 calix_multitask_display_height(void) {
    return calix::multitask::display_height();
}
