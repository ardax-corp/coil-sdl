use sdl::{Window, Event, create, init, quit, use_dummy, ticks_ms};
use simd::{present_mandel, backend_name, mode_auto, mode_scalar};
use clock::{mono_nanos};
use env::{var};
use io::{stdout, write};
use string::{format, to_bytes};

fn must_unit(Result r) {
    match r {
        Result::Ok(_) => {},
        Result::Err(_) => panic "expected Ok",
    };
}

fn must_win(Result r) -> Window {
    return match r {
        Result::Ok(v) => v,
        Result::Err(_) => panic "window",
    };
}

fn parse_digits(string s) -> int {
    let bs = to_bytes(s);
    let n = 0;
    let i = 0;
    let any = false;
    while i < bs.len() {
        let c = bs[i] as int;
        if c < 48 || c > 57 {
            return 0;
        }
        n = n * 10 + (c - 48);
        any = true;
        i = i + 1;
    }
    if any {
        return n;
    }
    return 0;
}

fn env_int(string key, int fallback) -> int {
    return match var(key) {
        Result::Ok(s) => {
            let n = parse_digits(s);
            if n > 0 {
                return n;
            }
            return fallback;
        },
        Result::Err(_) => fallback,
    };
}

fn is_ci() -> bool {
    return match var("CI") {
        Result::Ok(_) => true,
        Result::Err(_) => false,
    };
}

fn use_scalar() -> bool {
    return match var("COIL_SDL_SIMD_SCALAR") {
        Result::Ok(_) => true,
        Result::Err(_) => false,
    };
}

fn is_quit_event(Event ev) -> bool {
    return match ev {
        Event::Quit => true,
        Event::KeyDown(code) => code == 41 || code == 20,
        default => false,
    };
}

fn drain_quit(Window win) -> bool {
    let n = 0;
    while n < 16 {
        match win.poll() {
            Result::Ok(ev) => {
                if is_quit_event(ev) {
                    return true;
                }
                match ev {
                    Event::None => {
                        return false;
                    },
                    default => {},
                };
            },
            Result::Err(_) => {
                return true;
            },
        };
        n = n + 1;
    }
    return false;
}

fn fps_tenths(int frames, int dt_ms) -> int {
    if dt_ms <= 0 {
        return 0;
    }
    return (frames * 10000) / dt_ms;
}

fn fps_text(int frames, int dt_ms) -> string {
    let t = fps_tenths(frames, dt_ms);
    let whole = t / 10;
    let frac = t % 10;
    if frac < 0 {
        frac = 0 - frac;
    }
    return format("%i.%i", whole, frac);
}

fn log_line(string s) {
    write(stdout(), to_bytes(s));
}

fn report_fps(Window win, int frames, int avg_ms, int last_ms, string backend) {
    let avg = fps_text(frames, avg_ms);
    let last = fps_text(1, last_ms);
    log_line(format("fps avg=%s last=%s frame=%i backend=%s\n", avg, last, frames, backend));
    match win.set_title(format("coil-sdl simd-mandel  %s fps", avg)) {
        Result::Ok(_) => {},
        Result::Err(_) => {},
    };
}

fn main() {
    let ci = is_ci();
    if ci {
        must_unit(use_dummy());
    }
    must_unit(init());

    let w = 640;
    let h = 480;
    let bw = 320;
    let bh = 240;
    let max_frames = 180;
    let max_ms = 8000;
    let max_iter = 48;
    if ci {
        w = 96;
        h = 64;
        bw = 96;
        bh = 64;
        max_frames = 8;
        max_ms = 2000;
        max_iter = 24;
    }
    w = env_int("COIL_SDL_WIDTH", w);
    h = env_int("COIL_SDL_HEIGHT", h);
    bw = env_int("COIL_SDL_BUF_WIDTH", bw);
    bh = env_int("COIL_SDL_BUF_HEIGHT", bh);
    max_frames = env_int("COIL_SDL_FRAMES", max_frames);
    max_iter = env_int("COIL_SDL_MANDEL_ITERS", max_iter);
    let seconds = env_int("COIL_SDL_SECONDS", 0);
    if seconds > 0 {
        max_ms = seconds * 1000;
    }

    let mode = mode_auto();
    let kind = "simd";
    if use_scalar() {
        mode = mode_scalar();
        kind = "scalar";
    }
    let backend = backend_name();

    let win = must_win(create("coil-sdl simd-mandel", w, h));
    must_unit(win.set_vsync(false));

    log_line(format("simd_mandel win=%ix%i blit=%ix%i\n", w, h, bw, bh));
    log_line(format("frames=%i iter=%i mode=%s backend=%s\n", max_frames, max_iter, kind, backend));

    let t0_ns = mono_nanos();
    let t0_ms = ticks_ms();
    let last_ms = t0_ms;
    let last_report_ms = t0_ms;
    let frames = 0;
    let last_dt_ms = 0;
    while frames < max_frames {
        if drain_quit(win) {
            break;
        }
        let now_ms = ticks_ms();
        if now_ms - t0_ms >= max_ms {
            break;
        }
        let view = frames / 3;
        must_unit(present_mandel(win, bw, bh, view, max_iter, mode));
        now_ms = ticks_ms();
        last_dt_ms = now_ms - last_ms;
        last_ms = now_ms;
        frames = frames + 1;
        if now_ms - last_report_ms >= 1000 {
            report_fps(win, frames, now_ms - t0_ms, last_dt_ms, backend);
            last_report_ms = now_ms;
        }
    }

    let elapsed_ms = ticks_ms() - t0_ms;
    let elapsed_ns = mono_nanos() - t0_ns;
    if elapsed_ns > 0 {
        let from_ns = elapsed_ns / 1000000;
        if from_ns > 0 {
            elapsed_ms = from_ns;
        }
    }
    report_fps(win, frames, elapsed_ms, last_dt_ms, backend);
    log_line(format("elapsed_ms=%i ticks_ms=%i\n", elapsed_ms, ticks_ms()));

    win.drop();
    quit();
    log_line(format("%s", "ok\n"));
}
