# coil-sdl

SDL2 present/blit for [Coil](https://github.com/ardax-corp/coil-lang). Package-native FFI (`extern "sdl"` + `Window` with `fn drop()`). Not coil-lang HostInvoke. Not Vulkan.

v1 is a thin window + event poll + RGBA texture blit (Mandelbrot-on-screen / simple 2D). The native side uses SDL2's renderer (OpenGL/Metal/D3D on a real display, software under the dummy driver).

## Status

v1 — init, window, poll (`Quit` / keys / mouse), clear/present, `present_rgba`.

## Requirements

- coil-lang with finalizers (inherent `fn drop()`)
- libffi (for coil FFI)
- A C11 toolchain (`cc`)
- **SDL2** development files (`libsdl2-dev`, `brew install sdl2`, or MSYS2 `mingw-w64-x86_64-SDL2`)

## Display requirement

A visible window needs a display (X11/Wayland, Cocoa, Win32).

Headless / CI:

- Native smoke and `make test` set `SDL_VIDEODRIVER=dummy`.
- `coil_sdl_init` also selects dummy when `CI` is set, or on Linux with no `DISPLAY`/`WAYLAND_DISPLAY`.
- Call `sdl.use_dummy()` before `init()` to force it from Coil.

Dummy still creates a window handle and exercises clear / present / RGBA upload. It does not show pixels.

## Quick start

```bash
make          # native/libsdl.{so,dylib,dll}
make smoke    # C ABI smoke (dummy driver)
make test     # coil language harness (needs coil on PATH)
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

Run the demos (real window locally; dummy when `CI=true`):

```bash
coil --allow-dload sdl examples/clear_loop.hy
coil --allow-dload sdl examples/mandelbrot.hy
```

## API pointers

| Coil | Role |
|------|------|
| `init` / `quit` | SDL video |
| `create(title, w, h)` | `Window` |
| `window.poll()` | `Event` (`Quit`, `Key*`, `Mouse*`, `None`) |
| `window.clear` / `present` | clear + swap |
| `window.present_rgba` | upload RGBA + fullscreen blit |
| `window.set_vsync` | present interval when supported |
| `ticks_ms` | `SDL_GetTicks` (`clock` is also fine for dt) |

See [docs/api.md](docs/api.md) and [docs/consume.md](docs/consume.md).

## License

MIT — see [LICENSE](LICENSE).
