#define _POSIX_C_SOURCE 200809L
#include "../simd.h"
#include "../sdl.h"
#include "mandel.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define COIL_SIMD_MAX_DIM 16384
#define COIL_SIMD_MAX_ITER 1024

static int dim_ok(int64_t w, int64_t h, size_t *need) {
    if (w <= 0 || h <= 0 || w > COIL_SIMD_MAX_DIM || h > COIL_SIMD_MAX_DIM) {
        return 0;
    }
    if ((size_t)h != 0 && (size_t)w > (SIZE_MAX / 4u) / (size_t)h) {
        return 0;
    }
    *need = (size_t)w * (size_t)h * 4u;
    return 1;
}

static int clamp_iter(int64_t max_iter) {
    if (max_iter < 1) {
        return 1;
    }
    if (max_iter > COIL_SIMD_MAX_ITER) {
        return COIL_SIMD_MAX_ITER;
    }
    return (int)max_iter;
}

static void fill_mode(uint8_t *px, int w, int h, int view, int max_iter, int64_t mode) {
    if (mode == COIL_SIMD_MODE_SCALAR) {
        coil_simd_mandel_fill_scalar(px, w, h, view, max_iter);
        return;
    }
    coil_simd_mandel_fill_auto(px, w, h, view, max_iter);
}

static int64_t now_ns(void) {
#ifdef _WIN32
    static LARGE_INTEGER freq;
    static int have_freq;
    LARGE_INTEGER t;
    if (!have_freq) {
        QueryPerformanceFrequency(&freq);
        have_freq = 1;
    }
    QueryPerformanceCounter(&t);
    return (int64_t)((t.QuadPart * 1000000000ULL) / (unsigned long long)freq.QuadPart);
#else
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0;
    }
    return (int64_t)ts.tv_sec * 1000000000LL + (int64_t)ts.tv_nsec;
#endif
}

static int64_t checksum_buf(const uint8_t *px, size_t n) {
    uint64_t h = 1469598103934665603ULL;
    for (size_t i = 0; i < n; i++) {
        h ^= (uint64_t)px[i];
        h *= 1099511628211ULL;
    }
    return (int64_t)(h & 0x7fffffffffffffffULL);
}

int64_t coil_simd_features(void) {
    return (int64_t)coil_simd_cpu_features();
}

char *coil_simd_backend_name(void) {
    const char *src = coil_simd_cpu_name();
    size_t n = strlen(src);
    char *out = (char *)malloc(n + 1);
    if (!out) {
        return NULL;
    }
    memcpy(out, src, n + 1);
    return out;
}

int64_t coil_simd_mandel_checksum(int64_t w, int64_t h, int64_t view, int64_t max_iter, int64_t mode) {
    size_t need = 0;
    if (!dim_ok(w, h, &need)) {
        return COIL_SDL_ERR_INVALID;
    }
    uint8_t *px = (uint8_t *)malloc(need);
    if (!px) {
        return COIL_SDL_ERR_PRESENT;
    }
    fill_mode(px, (int)w, (int)h, (int)view, clamp_iter(max_iter), mode);
    int64_t sum = checksum_buf(px, need);
    free(px);
    return sum;
}

int64_t coil_simd_mandel_fill_ns(int64_t w, int64_t h, int64_t view, int64_t max_iter, int64_t mode, int64_t reps) {
    size_t need = 0;
    if (!dim_ok(w, h, &need) || reps < 1 || reps > 100000) {
        return COIL_SDL_ERR_INVALID;
    }
    uint8_t *px = (uint8_t *)malloc(need);
    if (!px) {
        return COIL_SDL_ERR_PRESENT;
    }
    int it = clamp_iter(max_iter);
    fill_mode(px, (int)w, (int)h, (int)view, it, mode);
    int64_t t0 = now_ns();
    for (int64_t r = 0; r < reps; r++) {
        fill_mode(px, (int)w, (int)h, (int)view, it, mode);
    }
    int64_t dt = now_ns() - t0;
    free(px);
    if (dt < 0) {
        return COIL_SDL_ERR_INVALID;
    }
    return dt;
}

int64_t coil_simd_present_mandel(int64_t win, int64_t w, int64_t h, int64_t view, int64_t max_iter, int64_t mode) {
    size_t need = 0;
    if (!dim_ok(w, h, &need)) {
        return COIL_SDL_ERR_INVALID;
    }
    uint8_t *px = (uint8_t *)malloc(need);
    if (!px) {
        return COIL_SDL_ERR_PRESENT;
    }
    fill_mode(px, (int)w, (int)h, (int)view, clamp_iter(max_iter), mode);
    int64_t rc = coil_sdl_present_rgba_u8(win, px, (int64_t)need, w, h);
    free(px);
    return rc;
}
