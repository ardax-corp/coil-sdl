#define SDL_MAIN_HANDLED
#include "sdl.h"

#include <SDL.h>
#include <SDL_vulkan.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COIL_SDL_ERR_BUF 512

typedef struct {
    SDL_Window *win;
    SDL_Renderer *ren;
    SDL_Texture *tex;
    int tex_w;
    int tex_h;
    uint8_t *stage;
    size_t stage_cap;
    size_t stage_len;
    int w;
    int h;
    int vsync;
    int vulkan;
    unsigned int vk_ext_count;
    char **vk_exts;
} CoilSdlWindow;

static char g_err[COIL_SDL_ERR_BUF];
static int g_inited;
static int64_t g_ev_code;
static int64_t g_ev_x;
static int64_t g_ev_y;
static int64_t g_ev_button;

static void set_err(const char *msg) {
    if (!msg) {
        g_err[0] = '\0';
        return;
    }
    strncpy(g_err, msg, COIL_SDL_ERR_BUF - 1);
    g_err[COIL_SDL_ERR_BUF - 1] = '\0';
}

static void set_err_sdl(const char *prefix) {
    const char *sdl = SDL_GetError();
    if (prefix && sdl && sdl[0]) {
        snprintf(g_err, COIL_SDL_ERR_BUF, "%s: %s", prefix, sdl);
    } else if (sdl && sdl[0]) {
        set_err(sdl);
    } else if (prefix) {
        set_err(prefix);
    } else {
        set_err("sdl error");
    }
}

#define COIL_SDL_MAX_DIM 16384

static int clamp_u8(int64_t v) {
    if (v < 0) {
        return 0;
    }
    if (v > 255) {
        return 255;
    }
    return (int)v;
}

static int rgba_need(int64_t w, int64_t h, size_t *need) {
    if (w <= 0 || h <= 0 || w > COIL_SDL_MAX_DIM || h > COIL_SDL_MAX_DIM) {
        return 0;
    }
    if ((size_t)h != 0 && (size_t)w > (SIZE_MAX / 4u) / (size_t)h) {
        return 0;
    }
    *need = (size_t)w * (size_t)h * 4u;
    return 1;
}

static CoilSdlWindow *as_win(int64_t handle) {
    if (handle == 0) {
        set_err("invalid window");
        return NULL;
    }
    return (CoilSdlWindow *)(uintptr_t)handle;
}

static void free_vk_exts(CoilSdlWindow *w) {
    if (!w || !w->vk_exts) {
        return;
    }
    for (unsigned int i = 0; i < w->vk_ext_count; i++) {
        free(w->vk_exts[i]);
    }
    free(w->vk_exts);
    w->vk_exts = NULL;
    w->vk_ext_count = 0;
}

static int cache_vk_exts(CoilSdlWindow *w) {
    if (w->vk_exts) {
        return COIL_SDL_OK;
    }
    unsigned int count = 0;
    if (!SDL_Vulkan_GetInstanceExtensions(w->win, &count, NULL)) {
        set_err_sdl("Vulkan_GetInstanceExtensions");
        return COIL_SDL_ERR_VULKAN;
    }
    const char **names = NULL;
    if (count > 0) {
        names = (const char **)calloc(count, sizeof(char *));
        if (!names) {
            set_err("oom");
            return COIL_SDL_ERR_VULKAN;
        }
    }
    if (!SDL_Vulkan_GetInstanceExtensions(w->win, &count, names)) {
        set_err_sdl("Vulkan_GetInstanceExtensions");
        free(names);
        return COIL_SDL_ERR_VULKAN;
    }
    w->vk_exts = (char **)calloc(count ? count : 1, sizeof(char *));
    if (!w->vk_exts) {
        set_err("oom");
        free(names);
        return COIL_SDL_ERR_VULKAN;
    }
    for (unsigned int i = 0; i < count; i++) {
        const char *src = names[i] ? names[i] : "";
        size_t n = strlen(src);
        w->vk_exts[i] = (char *)malloc(n + 1);
        if (!w->vk_exts[i]) {
            w->vk_ext_count = i;
            free_vk_exts(w);
            free(names);
            set_err("oom");
            return COIL_SDL_ERR_VULKAN;
        }
        memcpy(w->vk_exts[i], src, n + 1);
    }
    w->vk_ext_count = count;
    free(names);
    return COIL_SDL_OK;
}

