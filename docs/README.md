# coil-sdl docs

- [API](api.md) — `init` / `create` / `poll` / `present_rgba` / `set_title` / Vulkan WSI
- [Consuming in a project](consume.md) — sibling checkout and `coil.lock`

Native code lives in `native/` (`libsdl`). The Coil facade is `src/sdl.hy` (`extern "sdl"`). This is not a coil-lang HostInvoke and not a full Vulkan API. `create_vulkan` only exposes SDL WSI for coil-vulkan.
