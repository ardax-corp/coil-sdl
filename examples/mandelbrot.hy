use sdl::{Window, Event, create, init, quit, use_dummy, ticks_ms};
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

fn is_quit(Event ev) -> bool {
    return match ev {
        Event::Quit => true,
        default => false,
    };
}

fn mandel_byte(int x, int y, int w, int h) -> byte {
    let cx = (x as float) / (w as float) * 3.0 - 2.1;
    let cy = (y as float) / (h as float) * 2.0 - 1.0;
    let zx = 0.0;
    let zy = 0.0;
    let i = 0;
    while i < 32 {
        let xx = zx * zx - zy * zy + cx;
        zy = 2.0 * zx * zy + cy;
        zx = xx;
        if zx * zx + zy * zy > 4.0 {
            let shade = (i * 8) % 256;
            return shade as byte;
        }
        i = i + 1;
    }
    return 0 as byte;
}

fn main() {
    match var("CI") {
        Result::Ok(_) => {
            must_unit(use_dummy());
        },
        Result::Err(_) => {},
    };
    must_unit(init());
    let w = 96;
    let h = 64;
    let win = must_win(create("coil-sdl mandelbrot", w, h));
    let px: Vec<byte> = Vec::new();
    let y = 0;
    while y < h {
        let x = 0;
        while x < w {
            let c = mandel_byte(x, y, w, h);
            let half = (c as int) / 2;
            px.push(c);
            px.push(half as byte);
            px.push(32 as byte);
            px.push(255 as byte);
            x = x + 1;
        }
        y = y + 1;
    }
    must_unit(win.present_rgba(px, w, h));
    let start = ticks_ms();
    while ticks_ms() - start < 80 {
        match win.poll() {
            Result::Ok(ev) => {
                if is_quit(ev) {
                    break;
                }
            },
            Result::Err(_) => {
                break;
            },
        };
    }
    win.drop();
    quit();
    write(stdout(), to_bytes(format("%s", "ok\n")));
}
