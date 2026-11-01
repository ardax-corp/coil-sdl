# API

Module: `use sdl::{…};` (package name `sdl` from `coil.toml`).

SDL2 window + renderer texture blit lives in this package's `native/` tree. It is not a coil-lang HostInvoke and not a full OpenGL/Vulkan API.

A real window needs a display. Headless CI uses `SDL_VIDEODRIVER=dummy` (also auto-selected when `CI` is set, or when Linux has no `DISPLAY` / `WAYLAND_DISPLAY`). Dummy still exercises create / clear / present / RGBA upload. `make examples-ci` runs `examples/clear_loop.coil`, `examples/mandelbrot.coil`, `examples/simd_mandel.coil`, and `examples/simd_bench.coil` under those same short-run defaults. The Mandelbrot demo skips CPU refill when zoom/center is unchanged (`COIL_SDL_MANDEL_HOLD` default `3` / `COIL_SDL_MANDEL_EVERY`) and still presents every frame. Scalar fill splits the blit into horizontal bands (`COIL_SDL_MANDEL_WORKERS`, default `2`, one band when `CI` is set) with per-band private buffers, then the main thread blit-copies into the present buffer. `make examples-ci` also sets `COIL_SDL_MANDEL_WORKERS=1`.

## Types

```coil
enum SdlError { Init, Window, Render, Invalid, Present, Vulkan }

enum Event {
    None,
    Quit,
    KeyDown(int),
    KeyUp(int),
    MouseMove(int, int),
    MouseDown(int, int, int),
    MouseUp(int, int, int),
    Other,
}

class Window { handle: int }
```

Handles are opaque native pointers cast to `int`. `Window` runs `coil_sdl_window_free` from inherent `fn drop()`.

Key codes are SDL2 scancodes. Mouse button is the SDL button index. `Event::None` means the SDL queue was empty; ignored SDL event types are `Event::Other` so drain loops can keep polling.

## Functions

| Function | Description |
|----------|-------------|
| `init()` | `SDL_Init(VIDEO)` (idempotent) |
| `quit()` | `SDL_Quit` |
| `create(title, w, h)` | Open a window + renderer |
| `create_vulkan(title, w, h)` | Open `SDL_WINDOW_VULKAN` (no renderer) |
| `use_dummy()` | `SDL_VIDEODRIVER=dummy` before `init` |
| `setenv(key, val)` | `SDL_setenv` |
| `video_driver()` | Current / requested video driver |
| `last_error()` | Last native error string |
| `ticks_ms()` | `SDL_GetTicks` (`clock::mono_nanos` preferred for FPS) |

`Window`:

| Method | Description |
|--------|-------------|
| `width` / `height` | Actual window pixels (`SDL_GetWindowSize`; stored create size if the SDL window is gone) |
| `is_vulkan()` | `true` if created with `create_vulkan` |
| `set_title(string)` | Update the window title |
| `set_vsync(bool)` | Present interval when the backend supports it |
| `clear(r,g,b,a)` | Clear (components 0–255); blit windows only |
| `present()` | Swap / present the current draw; blit windows only |
| `present_rgba(Vec<byte>, w, h)` | Upload `w×h×4` RGBA in one `rgba_push_n` and blit fullscreen (same 16384 dim cap as `rgba_begin`) |
| `vulkan_ext_count()` | `SDL_Vulkan_GetInstanceExtensions` count |
| `vulkan_ext_at(i)` | Extension name at index (caller-owned string) |
| `vulkan_create_surface(vk_instance)` | `VkSurfaceKHR` as an `int` handle |
| `poll()` | One event: `Quit` / `Key*` / `Mouse*` / `Other` / `None` (`None` = empty queue) |

`present_rgba` is the Mandelbrot-style path. Native packing is RGBA32 via an SDL streaming texture (`SDL_UpdateTexture` + `SDL_RenderCopy`). On a real display the renderer is typically OpenGL/Metal/D3D; dummy CI uses the software renderer.

Vulkan windows do not create an SDL renderer so coil-vulkan can own the swapchain. `clear` / `present` / `present_rgba` return `Render` on those windows. Under the dummy driver, `create_vulkan` usually fails with `Window`.

`vulkan_create_surface` takes a `VkInstance` handle (`int`) from coil-vulkan. The surface is a non-dispatchable `VkSurfaceKHR`; destroy it with `vkDestroySurfaceKHR` from the Vulkan side. This package does not destroy surfaces.

## Errors

| Variant | When |
|---------|------|
| `Init` | `SDL_Init` failed |
| `Window` | Create failed or size invalid |
| `Render` | Clear / vsync backend error, or blit API on a Vulkan window |
| `Present` | Texture upload / blit failed |
| `Invalid` | Bad handle, size, or buffer length |
| `Vulkan` | WSI query / surface create failed, or blit window used as Vulkan |

## C ABI (FFI)

Declared in `extern "sdl"` inside `sdl.coil` (`coil_sdl_*`) and `simd.coil` (`coil_simd_*`). Loading the library needs `--allow-dload sdl` and `--dload-pin sdl=SHA256` or `--dload-trusted sdl` (spool passes them from `[ffi] allow` plus `coil.lock` / `trusted = true`; see [consume.md](consume.md)). SIMD API: [simd.md](simd.md).

Coil FFI strings reject interior NULs (`InteriorNul`), so RGBA cannot go over `string`. Arrays / `Vec<byte>` marshal as `ptr`: the VM copies each element to an `int64_t` scratch buffer. `present_rgba` uploads that buffer in one `coil_sdl_rgba_push_n` after `rgba_begin` (then `rgba_finish`). Per-pixel `coil_sdl_rgba_push` stays for native / compatibility. Native callers can also use `coil_sdl_present_rgba(int64_t *pixels, n, w, h)` (same begin/push_n/finish path). `coil_sdl_set_title` is for FPS / status text. `coil_sdl_present_rgba` rejects `w`/`h` above 16384 or a `w*h` overflow, same as `coil_sdl_rgba_begin`. `coil_sdl_poll` returns `COIL_SDL_EV_OTHER` (7) for ignored SDL event types; `COIL_SDL_EV_NONE` (0) is an empty queue only.

Vulkan WSI C ABI:

- `coil_sdl_window_new_vulkan`
- `coil_sdl_window_is_vulkan`
- `coil_sdl_vulkan_ext_count` / `coil_sdl_vulkan_ext_at` (malloc'd name; free from C)
- `coil_sdl_vulkan_create_surface(win, vk_instance)` → `VkSurfaceKHR` as `int64_t`, or `0`
