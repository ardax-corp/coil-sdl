// Userland SDL2 present/blit + thin Vulkan WSI — FFI shim over native/libsdl.

extern "sdl" {
    fn coil_sdl_init() -> int;
    fn coil_sdl_quit();
    fn coil_sdl_setenv(string key, string val) -> int;
    fn coil_sdl_video_driver() -> string;
    fn coil_sdl_last_error() -> string;
    fn coil_sdl_window_new(string title, int w, int h) -> int;
    fn coil_sdl_window_new_vulkan(string title, int w, int h) -> int;
    fn coil_sdl_window_free(int handle);
    fn coil_sdl_window_width(int handle) -> int;
    fn coil_sdl_window_height(int handle) -> int;
    fn coil_sdl_window_is_vulkan(int handle) -> int;
    fn coil_sdl_set_vsync(int handle, int enabled) -> int;
    fn coil_sdl_set_title(int handle, string title) -> int;
    fn coil_sdl_clear(int handle, int r, int g, int b, int a) -> int;
    fn coil_sdl_present(int handle) -> int;
    fn coil_sdl_present_rgba(int handle, [byte] pixels, int n, int w, int h) -> int;
    fn coil_sdl_rgba_begin(int handle, int w, int h) -> int;
    fn coil_sdl_rgba_push(int handle, int r, int g, int b, int a) -> int;
    fn coil_sdl_rgba_push_n(int handle, [byte] channels, int n) -> int;
    fn coil_sdl_rgba_finish(int handle) -> int;
    fn coil_sdl_vulkan_ext_count(int handle) -> int;
    fn coil_sdl_vulkan_ext_at(int handle, int index) -> string;
    fn coil_sdl_vulkan_create_surface(int handle, int vk_instance) -> int;
    fn coil_sdl_poll(int handle) -> int;
    fn coil_sdl_event_code() -> int;
    fn coil_sdl_event_x() -> int;
    fn coil_sdl_event_y() -> int;
    fn coil_sdl_event_button() -> int;
    fn coil_sdl_ticks_ms() -> int;
}

enum SdlError {
    Init,
    Window,
    Render,
    Invalid,
    Present,
    Vulkan,
}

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

class Window {
    pub handle: int,
}

// Coil FFI may deliver C int64 errors with only the low 32 bits set (e.g. -6 → 4294967290).
fn signed_rc(int rc) -> int {
    let lo = rc & 4294967295;
    if lo >= 2147483648 {
        return lo - 4294967296;
    }
    return lo;
}

fn err_from_code(int code) -> SdlError {
    let n = signed_rc(code);
    if n == -1 {
        return SdlError::Init;
    }
    if n == -2 {
        return SdlError::Window;
    }
    if n == -3 {
        return SdlError::Render;
    }
    if n == -5 {
        return SdlError::Present;
    }
    if n == -6 {
        return SdlError::Vulkan;
    }
    return SdlError::Invalid;
}

fn check_rc(int rc) -> Result<(), SdlError> {
    let n = signed_rc(rc);
    if n < 0 {
        raise err_from_code(n);
    }
    return ();
}

fn last_error() -> string {
    return coil_sdl_last_error();
}

fn video_driver() -> string {
    return coil_sdl_video_driver();
}

fn setenv(string key, string val) -> Result<(), SdlError> {
    check_rc(coil_sdl_setenv(key, val))?;
    return ();
}

fn use_dummy() -> Result<(), SdlError> {
    setenv("SDL_VIDEODRIVER", "dummy")?;
    return ();
}

fn init() -> Result<(), SdlError> {
    check_rc(coil_sdl_init())?;
    return ();
}

fn quit() {
    coil_sdl_quit();
}

fn ticks_ms() -> int {
    return coil_sdl_ticks_ms();
}

fn create(string title, int w, int h) -> Result<Window, SdlError> {
    let hnd = coil_sdl_window_new(title, w, h);
    if hnd == 0 {
        raise SdlError::Window;
    }
    return new Window(hnd);
}

fn create_vulkan(string title, int w, int h) -> Result<Window, SdlError> {
    let hnd = coil_sdl_window_new_vulkan(title, w, h);
    if hnd == 0 {
        raise SdlError::Window;
    }
    return new Window(hnd);
}

