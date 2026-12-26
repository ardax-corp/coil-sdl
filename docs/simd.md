# SIMD kernels (`use sdl_simd::{…}`)

Package-native Mandelbrot fill, same `libsdl` / `dload("sdl")` as present/blit. Not coil-lang HostInvoke. Not P5 Cranelift.

Native sources live in `native/simd/`. Coil wrappers are `src/sdl_simd.coil` (the module is `sdl_simd`: `simd` is coil's built-in SIMD module).

## Modes

| Mode | Value | Kernel |
|------|-------|--------|
| `mode_scalar()` | `0` | f32 scalar C, compiled with `-fno-tree-vectorize` |
| `mode_auto()` | `1` | runtime-picked SIMD (AVX2 f32x8, else SSE2 f32x4, else NEON f32x4, else scalar) |

`backend_name()` / `features()` report the auto backend (`avx2-f32x8`, `sse2-f32x4`, `neon-f32x4`, or `scalar`). Feature bits: `1` SSE2, `2` AVX2, `4` NEON.

View/color match `examples/mandelbrot.coil` (`zoom = 1 + view/100`, 24-iter-style escape, same RGBA palette). Native math is **f32**; Coil `float` may be wider, so Coil pixels are a baseline for FPS/throughput, not a bit-exact oracle. Native scalar vs SIMD checksums match.

## Coil API

```coil
use sdl_simd::{backend_name, mode_auto, mode_scalar, mandel_checksum, mandel_fill_ns, present_mandel};

backend_name();
mandel_checksum(w, h, view, max_iter, mode)?;
mandel_fill_ns(w, h, view, max_iter, mode, reps)?;  // monotonic ns
present_mandel(win, w, h, view, max_iter, mode)?;    // fill + u8 blit
```

`present_mandel` writes packed RGBA in native code and uploads via `coil_sdl_present_rgba_u8` (no Coil `Vec<byte>` marshal).

## Demos / bench

```bash
make bench   # native scalar vs SIMD throughput
coil --allow-env --allow-dload sdl --dload-trusted sdl --ffi-search-path native examples/simd_bench.coil
coil --allow-env --allow-dload sdl --dload-trusted sdl --ffi-search-path native examples/simd_mandel.coil
# native scalar present path:
COIL_SDL_SIMD_SCALAR=1 coil --allow-env --allow-dload sdl --dload-trusted sdl --ffi-search-path native examples/simd_mandel.coil
```

`examples/simd_bench.coil` times a Coil/CPU scalar Mandelbrot body against `mandel_fill_ns` scalar and SIMD.

| Env | Role |
|-----|------|
| `COIL_SDL_SIMD_SCALAR` | `simd_mandel` uses native scalar |
| `COIL_SDL_MANDEL_ITERS` | escape iterations |
| `COIL_SDL_BENCH_WIDTH` / `HEIGHT` | `simd_bench` size |
| `COIL_SDL_BENCH_COIL_REPS` / `NATIVE_REPS` | timed fills |

## C ABI

Declared in `native/simd.h` (`coil_simd_*`), linked into `libsdl`.
