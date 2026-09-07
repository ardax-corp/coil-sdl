// coil-sdl C ABI — SDL2 window + RGBA blit + thin Vulkan WSI. Not HostInvoke.
#pragma once

#include <stdint.h>

#define COIL_SDL_OK 0
#define COIL_SDL_ERR_INIT (-1)
#define COIL_SDL_ERR_WINDOW (-2)
#define COIL_SDL_ERR_RENDER (-3)
#define COIL_SDL_ERR_INVALID (-4)
#define COIL_SDL_ERR_PRESENT (-5)
#define COIL_SDL_ERR_VULKAN (-6)

#define COIL_SDL_EV_NONE 0
#define COIL_SDL_EV_QUIT 1
#define COIL_SDL_EV_KEY_DOWN 2
#define COIL_SDL_EV_KEY_UP 3
#define COIL_SDL_EV_MOUSE_MOVE 4
#define COIL_SDL_EV_MOUSE_DOWN 5
#define COIL_SDL_EV_MOUSE_UP 6
#define COIL_SDL_EV_OTHER 7

int64_t coil_sdl_init(void);
void coil_sdl_quit(void);
int64_t coil_sdl_setenv(const char *key, const char *val);
char *coil_sdl_video_driver(void);
char *coil_sdl_last_error(void);

int64_t coil_sdl_window_new(const char *title, int64_t w, int64_t h);
int64_t coil_sdl_window_new_vulkan(const char *title, int64_t w, int64_t h);
void coil_sdl_window_free(int64_t win);
int64_t coil_sdl_window_width(int64_t win);
int64_t coil_sdl_window_height(int64_t win);
int64_t coil_sdl_window_is_vulkan(int64_t win);
int64_t coil_sdl_set_vsync(int64_t win, int64_t enabled);
int64_t coil_sdl_set_title(int64_t win, const char *title);
int64_t coil_sdl_clear(int64_t win, int64_t r, int64_t g, int64_t b, int64_t a);
int64_t coil_sdl_present(int64_t win);
int64_t coil_sdl_present_rgba(int64_t win, const int64_t *pixels, int64_t n, int64_t w, int64_t h);
int64_t coil_sdl_present_rgba_u8(int64_t win, const uint8_t *pixels, int64_t n, int64_t w, int64_t h);
int64_t coil_sdl_rgba_begin(int64_t win, int64_t w, int64_t h);
int64_t coil_sdl_rgba_push(int64_t win, int64_t r, int64_t g, int64_t b, int64_t a);
int64_t coil_sdl_rgba_push_n(int64_t win, const int64_t *channels, int64_t n);
int64_t coil_sdl_rgba_finish(int64_t win);

int64_t coil_sdl_vulkan_ext_count(int64_t win);
char *coil_sdl_vulkan_ext_at(int64_t win, int64_t index);
int64_t coil_sdl_vulkan_create_surface(int64_t win, int64_t vk_instance);

int64_t coil_sdl_poll(int64_t win);
int64_t coil_sdl_event_code(void);
int64_t coil_sdl_event_x(void);
int64_t coil_sdl_event_y(void);
int64_t coil_sdl_event_button(void);

int64_t coil_sdl_ticks_ms(void);

#include "simd.h"
