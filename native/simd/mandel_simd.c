#include "mandel.h"

#include <string.h>

#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
#define COIL_SIMD_X86 1
#include <cpuid.h>
#include <emmintrin.h>
#include <immintrin.h>
#endif

#if defined(__aarch64__) || defined(_M_ARM64)
#define COIL_SIMD_ARM 1
#include <arm_neon.h>
#endif

static int g_feat = -1;
static const char *g_name = "scalar";

#if defined(COIL_SIMD_X86)
static int cpu_has_avx2(void) {
    unsigned int a = 0, b = 0, c = 0, d = 0;
    if (!__get_cpuid(1, &a, &b, &c, &d)) {
        return 0;
    }
    if ((c & (1u << 27)) == 0 || (c & (1u << 28)) == 0) {
        return 0;
    }
    unsigned int eax = 0, edx = 0;
    __asm__ volatile("xgetbv" : "=a"(eax), "=d"(edx) : "c"(0));
    if ((eax & 6u) != 6u) {
        return 0;
    }
    if (!__get_cpuid_count(7, 0, &a, &b, &c, &d)) {
        return 0;
    }
    return (b & (1u << 5)) != 0;
}
#endif

static void detect(void) {
    if (g_feat >= 0) {
        return;
    }
    g_feat = 0;
    g_name = "scalar";
#if defined(COIL_SIMD_ARM)
    g_feat = COIL_SIMD_FEAT_NEON;
    g_name = "neon-f32x4";
#elif defined(COIL_SIMD_X86)
    g_feat = COIL_SIMD_FEAT_SSE2;
    g_name = "sse2-f32x4";
    if (cpu_has_avx2()) {
        g_feat |= COIL_SIMD_FEAT_AVX2;
        g_name = "avx2-f32x8";
    }
#endif
}

int coil_simd_cpu_features(void) {
    detect();
    return g_feat;
}

const char *coil_simd_cpu_name(void) {
    detect();
    return g_name;
}

