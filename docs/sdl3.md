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
- Handles are `int`s: `Window.ptr`, `Gamepad.ptr`, `AudioStream.ptr`,
  VkInstance and VkSurfaceKHR. That is what native code takes.
- Memory coil reads is typed: SDL's structs with a pointer in them
  (`SDL_DisplayMode`, the text, drop and other `SDL_Event` members) are
  `extern struct`s read through `ptr<T>`, and its arrays are `ptr<T>` read
  with `at(i)`, so their layout follows the target (4-byte pointers on
  wasm32). `Events::read(cell)` decodes an `SDL_Event` in C memory.
- Windows, gamepads, cursors and audio streams close in `close()` or their
  finalizer.
- Events name windows by id (`Window::id`, `Window::from_id`) and gamepads by
  joystick id; mouse positions are floats in window coordinates, as in SDL3.
- `Events::push` takes every event but text and drops (SDL would not own
  their strings); carry those in a `User` event of your own
  (`Events::register`).

## Audio from a Coil callback

SDL calls an audio stream's callback on its own audio thread whenever the
device wants more samples. A top-level Coil function can be that callback:
open the stream with `SDL_OpenAudioDeviceStreamFn`, the callback-typed
declaration of `SDL_OpenAudioDeviceStream`, and take it over with
`AudioStream::adopt`. Inside, `AudioStream::put_f32_into` puts `float32`
samples into the stream SDL passed, in place.

```coil
use sdl3::app::{Sdl, INIT_AUDIO};
use sdl3::audio::{AudioStream, AudioSpec, AUDIO_F32, DEFAULT_PLAYBACK};
use sdl3::sys::SDL_OpenAudioDeviceStreamFn;

static let block: Vec<float32> = silence(4096); // 4096 zeros, made once

#[realtime]
fn feed(int userdata, int stream, int additional, int total) {
    let n = AudioStream::amount(additional) / 4; // float32 samples wanted
    // ... mix up to n samples into `block` ...
    let _ = AudioStream::put_f32_into(stream, block, n);
}

fn start() -> Result<AudioStream, string> {
    Sdl::init_subsystem(INIT_AUDIO)?;
    let spec = new AudioSpec(AUDIO_F32, 2, 48000);
    let s = AudioStream::adopt(
        SDL_OpenAudioDeviceStreamFn(DEFAULT_PLAYBACK, spec.encode(), feed, 0),
        spec,
    )?;
    s.resume();
    return Result::Ok(s);
}
```

The callback runs on a Coil runtime of the audio thread's own, with its own
heap and copies of the program's statics as they were when the program first
called C. What it shares with the game thread goes through
`thread::Atomic`, `thread::SharedBuffer` or a `collections::ring::Ring`
(coil-stdlib); its buffers are statics made once. `#[realtime]` reports any
allocation, collection or blocking call the callback makes, and keeps
automatic cycle collection and auto-par off it. The callback must be a
top-level function: C keeps only a function pointer, so a closure or a
function passed in as a parameter cannot be one.

From the game thread instead, `put_f32(samples, n)` queues samples on an
open stream.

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

## In the browser

`coil package --target wasm32-unknown-emscripten` (coil's Emscripten
target) links SDL3 from Emscripten's port with `--link-arg -sUSE_SDL=3`
and writes a page that runs the program on its canvas. A `while` loop ends
each frame with `task::next_frame()`, which hands the frame back to the
browser. `examples/web/bounce.coil` is a square bouncing on the canvas; a
click moves it to the pointer and typed text is printed below:

```bash
coil package --allow-dload SDL3 --root src --target wasm32-unknown-emscripten \
    --link-arg -sUSE_SDL=3 -o bounce.html examples/web/bounce.coil
python3 -m http.server   # then open http://localhost:8000/bounce.html
```

emsdk must be on `PATH` (emcc links the module). wasm32 is a 32-bit target;
the structs `src/sdl3` reads are laid out for it (see Conventions), so
text, drop, mouse and key events read the same as on the desktop.

## Known SDL issue

`SDL_Vulkan_GetInstanceExtensions` crashes on the dummy video driver in
SDL 3.4.22; `Vulkan::instance_extensions` returns an error there instead.
