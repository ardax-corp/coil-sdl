# SDL3: `sdl3::…`

Direct bindings to libSDL3: Coil `extern "SDL3"` declarations called as they
are, with no C shim and nothing to build in `native/`. The SDL2 shim stays
as `sdl2::…` (and under its old name `sdl::…`), so both can be used side by
side while code moves over.

| Module | What |
|---|---|
| `sdl3::app` | `Sdl`: init/quit, errors, hints, version, environment, time, CPU and RAM, base and pref paths, message boxes, `sdl_function` |
| `sdl3::video` | `Window`, `Display`, `DisplayMode`, `Size`, `Rect`, `WINDOW_*` flags |
| `sdl3::events` | `Event`, `Events` (poll, wait, push, register, decode/encode), event type constants |
| `sdl3::input` | `Keyboard`, `Mouse`, `MouseState`, `Cursor`, `Clipboard`, `KMOD_*`, `BUTTON_*`, `CURSOR_*` |
| `sdl3::gamepad` | `Gamepad`, `BUTTON_*`, `AXIS_*` |
| `sdl3::vulkan` | `Vulkan`: instance extensions, `create_surface`, `destroy_surface`, the loader |
| `sdl3::audio` | `AudioStream`, `AudioSpec`, `AUDIO_*` |
| `sdl3::sys` | the raw declarations and the helpers that read C memory |

```coil
use sdl3::app::{Sdl, INIT_VIDEO, INIT_GAMEPAD};
use sdl3::video::{Window, WINDOW_VULKAN, WINDOW_RESIZABLE};
use sdl3::events::{Events, Event, WINDOW_PIXEL_SIZE_CHANGED};
use sdl3::vulkan::Vulkan;

Sdl::init(INIT_VIDEO | INIT_GAMEPAD)?;
let win = Window::create("My Game", 1280, 720, WINDOW_VULKAN | WINDOW_RESIZABLE)?;
let exts = Vulkan::instance_extensions()?;      // enable these on the VkInstance
let surface = Vulkan::create_surface(win.ptr, instance)?;
let running = true;
while running {
    let more = true;
    while more {
        match Events::poll() {
            Option::None => { more = false; },
            Option::Some(Event::Quit) => { running = false; },
            Option::Some(Event::KeyDown(w, scancode, key, mods, repeat)) => { /* ... */ },
            Option::Some(Event::Window(kind, w, a, b)) => { /* WINDOW_PIXEL_SIZE_CHANGED: a x b */ },
            default => {},
        };
    }
    // draw
}
```

## Conventions

- Every function hangs off a type (`Sdl::init`, `Events::poll`,
  `Keyboard::held`), so names never clash between modules.
- Failures are `Result<_, string>` carrying `SDL_GetError()`.
- C pointers are `int`s: `Window.ptr`, `Gamepad.ptr`, `AudioStream.ptr`,
  VkInstance and VkSurfaceKHR. That is what native code takes.
- Windows, gamepads, cursors and audio streams close in `close()` or their
  finalizer.
- Events name windows by id (`Window::id`, `Window::from_id`) and gamepads by
  joystick id; mouse positions are floats in window coordinates, as in SDL3.
- `Events::push` takes every event but text and drops (SDL would not own
  their strings); carry those in a `User` event of your own
  (`Events::register`).

## Native code calling SDL

Native code that needs SDL on its own thread (an audio mixer feeding a
stream, a renderer creating its surface) does not link SDL: it takes the
pointer (`AudioStream.ptr`, `Window.ptr`) and the function's address from
`Sdl::sdl_function("SDL_PutAudioStreamData")`, which is the same function
these bindings call.

## Running

Coil loads the library itself, so grant it:

```bash
coil --allow-dload SDL3 --dload-trusted SDL3 --ffi-search-path /path/to/sdl3/lib app.coil
```

`coil package` links `libSDL3.so.0` by name; the executable looks for it
beside itself, in its `lib/` and on the system path (RUNPATH
`$ORIGIN:$ORIGIN/lib`), so a release ships `lib/libSDL3.so.0`.

`make sdl3` builds the pinned SDL3 release into `build/sdl3` (cmake and
ninja; the X11/Wayland/PulseAudio/ALSA development files for the back ends
it should load). `make test-sdl3` runs `tests/sdl3` on the dummy video and
audio drivers; `make layout-check` compiles `native/sdl3_layout.c`, which
checks every struct offset and constant `src/sdl3` hard-codes against the
SDL3 headers.

Needs SDL 3.2 or later and a 64-bit little-endian target.

## Known SDL issue

`SDL_Vulkan_GetInstanceExtensions` crashes on the dummy video driver in
SDL 3.4.22; `Vulkan::instance_extensions` returns an error there instead.
