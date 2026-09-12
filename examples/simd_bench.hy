use env::{var};
use io::{stdout, write};
use string::{format, to_bytes};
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

fn log_line(string s) {
    write(stdout(), to_bytes(s));
}

fn must_ns(Result r) -> int {
    return match r {
        Result::Ok(v) => v,
        Result::Err(_) => panic "fill_ns",
    };
}

fn main() {
    let w = 160;
    let h = 120;
    let iters = 24;
    let reps = 40;
    match var("CI") {
        Result::Ok(_) => {
            w = 48;
            h = 32;
            iters = 16;
            reps = 4;
        },
        Result::Err(_) => {},
    };
    w = env_int("COIL_SDL_BENCH_WIDTH", w);
    h = env_int("COIL_SDL_BENCH_HEIGHT", h);
    iters = env_int("COIL_SDL_MANDEL_ITERS", iters);
    reps = env_int("COIL_SDL_BENCH_NATIVE_REPS", reps);

    log_line("simd_bench start\n");
    let backend = backend_name();
    log_line(format("backend=%s\n", backend));
    log_line(format("size=%ix%i iter=%i\n", w, h, iters));

    let ns_sc = must_ns(mandel_fill_ns(w, h, 0, iters, mode_scalar(), reps));
    log_line(format("native-scalar ns=%i\n", ns_sc));

    let ns_sm = must_ns(mandel_fill_ns(w, h, 0, iters, mode_auto(), reps));
    log_line(format("native-simd ns=%i\n", ns_sm));

    log_line("ok\n");
}
