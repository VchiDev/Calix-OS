#ifndef CALIX_MULTITASK_HPP
#define CALIX_MULTITASK_HPP

#include "calix/types.h"

namespace calix::multitask {
using Window = calix_u32;
static constexpr Window InvalidWindow = 0;
static constexpr calix_u32 MaxWindows = 4;
static constexpr calix_u32 MaxSurfaceWidth = 640;
static constexpr calix_u32 MaxSurfaceHeight = 400;

enum class EventType : calix_u8 {
    None = 0, KeyDown, KeyUp, PointerMove, PointerDown, PointerUp,
    WindowClose, WindowFocus
};

struct Event {
    EventType type;
    calix_u8 modifiers;
    calix_u16 code;
    calix_i32 x;
    calix_i32 y;
    Window window;
};

struct WindowInfo {
    Window handle;
    calix_i32 x;
    calix_i32 y;
    calix_u32 width;
    calix_u32 height;
    bool visible;
};

// Multitask is the distro-independent Calix graphics/windowing contract.
bool set_wallpaper_rgb565(const calix_u16* pixels, calix_u32 width, calix_u32 height);
bool set_desktop_branding(const char* desktop_name, const char* dock_labels,
                          calix_u32 accent_rgb);
// The initial implementation is kernel-resident until user mode and syscalls exist.
bool initialize();
Window create_window(const char* title, calix_i32 x, calix_i32 y,
                     calix_u32 width, calix_u32 height, calix_u32 background_rgb);
bool destroy_window(Window window);
bool set_window_visible(Window window, bool visible);
bool move_window(Window window, calix_i32 x, calix_i32 y);
bool fill_window(Window window, calix_u32 rgb);
bool fill_rect(Window window, calix_i32 x, calix_i32 y,
               calix_u32 width, calix_u32 height, calix_u32 rgb);
bool draw_text(Window window, calix_i32 x, calix_i32 y,
               const char* text, calix_u32 foreground_rgb);
bool present();
bool get_window_info(Window window, WindowInfo* info);

// Hardware input drivers post normalized events here. Applications and the
// future userspace compositor consume them through poll_event().
bool post_event(const Event* event);
bool poll_event(Event* event);
calix_u32 display_width();
calix_u32 display_height();
}

#endif
