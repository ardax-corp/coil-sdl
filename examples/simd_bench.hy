use env::{var};
use io::{stdout, write};
use string::{format, to_bytes};
use clock::{mono_nanos};
use simd::{backend_name, mandel_fill_ns, mode_scalar, mode_auto};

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

fn log_line(string s) {
    write(stdout(), to_bytes(s));
}

fn fill_mandel_coil(int w, int h, int view, int max_iter) {
    let zoom = 1.0 + (view as float) * (1.0 / 100.0);
    let span_x = 3.4 / zoom;
    let span_y = 2.4 / zoom;
    let cx0 = -0.55 + (view as float) * (1.0 / 1000.0);
    let y = 0;
    let acc = 0;
    while y < h {
        let x = 0;
        while x < w {
            let cx = cx0 + ((x as float) / (w as float) - 0.5) * span_x;
            let cy = ((y as float) / (h as float) - 0.5) * span_y;
            let zx = 0.0;
            let zy = 0.0;
            let i = 0;
            while i < max_iter {
                let xx = zx * zx - zy * zy + cx;
                zy = 2.0 * zx * zy + cy;
                zx = xx;
                if zx * zx + zy * zy > 4.0 {
                    break;
                }
                i = i + 1;
            }
            acc = acc + i;
            x = x + 1;
        }
        y = y + 1;
    }
    if acc < 0 {
        log_line("acc\n");
    }
}

fn must_ns(Result r) -> int {
    return match r {
        Result::Ok(v) => v,
        Result::Err(_) => panic "fill_ns",
    };
}

fn report(string path, int w, int h, int iters, int reps, int ns) {
    if ns <= 0 {
        log_line(format("%s failed\n", path));
        return;
    }
    let ns_fill = ns / reps;
    let pix = w * h * reps;
    let mpix_tenths = (pix * 10000) / ns;
    let whole = mpix_tenths / 10;
    let frac = mpix_tenths % 10;
    log_line(format("%s %ix%i iter=%i reps=%i ns/fill=%i mpix/s=%i.%i\n", path, w, h, iters, reps, ns_fill, whole, frac));
}

fn main() {
    let ci = is_ci();
    let w = 160;
    let h = 120;
    let iters = 24;
    let coil_reps = 2;
    let native_reps = 40;
    if ci {
        w = 48;
        h = 32;
        iters = 16;
        coil_reps = 1;
        native_reps = 4;
    }
    w = env_int("COIL_SDL_BENCH_WIDTH", w);
    h = env_int("COIL_SDL_BENCH_HEIGHT", h);
    iters = env_int("COIL_SDL_MANDEL_ITERS", iters);
    coil_reps = env_int("COIL_SDL_BENCH_COIL_REPS", coil_reps);
    native_reps = env_int("COIL_SDL_BENCH_NATIVE_REPS", native_reps);

    let backend = backend_name();
    log_line(format("simd_bench backend=%s size=%ix%i iter=%i\n", backend, w, h, iters));

    fill_mandel_coil(w, h, 0, iters);
    let t0 = mono_nanos();
    let r = 0;
    while r < coil_reps {
        fill_mandel_coil(w, h, 0, iters);
        r = r + 1;
    }
    let coil_ns = mono_nanos() - t0;
    report("coil-scalar", w, h, iters, coil_reps, coil_ns);

    let ns_sc = must_ns(mandel_fill_ns(w, h, 0, iters, mode_scalar(), native_reps));
    report("native-scalar", w, h, iters, native_reps, ns_sc);

    let ns_sm = must_ns(mandel_fill_ns(w, h, 0, iters, mode_auto(), native_reps));
    report("native-simd", w, h, iters, native_reps, ns_sm);

    log_line(format("%s", "ok\n"));
}
