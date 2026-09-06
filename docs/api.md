# API

Module: `use sdl::{…};` (package name `sdl` from `coil.toml`).

SDL2 window + renderer texture blit lives in this package's `native/` tree. It is not a coil-lang HostInvoke and not a full OpenGL/Vulkan API.

A real window needs a display. Headless CI uses `SDL_VIDEODRIVER=dummy` (also auto-selected when `CI` is set, or when Linux has no `DISPLAY` / `WAYLAND_DISPLAY`). Dummy still exercises create / clear / present / RGBA upload.

## Types

```coil
enum SdlError { Init, Window, Render, Invalid, Present }

enum Event {
    None,
    Quit,
    KeyDown(int),
    KeyUp(int),
    MouseMove(int, int),
    MouseDown(int, int, int),
    MouseUp(int, int, int),
}

class Window { handle: int }
```

Handles are opaque native pointers cast to `int`. `Window` runs `coil_sdl_window_free` from inherent `fn drop()`.

Key codes are SDL2 scancodes. Mouse button is the SDL button index.

## Functions

| Function | Description |
|----------|-------------|
| `init()` | `SDL_Init(VIDEO)` (idempotent) |
| `quit()` | `SDL_Quit` |
| `create(title, w, h)` | Open a window + renderer |
| `use_dummy()` | `SDL_VIDEODRIVER=dummy` before `init` |
| `setenv(key, val)` | `SDL_setenv` |
| `video_driver()` | Current / requested video driver |
| `last_error()` | Last native error string |
| `ticks_ms()` | `SDL_GetTicks` (frame dt helper) |

`Window`:

| Method | Description |
|--------|-------------|
| `width` / `height` | Pixel size from create |
| `set_vsync(bool)` | Present interval when the backend supports it |
| `clear(r,g,b,a)` | Clear (components 0–255) |
| `present()` | Swap / present the current draw |
| `present_rgba(Vec<byte>, w, h)` | Upload `w×h×4` RGBA and blit fullscreen |
| `present_i64([int], w, h)` | Same blit from Coil `[int]` (`ptr` FFI) |
| `poll()` | One event: `Quit` / `Key*` / `Mouse*` / `None` |

`present_rgba` is the Mandelbrot-style path. Native packing is RGBA32 via an SDL streaming texture (`SDL_UpdateTexture` + `SDL_RenderCopy`). On a real display the renderer is typically OpenGL/Metal/D3D; dummy CI uses the software renderer.

## Errors

| Variant | When |
|---------|------|
| `Init` | `SDL_Init` failed |
| `Window` | Create failed or size invalid |
| `Render` | Clear / vsync backend error |
| `Present` | Texture upload / blit failed |
| `Invalid` | Bad handle, size, or buffer length |

## C ABI (FFI)

Declared in `extern "sdl"` inside `sdl.hy` (`coil_sdl_*`). Loading the library needs `--allow-dload sdl` and a `coil.lock` native sha256 pin (see [consume.md](consume.md)).

Coil FFI `ptr` is `[int]` (i64 words). `present_i64` uses that. `present_rgba` walks `Vec<byte>` and uploads through `coil_sdl_rgba_push` so interior `0` bytes are fine.
