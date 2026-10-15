# Consuming coil-sdl

Package name is `sdl`. Put this package's `src/` on `--root` and `use sdl::{…}` resolves here. `extern "sdl"` in `src/sdl.hy` already loads the native library with `dload("sdl")`. Application code does not call `dload`.

## Sibling checkout

Clone this repo next to your project. coil reads no `coil.toml` and no `coil.lock`, so pass the root and the FFI search path as flags (below).

Build the native library from this package root (needs SDL2 headers + lib):

```bash
make
# or: make -C native
```

That writes `native/libsdl.so` (`.dylib` / `.dll` on other platforms). `dload("sdl")` finds it through `--ffi-search-path`.

Then:

```coil
use sdl::{init, create};

init()?;
let win = create("hi", 640, 480)?;
win.clear(0, 0, 0, 255)?;
win.present()?;
```

Function list and errors are in [api.md](api.md).

Run the consumer with `--allow-dload sdl` plus a pin or a trusted stem:

```bash
coil --root ../coil-sdl/src --ffi-search-path ../coil-sdl/native \
  --allow-dload sdl --dload-trusted sdl main.hy
```

`--dload-pin sdl=<sha256 of libsdl.so>` instead of `--dload-trusted sdl` pins the build (`make test` pins the library it builds).

Visible windows need a display server. In CI or when `DISPLAY` is unset on Linux, the native layer selects the dummy video driver. Force it with `use_dummy()` before `init()`, or `SDL_VIDEODRIVER=dummy`.

[coil-vulkan](https://github.com/ardax-corp/coil-vulkan) should call `create_vulkan` and the `vulkan_*` methods (or the matching C ABI) so this package keeps the window while Vulkan owns the instance and swapchain.

## With spool

```bash
spool add sdl --git https://github.com/ardax-corp/coil-sdl.git --rev <commit SHA>
```

This repo has no tags, so pin a commit with `--rev`. spool records the dep, writes `coil.lock` (`rev` + `content_hash`), links `.spool/deps/sdl` to the checkout's `src/`, and passes `--root` for it. spool does not build `libsdl`; build it in a checkout (above) and grant it in the consumer `coil.toml`:

```toml
[module]
roots = ["./src", ".spool/deps/sdl"]   # only for `use simd::{…}`

[ffi]
search_paths = ["../coil-sdl/native"]
allow = ["sdl"]

[dependencies]
sdl = { git = "https://github.com/ardax-corp/coil-sdl.git", rev = "<commit SHA>", trusted = true }
```

spool turns these into `--ffi-search-path`, `--allow-dload sdl` and `--dload-trusted sdl`. A `[[package.native]]` row with `sha256` under the `sdl` package in `coil.lock` gives `--dload-pin sdl=SHA256` instead of `trusted = true`.

## Lifecycle

- Call `init()` once (or let `create` / `create_vulkan` init).
- Prefer `let win = create(...)?;` so `Window` is dropped on failure paths.
- `Window.drop` destroys the SDL window, renderer, and texture. It does **not** destroy a `VkSurfaceKHR` created via `vulkan_create_surface`.
- Call `quit()` when finished with SDL.
