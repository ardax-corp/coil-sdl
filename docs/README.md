# coil-sdl docs

- [API](api.md) — `init` / `create` / `poll` / `present_rgba` / `set_title` / Vulkan WSI
- [SIMD kernels](simd.md) — tiled Mandelbrot (`use simd::{…}`, same `libsdl`)
- [Consuming in a project](consume.md) — sibling checkout and `coil.lock`

Native code lives in `native/` (`libsdl`). The Coil facade is `src/sdl.hy` (`extern "sdl"`). SIMD kernels are `src/simd.hy` + `native/simd/` on the same dload. This is not a coil-lang HostInvoke and not a full Vulkan API. `create_vulkan` only exposes SDL WSI for coil-vulkan.
