# Consuming coil-sdl

Package name is `sdl`. Put this package's `src/` on `--root` and `use sdl::{…}` resolves here. `extern "sdl"` in `src/sdl.coil` already loads the native library with `dload("sdl")`. Application code does not call `dload`.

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
  --allow-dload sdl --dload-trusted sdl main.coil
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
roots = ["./src"]

[ffi]
search_paths = ["../coil-sdl/native"]
allow = ["sdl"]

[dependencies]
sdl = { git = "https://github.com/ardax-corp/coil-sdl.git", rev = "<commit SHA>", trusted = true }
```

spool turns these into `--ffi-search-path`, `--allow-dload sdl` and `--dload-trusted sdl`. A `[[package.native]]` row with `sha256` under the `sdl` package in `coil.lock` gives `--dload-pin sdl=SHA256` instead of `trusted = true`.

## Building for another target

`libsdl` is a C shim that links SDL2 as a shared library. A build for another target needs three things: a C compiler for that target (`zig cc -target …`, the same cross toolchain coil uses), SDL2's headers (any SDL2 2.x `include/SDL2`; they are the same on every target), and SDL2's link library for the target. The link library is only an import library or a `.so` / `.dylib` to link against: the program loads the real SDL2 from the target system at run time, or from beside the executable on Windows.

Set `PLATFORM` (`linux`, `linux-musl`, `macos` or `windows`): the Makefile otherwise picks the build machine's. `SDL_CFLAGS` and `SDL_LIBS` replace what `pkg-config sdl2` would give. For Windows from Linux:

```bash
SDL=SDL2-2.32.10/x86_64-w64-mingw32        # from SDL2-devel-2.32.10-mingw.tar.gz
make -C native artifact PLATFORM=windows CC="zig cc -target x86_64-windows-gnu" \
  SDL_CFLAGS="-I$SDL/include/SDL2" SDL_LIBS="$SDL/lib/libSDL2.dll.a"
```

| Target | SDL2 link library | Where it comes from | At run time |
|--------|-------------------|---------------------|-------------|
| `x86_64-pc-windows-gnu` | `libSDL2.dll.a` (import library) | [SDL2 release](https://github.com/libsdl-org/SDL/releases) `SDL2-devel-<version>-mingw.tar.gz`, `x86_64-w64-mingw32/lib/` | `SDL2.dll` (same archive, `bin/`) beside the executable |
| `aarch64-unknown-linux-gnu` | `libSDL2-2.0.so.0` | Debian / Ubuntu `libsdl2-2.0-0` for `arm64` (`dpkg-deb -x`), or a target sysroot | the target's `libsdl2-2.0-0` package |
| `x86_64-unknown-linux-musl` | `libSDL2-2.0.so.0` | Alpine `sdl2` (`apk fetch sdl2`, or build inside Alpine) | the target's `sdl2` package |
| `aarch64-apple-darwin` | `libSDL2-2.0.0.dylib` | the SDL2 macOS release (`SDL2.framework`) or Homebrew's `sdl2` | the same dylib, or `SDL2.framework` in the app bundle |
| `x86_64-apple-darwin` | `libSDL2-2.0.0.dylib` | the SDL2 macOS release (`SDL2.framework`) or Homebrew's `sdl2` | the same dylib, or `SDL2.framework` in the app bundle |
| `x86_64-unknown-linux-gnu` (host) | `libSDL2.so` | `libsdl2-dev` | `libsdl2-2.0-0` |

Pass the Windows import library by path, as above: `-lSDL2` with `-L…/lib` picks the static `libSDL2.a` next to it, which needs all of SDL2's own Windows dependencies and fails to link. On Linux, `-L<dir> -lSDL2` works once `<dir>/libSDL2.so` exists (link it to `libSDL2-2.0.so.0`); the built `libsdl.so` then needs `libSDL2-2.0.so.0`, as a native build does.

Checked from Linux x86-64 with zig 0.17: `x86_64-pc-windows-gnu` (a `libsdl.dll` importing `SDL2.dll`) and `aarch64-unknown-linux-gnu` (a `libsdl.so` needing `libSDL2-2.0.so.0`). The macOS row is untested.

Put the target's `libsdl` where the build for that target looks for natives: its `--ffi-search-path` and the `path` of the `sdl` `--ffi-native` row (`[[ffi.native]]` with spool).

## Lifecycle

- Call `init()` once (or let `create` / `create_vulkan` init).
- Prefer `let win = create(...)?;` so `Window` is dropped on failure paths.
- `Window.drop` destroys the SDL window, renderer, and texture. It does **not** destroy a `VkSurfaceKHR` created via `vulkan_create_surface`.
- Call `quit()` when finished with SDL.
