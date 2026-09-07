// coil-sdl SIMD kernels — package-native FFI (same libsdl / dload("sdl")).
// Not coil-lang HostInvoke. f32 Mandelbrot; scalar compiled without auto-vec.
#pragma once

#include <stdint.h>

#define COIL_SIMD_MODE_SCALAR 0
#define COIL_SIMD_MODE_AUTO 1

#define COIL_SIMD_FEAT_SSE2 1
#define COIL_SIMD_FEAT_AVX2 2
#define COIL_SIMD_FEAT_NEON 4

int64_t coil_simd_features(void);
char *coil_simd_backend_name(void);
int64_t coil_simd_mandel_checksum(int64_t w, int64_t h, int64_t view, int64_t max_iter, int64_t mode);
int64_t coil_simd_mandel_fill_ns(int64_t w, int64_t h, int64_t view, int64_t max_iter, int64_t mode, int64_t reps);
int64_t coil_simd_present_mandel(int64_t win, int64_t w, int64_t h, int64_t view, int64_t max_iter, int64_t mode);