fn event_from_kind(int kind) -> Event {
    if kind == 1 {
        return Event::Quit;
    }
    if kind == 2 {
        return Event::KeyDown(coil_sdl_event_code());
    }
    if kind == 3 {
        return Event::KeyUp(coil_sdl_event_code());
    }
    if kind == 4 {
        return Event::MouseMove(coil_sdl_event_x(), coil_sdl_event_y());
    }
    if kind == 5 {
        return Event::MouseDown(coil_sdl_event_x(), coil_sdl_event_y(), coil_sdl_event_button());
    }
    if kind == 6 {
        return Event::MouseUp(coil_sdl_event_x(), coil_sdl_event_y(), coil_sdl_event_button());
    }
    if kind == 7 {
        return Event::Other;
    }
    return Event::None;
}

impl Window {
    fn drop() {
        if self.handle != 0 {
            coil_sdl_window_free(self.handle);
            self.handle = 0;
        }
    }

    pub fn width() -> Result<int, SdlError> {
        if self.handle == 0 {
            raise SdlError::Invalid;
        }
        let w = signed_rc(coil_sdl_window_width(self.handle));
        if w < 0 {
            raise err_from_code(w);
        }
        return w;
    }

    pub fn height() -> Result<int, SdlError> {
        if self.handle == 0 {
            raise SdlError::Invalid;
        }
        let h = signed_rc(coil_sdl_window_height(self.handle));
        if h < 0 {
            raise err_from_code(h);
        }
        return h;
    }

    pub fn is_vulkan() -> Result<bool, SdlError> {
        if self.handle == 0 {
            raise SdlError::Invalid;
        }
        let flag = signed_rc(coil_sdl_window_is_vulkan(self.handle));
        if flag < 0 {
            raise err_from_code(flag);
        }
        return flag != 0;
    }

    pub fn set_title(string title) -> Result<(), SdlError> {
        if self.handle == 0 {
            raise SdlError::Invalid;
        }
        check_rc(coil_sdl_set_title(self.handle, title))?;
        return ();
    }

    pub fn set_vsync(bool enabled) -> Result<(), SdlError> {
        if self.handle == 0 {
            raise SdlError::Invalid;
        }
        let flag = 0;
        if enabled {
            flag = 1;
        }
        check_rc(coil_sdl_set_vsync(self.handle, flag))?;
        return ();
    }

    pub fn clear(int r, int g, int b, int a) -> Result<(), SdlError> {
        if self.handle == 0 {
            raise SdlError::Invalid;
        }
        check_rc(coil_sdl_clear(self.handle, r, g, b, a))?;
        return ();
    }

    pub fn present() -> Result<(), SdlError> {
        if self.handle == 0 {
            raise SdlError::Invalid;
        }
        check_rc(coil_sdl_present(self.handle))?;
        return ();
    }

    pub fn present_rgba(Vec<byte> pixels, int w, int h) -> Result<(), SdlError> {
        if self.handle == 0 {
            raise SdlError::Invalid;
        }
        let n = pixels.len();
        if n != w * h * 4 {
            raise SdlError::Invalid;
        }
        check_rc(coil_sdl_rgba_begin(self.handle, w, h))?;
        check_rc(coil_sdl_rgba_push_n(self.handle, pixels as [byte], n))?;
        check_rc(coil_sdl_rgba_finish(self.handle))?;
        return ();
    }

    pub fn vulkan_ext_count() -> Result<int, SdlError> {
        if self.handle == 0 {
            raise SdlError::Invalid;
        }
        let n = signed_rc(coil_sdl_vulkan_ext_count(self.handle));
        if n < 0 {
            raise err_from_code(n);
        }
        return n;
    }

    pub fn vulkan_ext_at(int index) -> Result<string, SdlError> {
        if self.handle == 0 {
            raise SdlError::Invalid;
        }
        let name = coil_sdl_vulkan_ext_at(self.handle, index);
        if name == "" {
            raise SdlError::Vulkan;
        }
        return name;
    }

    pub fn vulkan_create_surface(int vk_instance) -> Result<int, SdlError> {
        if self.handle == 0 {
            raise SdlError::Invalid;
        }
        let surface = coil_sdl_vulkan_create_surface(self.handle, vk_instance);
        if surface == 0 {
            raise SdlError::Vulkan;
        }
        return surface;
    }

    pub fn poll() -> Result<Event, SdlError> {
        if self.handle == 0 {
            raise SdlError::Invalid;
        }
        let kind = signed_rc(coil_sdl_poll(self.handle));
        if kind < 0 {
            raise err_from_code(kind);
        }
        return event_from_kind(kind);
    }
}
