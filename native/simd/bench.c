#include "../simd.h"
#include "../sdl.h"

#include <stdio.h>
#include <stdlib.h>

static int fail(const char *msg, int64_t rc) {
    fprintf(stderr, "%s rc=%lld\n", msg, (long long)rc);
    return 1;
}

static void row(const char *path, int w, int h, int iters, int reps, int64_t ns) {
    double sec = (double)ns / 1e9;
    double fills_s = reps / sec;
    double mpix_s = ((double)w * (double)h * (double)reps) / sec / 1e6;
    double ns_fill = (double)ns / (double)reps;
    printf("%-16s %4dx%-4d  iter=%-3d  reps=%-4d  %8.1f ns/fill  %8.2f Mpix/s  %8.1f fills/s\n",
        path, w, h, iters, reps, ns_fill, mpix_s, fills_s);
}

int main(void) {
    char *name = coil_simd_backend_name();
    int64_t feat = coil_simd_features();
    printf("coil-simd backend=%s features=%lld\n", name ? name : "?", (long long)feat);
    free(name);

    int64_t cs = coil_simd_mandel_checksum(64, 48, 0, 24, COIL_SIMD_MODE_SCALAR);
    int64_t ca = coil_simd_mandel_checksum(64, 48, 0, 24, COIL_SIMD_MODE_AUTO);
    if (cs < 0 || ca < 0) {
        return fail("checksum", cs < 0 ? cs : ca);
    }
    if (cs != ca) {
        fprintf(stderr, "scalar/simd checksum mismatch %lld vs %lld\n", (long long)cs, (long long)ca);
        return 1;
    }
    printf("checksum_ok %lld (64x48 view=0 iter=24)\n", (long long)cs);

    struct {
        const char *label;
        int mode;
        int w, h, iter, reps;
    } jobs[] = {
        {"native-scalar", COIL_SIMD_MODE_SCALAR, 160, 120, 24, 80},
        {"native-simd", COIL_SIMD_MODE_AUTO, 160, 120, 24, 80},
        {"native-scalar", COIL_SIMD_MODE_SCALAR, 512, 512, 64, 16},
        {"native-simd", COIL_SIMD_MODE_AUTO, 512, 512, 64, 16},
    };
    printf("%-16s %9s  %-10s %-10s  %s\n", "path", "size", "", "", "throughput");
    for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
        int64_t ns = coil_simd_mandel_fill_ns(jobs[i].w, jobs[i].h, 0, jobs[i].iter, jobs[i].mode, jobs[i].reps);
        if (ns < 0) {
            return fail(jobs[i].label, ns);
        }
        row(jobs[i].label, jobs[i].w, jobs[i].h, jobs[i].iter, jobs[i].reps, ns);
    }
    return 0;
}