static void fill_one(uint8_t *px, int w, int h, int x, int y, float cx0, float span_x, float span_y, int max_iter) {
    float cx = cx0 + ((float)x / (float)w - 0.5f) * span_x;
    float cy = ((float)y / (float)h - 0.5f) * span_y;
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

#if defined(COIL_SIMD_X86)
static void fill_sse2(uint8_t *px, int w, int h, int view, int max_iter) {
    float cx0, span_x, span_y;
    coil_simd_mandel_view(view, &cx0, &span_x, &span_y);
    __m128 vcx0 = _mm_set1_ps(cx0);
    __m128 vspan = _mm_set1_ps(span_x);
    __m128 half = _mm_set1_ps(0.5f);
    __m128 inv_w = _mm_set1_ps(1.0f / (float)w);
    __m128 two = _mm_set1_ps(2.0f);
    __m128 four = _mm_set1_ps(4.0f);
    __m128i one = _mm_set1_epi32(1);

    for (int y = 0; y < h; y++) {
        float cy = ((float)y / (float)h - 0.5f) * span_y;
        __m128 vcy = _mm_set1_ps(cy);
        int x = 0;
        for (; x + 4 <= w; x += 4) {
            __m128 vx = _mm_set_ps((float)(x + 3), (float)(x + 2), (float)(x + 1), (float)x);
            __m128 cx = _mm_add_ps(vcx0, _mm_mul_ps(_mm_sub_ps(_mm_mul_ps(vx, inv_w), half), vspan));
            __m128 zx = _mm_setzero_ps();
            __m128 zy = _mm_setzero_ps();
            __m128i iv = _mm_setzero_si128();
            __m128i escaped = _mm_setzero_si128();
            for (int iter = 0; iter < max_iter; iter++) {
                __m128i active = _mm_cmpeq_epi32(escaped, _mm_setzero_si128());
                if (_mm_movemask_epi8(active) == 0) {
                    break;
                }
                __m128 xx = _mm_add_ps(_mm_sub_ps(_mm_mul_ps(zx, zx), _mm_mul_ps(zy, zy)), cx);
                zy = _mm_add_ps(_mm_mul_ps(_mm_mul_ps(zx, zy), two), vcy);
                zx = xx;
                __m128 mag = _mm_add_ps(_mm_mul_ps(zx, zx), _mm_mul_ps(zy, zy));
                __m128 just = _mm_and_ps(_mm_cmpgt_ps(mag, four), _mm_castsi128_ps(active));
                escaped = _mm_or_si128(escaped, _mm_castps_si128(just));
                __m128i still = _mm_andnot_si128(_mm_castps_si128(just), active);
                iv = _mm_add_epi32(iv, _mm_and_si128(still, one));
            }
            int ivs[4], evs[4];
            _mm_storeu_si128((__m128i *)ivs, iv);
            _mm_storeu_si128((__m128i *)evs, escaped);
            coil_simd_put_pixel(px, w, x + 0, y, ivs[0], evs[0] != 0);
            coil_simd_put_pixel(px, w, x + 1, y, ivs[1], evs[1] != 0);
            coil_simd_put_pixel(px, w, x + 2, y, ivs[2], evs[2] != 0);
            coil_simd_put_pixel(px, w, x + 3, y, ivs[3], evs[3] != 0);
        }
        for (; x < w; x++) {
            fill_one(px, w, h, x, y, cx0, span_x, span_y, max_iter);
        }
    }
}

#if defined(__GNUC__) || defined(__clang__)
__attribute__((target("avx2")))
#endif
static void fill_avx2(uint8_t *px, int w, int h, int view, int max_iter) {
    float cx0, span_x, span_y;
    coil_simd_mandel_view(view, &cx0, &span_x, &span_y);
    __m256 vcx0 = _mm256_set1_ps(cx0);
    __m256 vspan = _mm256_set1_ps(span_x);
    __m256 half = _mm256_set1_ps(0.5f);
    __m256 inv_w = _mm256_set1_ps(1.0f / (float)w);
    __m256 two = _mm256_set1_ps(2.0f);
    __m256 four = _mm256_set1_ps(4.0f);
    __m256i one = _mm256_set1_epi32(1);
    __m256i zero = _mm256_setzero_si256();

    for (int y = 0; y < h; y++) {
        float cy = ((float)y / (float)h - 0.5f) * span_y;
        __m256 vcy = _mm256_set1_ps(cy);
        int x = 0;
        for (; x + 8 <= w; x += 8) {
            __m256 vx = _mm256_set_ps(
                (float)(x + 7), (float)(x + 6), (float)(x + 5), (float)(x + 4),
                (float)(x + 3), (float)(x + 2), (float)(x + 1), (float)x);
            __m256 cx = _mm256_add_ps(vcx0, _mm256_mul_ps(_mm256_sub_ps(_mm256_mul_ps(vx, inv_w), half), vspan));
            __m256 zx = _mm256_setzero_ps();
            __m256 zy = _mm256_setzero_ps();
            __m256i iv = _mm256_setzero_si256();
            __m256i escaped = _mm256_setzero_si256();
            for (int iter = 0; iter < max_iter; iter++) {
                __m256i active = _mm256_cmpeq_epi32(escaped, zero);
                if (_mm256_movemask_epi8(active) == 0) {
                    break;
                }
                __m256 xx = _mm256_add_ps(_mm256_sub_ps(_mm256_mul_ps(zx, zx), _mm256_mul_ps(zy, zy)), cx);
                zy = _mm256_add_ps(_mm256_mul_ps(_mm256_mul_ps(zx, zy), two), vcy);
                zx = xx;
                __m256 mag = _mm256_add_ps(_mm256_mul_ps(zx, zx), _mm256_mul_ps(zy, zy));
                __m256 just = _mm256_and_ps(_mm256_cmp_ps(mag, four, _CMP_GT_OQ), _mm256_castsi256_ps(active));
                escaped = _mm256_or_si256(escaped, _mm256_castps_si256(just));
                __m256i still = _mm256_andnot_si256(_mm256_castps_si256(just), active);
                iv = _mm256_add_epi32(iv, _mm256_and_si256(still, one));
            }
            int ivs[8], evs[8];
            _mm256_storeu_si256((__m256i *)ivs, iv);
            _mm256_storeu_si256((__m256i *)evs, escaped);
            for (int k = 0; k < 8; k++) {
                coil_simd_put_pixel(px, w, x + k, y, ivs[k], evs[k] != 0);
            }
        }
        for (; x < w; x++) {
            fill_one(px, w, h, x, y, cx0, span_x, span_y, max_iter);
        }
    }
}
#endif

#if defined(COIL_SIMD_ARM)
static void fill_neon(uint8_t *px, int w, int h, int view, int max_iter) {
    float cx0, span_x, span_y;
    coil_simd_mandel_view(view, &cx0, &span_x, &span_y);
    float32x4_t vcx0 = vdupq_n_f32(cx0);
    float32x4_t vspan = vdupq_n_f32(span_x);
    float32x4_t half = vdupq_n_f32(0.5f);
    float32x4_t inv_w = vdupq_n_f32(1.0f / (float)w);
    float32x4_t two = vdupq_n_f32(2.0f);
    float32x4_t four = vdupq_n_f32(4.0f);
    int32x4_t one = vdupq_n_s32(1);
    int32x4_t zero = vdupq_n_s32(0);

    for (int y = 0; y < h; y++) {
        float cy = ((float)y / (float)h - 0.5f) * span_y;
        float32x4_t vcy = vdupq_n_f32(cy);
        int x = 0;
        for (; x + 4 <= w; x += 4) {
            float xs[4] = {(float)x, (float)(x + 1), (float)(x + 2), (float)(x + 3)};
            float32x4_t vx = vld1q_f32(xs);
            float32x4_t cx = vaddq_f32(vcx0, vmulq_f32(vsubq_f32(vmulq_f32(vx, inv_w), half), vspan));
            float32x4_t zx = vdupq_n_f32(0.0f);
            float32x4_t zy = vdupq_n_f32(0.0f);
            int32x4_t iv = zero;
            uint32x4_t escaped = vdupq_n_u32(0);
            for (int iter = 0; iter < max_iter; iter++) {
                uint32x4_t active = vceqq_u32(escaped, vdupq_n_u32(0));
                if (vmaxvq_u32(active) == 0) {
                    break;
                }
                float32x4_t xx = vaddq_f32(vsubq_f32(vmulq_f32(zx, zx), vmulq_f32(zy, zy)), cx);
                zy = vaddq_f32(vmulq_f32(vmulq_f32(zx, zy), two), vcy);
                zx = xx;
                float32x4_t mag = vaddq_f32(vmulq_f32(zx, zx), vmulq_f32(zy, zy));
                uint32x4_t just = vandq_u32(vcgtq_f32(mag, four), active);
                escaped = vorrq_u32(escaped, just);
                int32x4_t still = vreinterpretq_s32_u32(vbicq_u32(active, just));
                iv = vaddq_s32(iv, vandq_s32(still, one));
            }
            int ivs[4], evs[4];
            vst1q_s32(ivs, iv);
            vst1q_s32(evs, vreinterpretq_s32_u32(escaped));
            coil_simd_put_pixel(px, w, x + 0, y, ivs[0], evs[0] != 0);
            coil_simd_put_pixel(px, w, x + 1, y, ivs[1], evs[1] != 0);
            coil_simd_put_pixel(px, w, x + 2, y, ivs[2], evs[2] != 0);
            coil_simd_put_pixel(px, w, x + 3, y, ivs[3], evs[3] != 0);
        }
        for (; x < w; x++) {
            fill_one(px, w, h, x, y, cx0, span_x, span_y, max_iter);
        }
    }
}
#endif

void coil_simd_mandel_fill_auto(uint8_t *px, int w, int h, int view, int max_iter) {
    detect();
#if defined(COIL_SIMD_X86)
    if (g_feat & COIL_SIMD_FEAT_AVX2) {
        fill_avx2(px, w, h, view, max_iter);
        return;
    }
    fill_sse2(px, w, h, view, max_iter);
#elif defined(COIL_SIMD_ARM)
    fill_neon(px, w, h, view, max_iter);
#else
    coil_simd_mandel_fill_scalar(px, w, h, view, max_iter);
#endif
}