static void maybe_dummy(void) {
    if (getenv("SDL_VIDEODRIVER") && getenv("SDL_VIDEODRIVER")[0]) {
        return;
    }
    const char *ci = getenv("CI");
    if (ci && ci[0] && strcmp(ci, "0") != 0 && strcmp(ci, "false") != 0) {
        SDL_setenv("SDL_VIDEODRIVER", "dummy", 0);
        return;
    }
#if !defined(_WIN32) && !defined(__APPLE__)
    if (!getenv("DISPLAY") && !getenv("WAYLAND_DISPLAY")) {
        SDL_setenv("SDL_VIDEODRIVER", "dummy", 0);
    }
#endif
}

static int ensure_texture(CoilSdlWindow *w, int tw, int th) {
    if (!w->ren) {
        set_err("vulkan window has no renderer");
        return COIL_SDL_ERR_RENDER;
    }
    if (tw <= 0 || th <= 0) {
        set_err("invalid texture size");
        return COIL_SDL_ERR_INVALID;
    }
    if (w->tex && w->tex_w == tw && w->tex_h == th) {
        return COIL_SDL_OK;
    }
    if (w->tex) {
        SDL_DestroyTexture(w->tex);
        w->tex = NULL;
    }
    w->tex = SDL_CreateTexture(
        w->ren,
        SDL_PIXELFORMAT_RGBA32,
        SDL_TEXTUREACCESS_STREAMING,
        tw,
        th
    );
    if (!w->tex) {
        set_err_sdl("CreateTexture");
        return COIL_SDL_ERR_PRESENT;
    }
    w->tex_w = tw;
    w->tex_h = th;
    return COIL_SDL_OK;
}

static int blit_rgba(CoilSdlWindow *w, const uint8_t *pixels, int tw, int th) {
    int rc = ensure_texture(w, tw, th);
    if (rc != COIL_SDL_OK) {
        return rc;
    }
    if (SDL_UpdateTexture(w->tex, NULL, pixels, tw * 4) != 0) {
        set_err_sdl("UpdateTexture");
        return COIL_SDL_ERR_PRESENT;
    }
    if (SDL_RenderCopy(w->ren, w->tex, NULL, NULL) != 0) {
        set_err_sdl("RenderCopy");
        return COIL_SDL_ERR_PRESENT;
    }
    SDL_RenderPresent(w->ren);
    return COIL_SDL_OK;
}

int64_t coil_sdl_init(void) {
    if (g_inited) {
        return COIL_SDL_OK;
    }
    maybe_dummy();
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        set_err_sdl("SDL_Init");
        return COIL_SDL_ERR_INIT;
    }
    g_inited = 1;
    set_err("");
    return COIL_SDL_OK;
}

void coil_sdl_quit(void) {
    if (!g_inited) {
        return;
    }
    SDL_Quit();
    g_inited = 0;
    set_err("");
}

int64_t coil_sdl_setenv(const char *key, const char *val) {
    if (!key || !key[0] || !val) {
        set_err("invalid setenv");
        return COIL_SDL_ERR_INVALID;
    }
    if (SDL_setenv(key, val, 1) != 0) {
        set_err("setenv failed");
        return COIL_SDL_ERR_INVALID;
    }
    return COIL_SDL_OK;
}

char *coil_sdl_video_driver(void) {
    const char *name = SDL_GetCurrentVideoDriver();
    if (!name) {
        name = getenv("SDL_VIDEODRIVER");
    }
    if (!name) {
        name = "";
    }
    char *out = (char *)malloc(strlen(name) + 1);
    if (!out) {
        return NULL;
    }
    memcpy(out, name, strlen(name) + 1);
    return out;
}

char *coil_sdl_last_error(void) {
    char *out = (char *)malloc(strlen(g_err) + 1);
    if (!out) {
        return NULL;
    }
    memcpy(out, g_err, strlen(g_err) + 1);
    return out;
}

static int64_t window_new_common(const char *title, int64_t w, int64_t h, uint32_t flags, int vulkan) {
    if (!g_inited) {
        int64_t rc = coil_sdl_init();
        if (rc != COIL_SDL_OK) {
            return 0;
        }
    }
    if (w <= 0 || h <= 0 || w > 16384 || h > 16384) {
        set_err("invalid window size");
        return 0;
    }
    const char *t = title ? title : "coil-sdl";
    CoilSdlWindow *win = (CoilSdlWindow *)calloc(1, sizeof(CoilSdlWindow));
    if (!win) {
        set_err("oom");
        return 0;
    }
    win->w = (int)w;
    win->h = (int)h;
    win->vsync = 1;
    win->vulkan = vulkan ? 1 : 0;
    win->win = SDL_CreateWindow(
        t,
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        win->w,
        win->h,
        flags
    );
    if (!win->win) {
        set_err_sdl("CreateWindow");
        free(win);
        return 0;
    }
    if (!vulkan) {
        uint32_t rflags = SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC;
        win->ren = SDL_CreateRenderer(win->win, -1, rflags);
        if (!win->ren) {
            win->ren = SDL_CreateRenderer(win->win, -1, SDL_RENDERER_SOFTWARE);
        }
        if (!win->ren) {
            set_err_sdl("CreateRenderer");
            SDL_DestroyWindow(win->win);
            free(win);
            return 0;
        }
    }
    set_err("");
    return (int64_t)(uintptr_t)win;
}

