#ifndef CALIX_GRAPHICS_MULTITASK_H
#define CALIX_GRAPHICS_MULTITASK_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CALIX_MULTITASK_ABI_VERSION 1U
#define CALIX_MULTITASK_MAX_WINDOWS 4U

typedef uint32_t calix_mtk_window_t;
typedef uint8_t calix_mtk_event_type_t;

enum {
    CALIX_MTK_EVENT_NONE = 0,
    CALIX_MTK_EVENT_KEY_DOWN = 1,
    CALIX_MTK_EVENT_KEY_UP = 2,
    CALIX_MTK_EVENT_POINTER_MOVE = 3,
    CALIX_MTK_EVENT_POINTER_DOWN = 4,
    CALIX_MTK_EVENT_POINTER_UP = 5,
    CALIX_MTK_EVENT_WINDOW_CLOSE = 6,
    CALIX_MTK_EVENT_WINDOW_FOCUS = 7
};

typedef struct calix_mtk_event {
    calix_mtk_event_type_t type;
    uint8_t modifiers;
    uint16_t code;
    int32_t x;
    int32_t y;
    calix_mtk_window_t window;
} calix_mtk_event_t;

typedef struct calix_mtk_window_info {
    calix_mtk_window_t handle;
    int32_t x;
    int32_t y;
    uint32_t width;
    uint32_t height;
    uint8_t visible;
} calix_mtk_window_info_t;

/* Stable C-facing Multitask contract shared by Calix and CLIX distributions.
 * In this bootstrap generation the calls are kernel-side; future applications
 * use the same ABI through a validated Multitask syscall interface. */
uint32_t calix_multitask_abi_version(void);
/* OS-selected desktop theme. Set before initialize(). Wallpaper pixels are RGB565. */
int32_t calix_multitask_set_wallpaper_rgb565(const uint16_t* pixels,
                                             uint32_t width, uint32_t height);
int32_t calix_multitask_set_desktop_branding(const char* desktop_name,
                                             const char* dock_labels,
                                             uint32_t accent_rgb);
/* Called by an OS graphics service after it has explicitly selected Multitask. */
int32_t calix_multitask_initialize(void);
calix_mtk_window_t calix_multitask_window_create(const char* title, int32_t x, int32_t y,
                                                uint32_t width, uint32_t height, uint32_t background_rgb);
int32_t calix_multitask_window_destroy(calix_mtk_window_t window);
int32_t calix_multitask_window_show(calix_mtk_window_t window, uint8_t visible);
int32_t calix_multitask_window_move(calix_mtk_window_t window, int32_t x, int32_t y);
int32_t calix_multitask_window_fill(calix_mtk_window_t window, uint32_t rgb);
int32_t calix_multitask_window_fill_rect(calix_mtk_window_t window, int32_t x, int32_t y,
                                         uint32_t width, uint32_t height, uint32_t rgb);
int32_t calix_multitask_window_draw_text(calix_mtk_window_t window, int32_t x, int32_t y,
                                         const char* text, uint32_t foreground_rgb);
int32_t calix_multitask_present(void);
int32_t calix_multitask_event_post(const calix_mtk_event_t* event);
int32_t calix_multitask_event_poll(calix_mtk_event_t* event);
int32_t calix_multitask_window_get_info(calix_mtk_window_t window, calix_mtk_window_info_t* info);
uint32_t calix_multitask_display_width(void);
uint32_t calix_multitask_display_height(void);

#ifdef __cplusplus
}
#endif

#endif
