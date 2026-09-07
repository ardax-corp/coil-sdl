#pragma once

#include <stddef.h>
#include <stdint.h>

#define COIL_SIMD_FEAT_SSE2 1
#define COIL_SIMD_FEAT_AVX2 2
#define COIL_SIMD_FEAT_NEON 4

void coil_simd_mandel_fill_scalar(uint8_t *px, int w, int h, int view, int max_iter);
void coil_simd_mandel_fill_auto(uint8_t *px, int w, int h, int view, int max_iter);
int coil_simd_cpu_features(void);
const char *coil_simd_cpu_name(void);

static inline void coil_simd_mandel_view(int view, float *cx0, float *span_x, float *span_y) {
    float zoom = 1.0f + (float)view * (1.0f / 100.0f);
    *span_x = 3.4f / zoom;
    *span_y = 2.4f / zoom;
    *cx0 = -0.55f + (float)view * (1.0f / 1000.0f);
}

static inline void coil_simd_put_pixel(uint8_t *px, int w, int x, int y, int i, int escaped) {
    unsigned off = ((unsigned)y * (unsigned)w + (unsigned)x) * 4u;
    if (escaped) {
        px[off] = (uint8_t)((i * 9) % 256);
        px[off + 1] = (uint8_t)((i * 5) % 256);
        px[off + 2] = 48;
        px[off + 3] = 255;
    } else {
        px[off] = 0;
        px[off + 1] = 0;
        px[off + 2] = 16;
        px[off + 3] = 255;
    }
}