int64_t coil_sdl_window_new(const char *title, int64_t w, int64_t h) {
    return window_new_common(title, w, h, SDL_WINDOW_SHOWN, 0);
}

int64_t coil_sdl_window_new_vulkan(const char *title, int64_t w, int64_t h) {
    return window_new_common(title, w, h, SDL_WINDOW_VULKAN | SDL_WINDOW_SHOWN, 1);
}

void coil_sdl_window_free(int64_t handle) {
    CoilSdlWindow *w = as_win(handle);
    if (!w) {
        return;
    }
    free_vk_exts(w);
    if (w->tex) {
        SDL_DestroyTexture(w->tex);
    }
    if (w->ren) {
        SDL_DestroyRenderer(w->ren);
    }
    if (w->win) {
        SDL_DestroyWindow(w->win);
    }
    free(w->stage);
    free(w);
}

static void window_size(CoilSdlWindow *w, int *out_w, int *out_h) {
    if (w->win) {
        SDL_GetWindowSize(w->win, out_w, out_h);
        return;
    }
    *out_w = w->w;
    *out_h = w->h;
}

int64_t coil_sdl_window_width(int64_t handle) {
    CoilSdlWindow *w = as_win(handle);
    if (!w) {
        return COIL_SDL_ERR_INVALID;
    }
    int wpx = 0;
    int hpx = 0;
    window_size(w, &wpx, &hpx);
    return wpx;
}

int64_t coil_sdl_window_height(int64_t handle) {
    CoilSdlWindow *w = as_win(handle);
    if (!w) {
        return COIL_SDL_ERR_INVALID;
    }
    int wpx = 0;
    int hpx = 0;
    window_size(w, &wpx, &hpx);
    return hpx;
}

int64_t coil_sdl_window_is_vulkan(int64_t handle) {
    CoilSdlWindow *w = as_win(handle);
    if (!w) {
        return COIL_SDL_ERR_INVALID;
    }
    return w->vulkan ? 1 : 0;
}

int64_t coil_sdl_set_title(int64_t handle, const char *title) {
    CoilSdlWindow *w = as_win(handle);
    if (!w) {
        return COIL_SDL_ERR_INVALID;
    }
    SDL_SetWindowTitle(w->win, title ? title : "");
    set_err("");
    return COIL_SDL_OK;
}

int64_t coil_sdl_set_vsync(int64_t handle, int64_t enabled) {
    CoilSdlWindow *w = as_win(handle);
    if (!w) {
        return COIL_SDL_ERR_INVALID;
    }
    w->vsync = enabled ? 1 : 0;
    if (!w->ren) {
        set_err("");
        return COIL_SDL_OK;
    }
#if SDL_VERSION_ATLEAST(2, 0, 18)
    if (SDL_RenderSetVSync(w->ren, w->vsync) != 0) {
        set_err_sdl("RenderSetVSync");
        return COIL_SDL_ERR_RENDER;
    }
#else
    if (SDL_GL_SetSwapInterval(w->vsync) != 0) {
        set_err("");
    }
#endif
    return COIL_SDL_OK;
}

int64_t coil_sdl_clear(int64_t handle, int64_t r, int64_t g, int64_t b, int64_t a) {
    CoilSdlWindow *w = as_win(handle);
    if (!w) {
        return COIL_SDL_ERR_INVALID;
    }
    if (!w->ren) {
        set_err("vulkan window has no renderer");
        return COIL_SDL_ERR_RENDER;
    }
    if (SDL_SetRenderDrawColor(w->ren, (Uint8)clamp_u8(r), (Uint8)clamp_u8(g), (Uint8)clamp_u8(b), (Uint8)clamp_u8(a)) != 0) {
        set_err_sdl("SetRenderDrawColor");
        return COIL_SDL_ERR_RENDER;
    }
    if (SDL_RenderClear(w->ren) != 0) {
        set_err_sdl("RenderClear");
        return COIL_SDL_ERR_RENDER;
    }
    return COIL_SDL_OK;
}

