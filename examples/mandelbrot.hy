use sdl::{Window, Event, create, init, quit, use_dummy, ticks_ms};
use clock::{mono_nanos};
use env::{var};
use io::{stdout, write};
use string::{format, to_bytes};
use thread::{Thread, spawn, join};

// Scalar Coil Mandelbrot blit. Horizontal bands: each worker owns a private
// RGBA Vec (isolate heap / PortableValue copy on join), then the main thread
// copies disjoint rows into the present buffer. Event poll / present_rgba /
// FPS stay on the main thread. COIL_SDL_MANDEL_WORKERS (default 2; 1 = no spawn).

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

fn must_thread(Result r) -> Thread {
    return match r {
        Result::Ok(v) => v,
        Result::Err(_) => panic "thread",
    };
}

fn must_band(Result r) -> Vec<byte> {
    return match r {
        Result::Ok(v) => v,
        Result::Err(_) => panic "join",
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

fn parse_nonneg(string s) -> int {
    let bs = to_bytes(s);
    if bs.len() == 0 {
        return 0 - 1;
    }
    let n = 0;
    let i = 0;
    while i < bs.len() {
        let c = bs[i] as int;
        if c < 48 || c > 57 {
            return 0 - 1;
        }
        n = n * 10 + (c - 48);
        i = i + 1;
    }
    return n;
}

fn env_nonneg(string key, int fallback) -> int {
    return match var(key) {
        Result::Ok(s) => {
            let n = parse_nonneg(s);
            if n < 0 {
                return fallback;
            }
            return n;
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
                    Event::Other => {},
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

fn report_fps(Window win, int frames, int avg_ms, int last_ms) {
    let avg = fps_text(frames, avg_ms);
    let last = fps_text(1, last_ms);
    log_line(format("fps avg=%s last=%s frame=%i\n", avg, last, frames));
    match win.set_title(format("coil-sdl mandelbrot  %s fps", avg)) {
        Result::Ok(_) => {},
        Result::Err(_) => {},
    };
}

fn view_step(int frames, int hold) -> int {
    if hold <= 0 {
        return 0;
    }
    return frames / hold;
}

fn should_fill(bool have, int frames, int every, int view, int last_view) -> bool {
    if !have {
        return true;
    }
    if every <= 0 {
        return false;
    }
    if frames % every != 0 {
        return false;
    }
    return view != last_view;
}

fn alloc_rgba(int w, int h) -> Vec<byte> {
    let px: Vec<byte> = Vec::new();
    let n = w * h * 4;
    let i = 0;
    while i < n {
        px.push(0 as byte);
        i = i + 1;
    }
    return px;
}

fn clamp_workers(int n, int h) -> int {
    if n < 1 {
        return 1;
    }
    if n > h {
        return h;
    }
    if n > 32 {
        return 32;
    }
    return n;
}

fn band_y(int i, int h, int workers) -> int {
    return (i * h) / workers;
}

fn blit_band(Vec<byte> dst, Vec<byte> src, int w, int y0, int band_h) {
    let n = band_h * w * 4;
    let base = y0 * w * 4;
    let i = 0;
    while i < n {
        dst[base + i] = src[i];
        i = i + 1;
    }
}

fn fill_rows(Vec<byte> px, int w, int h, int view, int y0, int y1, int dest_y0) {
    let zoom = 1.0 + (view as float) * (1.0 / 100.0);
    let span_x = 3.4 / zoom;
    let span_y = 2.4 / zoom;
    let cx0 = -0.55 + (view as float) * (1.0 / 1000.0);
    let y = y0;
    while y < y1 {
        let x = 0;
        while x < w {
            let cx = cx0 + ((x as float) / (w as float) - 0.5) * span_x;
            let cy = ((y as float) / (h as float) - 0.5) * span_y;
            let zx = 0.0;
            let zy = 0.0;
            let i = 0;
            let escaped = false;
            while i < 24 {
                let xx = zx * zx - zy * zy + cx;
                zy = 2.0 * zx * zy + cy;
                zx = xx;
                if zx * zx + zy * zy > 4.0 {
                    escaped = true;
                    break;
                }
                i = i + 1;
            }
            let off = ((y - dest_y0) * w + x) * 4;
            if escaped {
                let r = (i * 9) % 256;
                let g = (i * 5) % 256;
                px[off] = r as byte;
                px[off + 1] = g as byte;
                px[off + 2] = 48 as byte;
                px[off + 3] = 255 as byte;
            } else {
                px[off] = 0 as byte;
                px[off + 1] = 0 as byte;
                px[off + 2] = 16 as byte;
                px[off + 3] = 255 as byte;
            }
            x = x + 1;
        }
        y = y + 1;
    }
}

fn fill_band((int, int, int, int, int) job) -> Vec<byte> {
    let w = job[0];
    let h = job[1];
    let view = job[2];
    let y0 = job[3];
    let y1 = job[4];
    let band = alloc_rgba(w, y1 - y0);
    fill_rows(band, w, h, view, y0, y1, y0);
    return band;
}

fn fill_mandel(Vec<byte> px, int w, int h, int view, int workers) {
    if workers <= 1 {
        fill_rows(px, w, h, view, 0, h, 0);
        return;
    }
    let jobs: Vec<Thread> = Vec::new();
    let y0s: Vec<int> = Vec::new();
    let y1s: Vec<int> = Vec::new();
    let i = 0;
    while i < workers {
        let y0 = band_y(i, h, workers);
        let y1 = band_y(i + 1, h, workers);
        if y1 > y0 {
            jobs.push(must_thread(spawn(fill_band, (w, h, view, y0, y1))));
            y0s.push(y0);
            y1s.push(y1);
        }
        i = i + 1;
    }
    let j = 0;
    while j < jobs.len() {
        let band = must_band(join(jobs[j]));
        blit_band(px, band, w, y0s[j], y1s[j] - y0s[j]);
        j = j + 1;
    }
}

fn main() {
    let ci = is_ci();
    if ci {
        must_unit(use_dummy());
    }
    must_unit(init());

    let w = 640;
    let h = 480;
    let bw = 160;
    let bh = 120;
    let max_frames = 180;
    let max_ms = 8000;
    if ci {
        w = 96;
        h = 64;
        bw = 96;
        bh = 64;
        max_frames = 8;
        max_ms = 2000;
    }
    w = env_int("COIL_SDL_WIDTH", w);
    h = env_int("COIL_SDL_HEIGHT", h);
    bw = env_int("COIL_SDL_BUF_WIDTH", bw);
    bh = env_int("COIL_SDL_BUF_HEIGHT", bh);
    max_frames = env_int("COIL_SDL_FRAMES", max_frames);
    let seconds = env_int("COIL_SDL_SECONDS", 0);
    if seconds > 0 {
        max_ms = seconds * 1000;
    }
    let every = env_nonneg("COIL_SDL_MANDEL_EVERY", 1);
    let hold = env_nonneg("COIL_SDL_MANDEL_HOLD", 3);
    let workers = clamp_workers(env_int("COIL_SDL_MANDEL_WORKERS", 2), bh);

    let win = must_win(create("coil-sdl mandelbrot", w, h));
    must_unit(win.set_vsync(false));

    let px = alloc_rgba(bw, bh);

    log_line(format("mandelbrot win=%ix%i blit=%ix%i frames=%i vsync=off every=%i hold=%i workers=%i\n", w, h, bw, bh, max_frames, every, hold, workers));

    let t0_ns = mono_nanos();
    let t0_ms = ticks_ms();
    let last_ms = t0_ms;
    let last_report_ms = t0_ms;
    let frames = 0;
    let fills = 0;
    let fill_ns = 0;
    let last_dt_ms = 0;
    let have_px = false;
    let last_view = 0 - 1;
    while frames < max_frames {
        if drain_quit(win) {
            break;
        }
        let now_ms = ticks_ms();
        if now_ms - t0_ms >= max_ms {
            break;
        }
        let view = view_step(frames, hold);
        if should_fill(have_px, frames, every, view, last_view) {
            let fill_t0 = mono_nanos();
            fill_mandel(px, bw, bh, view, workers);
            fill_ns = fill_ns + (mono_nanos() - fill_t0);
            last_view = view;
            have_px = true;
            fills = fills + 1;
        }
        must_unit(win.present_rgba(px, bw, bh));
        now_ms = ticks_ms();
        last_dt_ms = now_ms - last_ms;
        last_ms = now_ms;
        frames = frames + 1;
        if now_ms - last_report_ms >= 1000 {
            report_fps(win, frames, now_ms - t0_ms, last_dt_ms);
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
    report_fps(win, frames, elapsed_ms, last_dt_ms);
    let fill_ms = 0;
    if fill_ns > 0 {
        fill_ms = fill_ns / 1000000;
    }
    log_line(format("elapsed_ms=%i ticks_ms=%i fills=%i fill_ms=%i workers=%i\n", elapsed_ms, ticks_ms(), fills, fill_ms, workers));

    win.drop();
    quit();
    log_line(format("%s", "ok\n"));
}
