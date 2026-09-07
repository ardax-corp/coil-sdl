#include "mandel.h"

void coil_simd_mandel_fill_scalar(uint8_t *px, int w, int h, int view, int max_iter) {
    float cx0, span_x, span_y;
    coil_simd_mandel_view(view, &cx0, &span_x, &span_y);
    float fw = (float)w;
    float fh = (float)h;
    for (int y = 0; y < h; y++) {
        float cy = ((float)y / fh - 0.5f) * span_y;
        for (int x = 0; x < w; x++) {
            float cx = cx0 + ((float)x / fw - 0.5f) * span_x;
            float zx = 0.0f;
            float zy = 0.0f;
            int i = 0;
            int escaped = 0;
            while (i < max_iter) {
                float xx = zx * zx - zy * zy + cx;
                zy = 2.0f * zx * zy + cy;
                zx = xx;
                if (zx * zx + zy * zy > 4.0f) {
                    escaped = 1;
                    break;
                }
                i++;
            }
            coil_simd_put_pixel(px, w, x, y, i, escaped);
        }
    }
}