int64_t coil_sdl_present(int64_t handle) {
    CoilSdlWindow *w = as_win(handle);
    if (!w) {
        return COIL_SDL_ERR_INVALID;
    }
    if (!w->ren) {
        set_err("vulkan window has no renderer");
        return COIL_SDL_ERR_RENDER;
    }
    SDL_RenderPresent(w->ren);
    return COIL_SDL_OK;
}

int64_t coil_sdl_present_rgba_u8(int64_t handle, const uint8_t *pixels, int64_t n, int64_t w, int64_t h) {
    CoilSdlWindow *win = as_win(handle);
    size_t need = 0;
    if (!win) {
        return COIL_SDL_ERR_INVALID;
    }
    if (!win->ren) {
        set_err("vulkan window has no renderer");
        return COIL_SDL_ERR_RENDER;
    }
    if (!pixels || !rgba_need(w, h, &need) || n < (int64_t)need) {
        set_err("invalid rgba buffer");
        return COIL_SDL_ERR_INVALID;
    }
    return blit_rgba(win, pixels, (int)w, (int)h);
}

int64_t coil_sdl_present_rgba(int64_t handle, const int64_t *pixels, int64_t n, int64_t w, int64_t h) {
    size_t need = 0;
    if (!pixels || !rgba_need(w, h, &need) || n < (int64_t)need) {
        set_err("invalid rgba buffer");
        return COIL_SDL_ERR_INVALID;
    }
    int64_t rc = coil_sdl_rgba_begin(handle, w, h);
    if (rc != COIL_SDL_OK) {
        return rc;
    }
    rc = coil_sdl_rgba_push_n(handle, pixels, (int64_t)need);
    if (rc != COIL_SDL_OK) {
        return rc;
    }
    return coil_sdl_rgba_finish(handle);
}

int64_t coil_sdl_rgba_begin(int64_t handle, int64_t w, int64_t h) {
    CoilSdlWindow *win = as_win(handle);
    if (!win) {
        return COIL_SDL_ERR_INVALID;
    }
    size_t need = 0;
    if (!rgba_need(w, h, &need)) {
        set_err("invalid rgba size");
        return COIL_SDL_ERR_INVALID;
    }
    if (win->stage_cap < need) {
        uint8_t *next = (uint8_t *)realloc(win->stage, need);
        if (!next) {
            set_err("oom");
            return COIL_SDL_ERR_PRESENT;
        }
        win->stage = next;
        win->stage_cap = need;
    }
    win->stage_len = 0;
    win->tex_w = (int)w;
    win->tex_h = (int)h;
    return COIL_SDL_OK;
}

int64_t coil_sdl_rgba_push(int64_t handle, int64_t r, int64_t g, int64_t b, int64_t a) {
    CoilSdlWindow *win = as_win(handle);
    if (!win || !win->stage) {
        set_err("rgba not begun");
        return COIL_SDL_ERR_INVALID;
    }
    if (win->stage_len + 4 > (size_t)win->tex_w * (size_t)win->tex_h * 4u) {
        set_err("rgba overflow");
        return COIL_SDL_ERR_INVALID;
    }
    win->stage[win->stage_len++] = (uint8_t)clamp_u8(r);
    win->stage[win->stage_len++] = (uint8_t)clamp_u8(g);
    win->stage[win->stage_len++] = (uint8_t)clamp_u8(b);
    win->stage[win->stage_len++] = (uint8_t)clamp_u8(a);
    return COIL_SDL_OK;
}

int64_t coil_sdl_rgba_push_n(int64_t handle, const int64_t *channels, int64_t n) {
    CoilSdlWindow *win = as_win(handle);
    if (!win || !win->stage) {
        set_err("rgba not begun");
        return COIL_SDL_ERR_INVALID;
    }
    if (!channels || n < 0) {
        set_err("invalid rgba buffer");
        return COIL_SDL_ERR_INVALID;
    }
    if (win->stage_len + (size_t)n > (size_t)win->tex_w * (size_t)win->tex_h * 4u) {
        set_err("rgba overflow");
        return COIL_SDL_ERR_INVALID;
    }
    for (int64_t i = 0; i < n; i++) {
        win->stage[win->stage_len++] = (uint8_t)clamp_u8(channels[i]);
    }
    return COIL_SDL_OK;
}

