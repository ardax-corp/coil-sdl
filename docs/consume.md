# Consuming coil-sdl

Package name is `sdl`. Put this package's `src/` on `[module] roots` and `use sdl::{…}` resolves here. `extern "sdl"` in `src/sdl.hy` already loads the native library with `dload("sdl")`. Application code does not call `dload`.

Spool will own Coil-to-Coil deps once a public CLI can resolve git tags ([COI-219](https://linear.app/ardax/issue/COI-219)). Until then `{ git }` parses and the pin is `coil.lock`. Native `.so` / `.dylib` / `.dll` stay on `[ffi] search_paths` until [COI-60](https://linear.app/ardax/issue/COI-60).

## Sibling checkout

This is the working path. Clone this repo next to your project. In the consumer `coil.toml`:

```toml
[module]
roots = ["./src", "../coil-sdl/src"]

[ffi]
search_paths = ["../coil-sdl/native"]
```

`[dependencies] sdl = { path = "../coil-sdl" }` is optional spool metadata. The compiler does not follow path deps for discovery. `roots` is what loads `src/sdl.hy`.

Build the native library from this package root (needs SDL2 headers + lib):

```bash
make
# or: make -C native
```

That writes `native/libsdl.so` (`.dylib` / `.dll` on other platforms). `dload("sdl")` finds it on `search_paths`.

Then:

```coil
use sdl::{init, create};

init()?;
let win = create("hi", 640, 480)?;
win.clear(0, 0, 0, 255)?;
win.present()?;
```

Function list and errors are in [api.md](api.md).

Run the consumer with `--allow-dload sdl`. `dload` also needs a pin or a trusted stem: spool passes it from `coil.lock` (`[[package.native]] sha256`) or a `trusted = true` dependency; running `coil` directly, pass `--dload-pin sdl=SHA256` or `--dload-trusted sdl` (`make test` pins the library it builds).

Visible windows need a display server. In CI or when `DISPLAY` is unset on Linux, the native layer selects the dummy video driver. Force it with `use_dummy()` before `init()`, or `SDL_VIDEODRIVER=dummy`.

[coil-vulkan](https://github.com/ardax-corp/coil-vulkan) should call `create_vulkan` and the `vulkan_*` methods (or the matching C ABI) so this package keeps the window while Vulkan owns the instance and swapchain.

## Git dep and coil.lock

`{ git }` is the parseable form. `version` and `rev` are optional schema, stored only. They are not a resolved tag. Do not run `spool add`. There is no public spool CLI.

Parseable example:

```toml
[dependencies]
sdl = { git = "https://github.com/ardax-corp/coil-sdl.git" }

[module]
roots = ["./src", "./.spool/deps/sdl/src"]

[ffi]
search_paths = ["./.spool/deps/sdl/native"]
```

This repo has no tags until [COI-219](https://linear.app/ardax/issue/COI-219). The pin is `coil.lock` `rev` + `content_hash`. Omit `tag`. Use sibling checkout until spool materializes `.spool/deps`.

`coil.lock`:

```
# spool lockfile v1
[[package]]
name = 'sdl'
git = 'https://github.com/ardax-corp/coil-sdl.git'
rev = '<commit SHA>'
content_hash = '<tree SHA>'
```

`rev` is the commit. `content_hash` is that commit's git tree. After checkout:

```bash
git rev-parse HEAD
git rev-parse 'HEAD^{tree}'
```

The compiler does not read `coil.lock` for module discovery. Check out that `rev` and point `[module] roots` at its `src/`. Native libs stay on `[ffi] search_paths` until [COI-60](https://linear.app/ardax/issue/COI-60). Runtime `dload` still needs `--dload-pin sdl=SHA256` or `--dload-trusted sdl` (spool derives them from `coil.lock` / `trusted = true`).

## Lifecycle

- Call `init()` once (or let `create` / `create_vulkan` init).
- Prefer `let win = create(...)?;` so `Window` is dropped on failure paths.
- `Window.drop` destroys the SDL window, renderer, and texture. It does **not** destroy a `VkSurfaceKHR` created via `vulkan_create_surface`.
- Call `quit()` when finished with SDL.
