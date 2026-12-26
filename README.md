# coil-sdl

SDL for [Coil](https://github.com/ardax-corp/coil-lang), in two namespaces:

- **`sdl3::…`**: direct bindings to SDL3 (no C shim): windows, displays and modes, events, keyboard, mouse, cursors, clipboard, gamepads, Vulkan surfaces, audio streams, paths and time. See [docs/sdl3.md](docs/sdl3.md).
- **`sdl2::…`** (also `sdl::…`, its original name): the SDL2 shim described below.

SDL2 present/blit for [Coil](https://github.com/ardax-corp/coil-lang). Package-native FFI (`extern "sdl"` + `Window` with `fn drop()`). Not coil-lang HostInvoke. Not a full Vulkan API.

v1 is a thin window + event poll + RGBA texture blit (Mandelbrot-on-screen / simple 2D). The native side uses SDL2's renderer (OpenGL/Metal/D3D on a real display, software under the dummy driver).

A separate **Vulkan WSI** path (`create_vulkan`, instance extensions, `VkSurfaceKHR`) lets [coil-vulkan](https://github.com/ardax-corp/coil-vulkan) own instance / device / swapchain without taking the window. Vulkan windows have no SDL renderer; `clear` / `present` / `present_rgba` stay on the blit path.

## Status

v1 — init, window, poll (`Quit` / keys / mouse / `Other` / empty `None`), clear/present, `present_rgba`, thin Vulkan WSI hooks, plus package-native SIMD Mandelbrot (`use sdl_simd::{…}`).

## Requirements

- coil-lang with finalizers (inherent `fn drop()`)
- libffi (for coil FFI)
- A C11 toolchain (`cc`)
- **SDL2** development files (`libsdl2-dev`, `brew install sdl2`, or MSYS2 `mingw-w64-x86_64-SDL2`)
- For `create_vulkan`: SDL2 built with Vulkan, plus a Vulkan-capable video driver (not `dummy`)

## Display requirement

A visible window needs a display (X11/Wayland, Cocoa, Win32).

Headless / CI:

- Native smoke, `make test`, and `make examples-ci` set `SDL_VIDEODRIVER=dummy`.
- `coil_sdl_init` also selects dummy when `CI` is set, or on Linux with no `DISPLAY`/`WAYLAND_DISPLAY`.
- Call `sdl.use_dummy()` before `init()` to force it from Coil.

Dummy still creates a blit window handle and exercises clear / present / RGBA upload. It does not show pixels. `create_vulkan` typically fails under dummy (smoke prints `vulkan window skipped`).

## Quick start

```bash
make          # native/libsdl.{so,dylib,dll}
make smoke    # C ABI smoke (dummy driver)
make bench    # native SIMD vs scalar Mandelbrot throughput
make test     # coil language harness (needs coil on PATH)
make examples-ci  # clear_loop + mandelbrot + simd demos under dummy (needs coil)
```

```coil
use sdl::{init, create};

init()?;
let win = create("hi", 640, 480)?;
win.clear(0, 0, 32, 255)?;
win.present()?;
```

RGBA blit (`w×h×4` bytes):

```coil
win.present_rgba(pixels, w, h)?;
```

Vulkan WSI (consumed by coil-vulkan):

```coil
use sdl::{init, create_vulkan};

init()?;
let win = create_vulkan("vk", 640, 480)?;
let n = win.vulkan_ext_count()?;
let surface = win.vulkan_create_surface(vk_instance)?;
```

Run the demos (real window locally; dummy when `CI=true`):

```bash
coil --allow-env --allow-dload sdl --dload-trusted sdl --ffi-search-path native examples/clear_loop.coil
```

### Mandelbrot blit (screen recording)

Coil computes Mandelbrot into `Vec<byte>` RGBA and blits with `present_rgba`. Default **640×480 window**, **160×120 blit** (SDL scales it), **180 frames** or **8s** (whichever first), vsync off. Mild zoom/center drift. Fill is **horizontal bands** via `thread::spawn` / `join` (not compiler auto-par): each worker writes a private band buffer, then the main thread copies disjoint rows into the present `Vec` before `present_rgba`. Event poll and FPS stay on the main thread. `COIL_SDL_MANDEL_WORKERS` sets the band count (default `2`, forced to `1` when `CI` is set or `COIL_MAX_WORKER_THREADS=1`). Quit with the window close button, **Esc**, or **Q**.

Default blit is smaller than the window (160×120 into 640×480) so the Mandelbrot body stays cheap to record. Upload is one FFI call (`rgba_push_n` over `[byte]` / `Vec<byte>`); it is not the old per-pixel `rgba_push` loop.

FPS uses `clock::mono_nanos` (avg + last-frame). Printed to stdout about once a second and at exit; the window title updates with average FPS.

```bash
coil --allow-env --allow-dload sdl --dload-trusted sdl --ffi-search-path native examples/mandelbrot.coil
```

### SIMD Mandelbrot (package-native)

Tiled f32 kernels in `native/simd/`, Coil surface `use sdl_simd::{…}` on the same `dload("sdl")`. `mode_auto()` picks AVX2 / SSE2 / NEON at runtime. `examples/mandelbrot.coil` stays the Coil/CPU scalar blit path; `examples/simd_mandel.coil` fills in native code. `make bench` is the C throughput comparison. `examples/simd_bench.coil` times native scalar vs SIMD (`mandel_fill_ns`); it does not run a nested Coil scalar fill (that path wedged debug `coil` under CI).

```bash
make bench
coil --allow-env --allow-dload sdl --dload-trusted sdl --ffi-search-path native examples/simd_bench.coil
coil --allow-env --allow-dload sdl --dload-trusted sdl --ffi-search-path native examples/simd_mandel.coil
```

Headless / CI uses dummy video and a short run (`96×64` window + blit, 8 frames) when `CI=true`. Ubuntu CI runs `make examples-ci` after `make test` so the demos stay green. `simd_mandel.coil` is invoked with `--opt-level none` there (default opt can compile it to a no-op). Neither target needs a display.

| Env | Role |
|-----|------|
| `COIL_SDL_WIDTH` / `COIL_SDL_HEIGHT` | Window size (default 640×480; 96×64 under `CI`) |
| `COIL_SDL_BUF_WIDTH` / `COIL_SDL_BUF_HEIGHT` | Mandelbrot / `present_rgba` size (default 160×120; 96×64 under `CI`) |
| `COIL_SDL_FRAMES` | Max frames (default 180; 8 under `CI`) |
| `COIL_SDL_SECONDS` | Override the wall-time cap (default 8s local / 2s under `CI`) |
| `COIL_SDL_MANDEL_EVERY` | Recompute at most every N presents (`1` = each eligible frame; `0` = fill once then reuse). Default `1`. |
| `COIL_SDL_MANDEL_HOLD` | Hold the same zoom/center for N presents before the view steps (`0` = static view). Default `3` (was `2`; `4` is available but steps the zoom less often at 160×120). |
| `COIL_SDL_MANDEL_WORKERS` | Horizontal bands / `thread::spawn` jobs for the Coil scalar fill (default `2`, clamped to blit height and 32). Forced to `1` when `CI` is set or `COIL_MAX_WORKER_THREADS=1` (coil's CI reactor pool is 1). Each job fills a private buffer; the main thread blit-copies into the present `Vec`. |
| `CI=true` | `use_dummy()` + short defaults; Mandelbrot uses one band |

Example recording knobs:

```bash
COIL_SDL_WIDTH=640 COIL_SDL_HEIGHT=480 COIL_SDL_FRAMES=240 \
  coil --allow-env --allow-dload sdl --dload-trusted sdl --ffi-search-path native examples/mandelbrot.coil
```

## API pointers

| Coil | Role |
|------|------|
| `init` / `quit` | SDL video |
| `create(title, w, h)` | blit `Window` + renderer |
| `create_vulkan(title, w, h)` | `SDL_WINDOW_VULKAN` (no renderer) |
| `window.poll()` | `Event` (`Quit`, `Key*`, `Mouse*`, `Other`, `None` = empty) |
| `window.clear` / `present` | clear + swap (blit path) |
| `window.present_rgba` | upload RGBA + fullscreen blit |
| `window.vulkan_ext_count` / `vulkan_ext_at` | `SDL_Vulkan_GetInstanceExtensions` |
| `window.vulkan_create_surface` | `SDL_Vulkan_CreateSurface` → `VkSurfaceKHR` as `int` |
| `window.set_title` | `SDL_SetWindowTitle` |
| `window.set_vsync` | present interval when supported |
| `ticks_ms` | `SDL_GetTicks` (`clock::mono_nanos` preferred for FPS) |
| `sdl_simd.present_mandel` / `mandel_fill_ns` | native tiled Mandelbrot (scalar or SIMD) |

See [docs/api.md](docs/api.md), [docs/simd.md](docs/simd.md), and [docs/consume.md](docs/consume.md).

## License

MIT — see [LICENSE](LICENSE).