int64_t coil_sdl_rgba_finish(int64_t handle) {
    CoilSdlWindow *win = as_win(handle);
    if (!win || !win->stage) {
        set_err("rgba not begun");
        return COIL_SDL_ERR_INVALID;
    }
    size_t need = (size_t)win->tex_w * (size_t)win->tex_h * 4u;
    if (win->stage_len < need) {
        set_err("rgba incomplete");
        return COIL_SDL_ERR_INVALID;
    }
    return blit_rgba(win, win->stage, win->tex_w, win->tex_h);
}

int64_t coil_sdl_vulkan_ext_count(int64_t handle) {
    CoilSdlWindow *w = as_win(handle);
    if (!w) {
        return COIL_SDL_ERR_INVALID;
    }
    if (!w->vulkan) {
        set_err("window is not vulkan");
        return COIL_SDL_ERR_VULKAN;
    }
    int rc = cache_vk_exts(w);
    if (rc != COIL_SDL_OK) {
        return rc;
    }
    return (int64_t)w->vk_ext_count;
}

char *coil_sdl_vulkan_ext_at(int64_t handle, int64_t index) {
    CoilSdlWindow *w = as_win(handle);
    if (!w || !w->vulkan) {
        set_err(w ? "window is not vulkan" : "invalid window");
        return NULL;
    }
    if (cache_vk_exts(w) != COIL_SDL_OK) {
        return NULL;
    }
    if (index < 0 || (unsigned int)index >= w->vk_ext_count) {
        set_err("vulkan ext index");
        return NULL;
    }
    const char *src = w->vk_exts[index];
    char *out = (char *)malloc(strlen(src) + 1);
    if (!out) {
        return NULL;
    }
    memcpy(out, src, strlen(src) + 1);
    return out;
}

int64_t coil_sdl_vulkan_create_surface(int64_t handle, int64_t vk_instance) {
    CoilSdlWindow *w = as_win(handle);
    if (!w) {
        return 0;
    }
    if (!w->vulkan) {
        set_err("window is not vulkan");
        return 0;
    }
    if (vk_instance == 0) {
        set_err("invalid vk instance");
        return 0;
    }
    VkSurfaceKHR surface = (VkSurfaceKHR)0;
    if (!SDL_Vulkan_CreateSurface(w->win, (VkInstance)(uintptr_t)(uint64_t)vk_instance, &surface)) {
        set_err_sdl("Vulkan_CreateSurface");
        return 0;
    }
    set_err("");
    return (int64_t)(uint64_t)surface;
}

int64_t coil_sdl_poll(int64_t handle) {
    CoilSdlWindow *w = as_win(handle);
    if (!w) {
        return COIL_SDL_ERR_INVALID;
    }
    g_ev_code = 0;
    g_ev_x = 0;
    g_ev_y = 0;
    g_ev_button = 0;
    SDL_Event ev;
    if (!SDL_PollEvent(&ev)) {
        return COIL_SDL_EV_NONE;
    }
    switch (ev.type) {
    case SDL_QUIT:
        return COIL_SDL_EV_QUIT;
    case SDL_KEYDOWN:
        g_ev_code = ev.key.keysym.scancode;
        return COIL_SDL_EV_KEY_DOWN;
    case SDL_KEYUP:
        g_ev_code = ev.key.keysym.scancode;
        return COIL_SDL_EV_KEY_UP;
    case SDL_MOUSEMOTION:
        g_ev_x = ev.motion.x;
        g_ev_y = ev.motion.y;
        return COIL_SDL_EV_MOUSE_MOVE;
    case SDL_MOUSEBUTTONDOWN:
        g_ev_x = ev.button.x;
        g_ev_y = ev.button.y;
        g_ev_button = ev.button.button;
        return COIL_SDL_EV_MOUSE_DOWN;
    case SDL_MOUSEBUTTONUP:
        g_ev_x = ev.button.x;
        g_ev_y = ev.button.y;
        g_ev_button = ev.button.button;
        return COIL_SDL_EV_MOUSE_UP;
    default:
        return COIL_SDL_EV_OTHER;
    }
}

int64_t coil_sdl_event_code(void) {
    return g_ev_code;
}

int64_t coil_sdl_event_x(void) {
    return g_ev_x;
}

int64_t coil_sdl_event_y(void) {
    return g_ev_y;
}

int64_t coil_sdl_event_button(void) {
    return g_ev_button;
}

int64_t coil_sdl_ticks_ms(void) {
    return (int64_t)SDL_GetTicks();
}
