#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sdl.h"

static void fail(const char *msg) {
    char *err = coil_sdl_last_error();
    fprintf(stderr, "%s: %s\n", msg, err ? err : "");
    free(err);
    exit(1);
}

int main(void) {
    if (coil_sdl_setenv("SDL_VIDEODRIVER", "dummy") != 0) {
        fail("setenv dummy");
    }
    if (coil_sdl_init() != 0) {
        fail("init");
    }
    char *drv = coil_sdl_video_driver();
    if (!drv) {
        fail("video_driver");
    }
    printf("driver=%s\n", drv);
    free(drv);

    int64_t win = coil_sdl_window_new("coil-sdl smoke", 64, 48);
    if (!win) {
        fail("window_new");
    }
    if (coil_sdl_window_width(win) != 64 || coil_sdl_window_height(win) != 48) {
        fail("window size");
    }
    if (coil_sdl_set_vsync(win, 0) != 0) {
        /* dummy may ignore vsync; only fail on invalid handle */
        char *err = coil_sdl_last_error();
        if (err && strstr(err, "invalid")) {
            free(err);
            fail("set_vsync");
        }
        free(err);
    }
    if (coil_sdl_clear(win, 16, 32, 48, 255) != 0) {
        fail("clear");
    }
    if (coil_sdl_present(win) != 0) {
        fail("present");
    }

    int64_t pixels[8 * 8 * 4];
    for (int i = 0; i < 8 * 8; i++) {
        pixels[i * 4 + 0] = 255;
        pixels[i * 4 + 1] = i & 255;
        pixels[i * 4 + 2] = 0;
        pixels[i * 4 + 3] = 255;
    }
    if (coil_sdl_present_rgba(win, pixels, 8 * 8 * 4, 8, 8) != 0) {
        fail("present_rgba");
    }

    if (coil_sdl_rgba_begin(win, 4, 2) != 0) {
        fail("rgba_begin");
    }
    for (int i = 0; i < 8; i++) {
        if (coil_sdl_rgba_push(win, 0, 255, i * 20, 255) != 0) {
            fail("rgba_push");
        }
    }
    if (coil_sdl_rgba_finish(win) != 0) {
        fail("rgba_finish");
    }

    int64_t ev = coil_sdl_poll(win);
    if (ev < 0) {
        fail("poll");
    }

    if (coil_sdl_ticks_ms() < 0) {
        fail("ticks");
    }

    if (coil_sdl_window_new("", 0, 0) != 0) {
        fprintf(stderr, "zero size should fail\n");
        return 1;
    }
    if (coil_sdl_clear(0, 0, 0, 0, 0) != COIL_SDL_ERR_INVALID) {
        fail("clear 0");
    }
    if (coil_sdl_present_rgba(win, NULL, 0, 8, 8) != COIL_SDL_ERR_INVALID) {
        fail("present_rgba null");
    }

    coil_sdl_window_free(win);
    coil_sdl_quit();
    printf("ok\n");
    return 0;
}
