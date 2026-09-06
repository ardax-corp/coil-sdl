use sdl::{create, init, quit, use_dummy, Event, ticks_ms};
use env::{var};
use io::{stdout};
use io::sync::{write_all};
use string::{format, to_bytes};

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
            return ((i * 8) % 256) as byte;
        }
        i = i + 1;
    }
    return 0 as byte;
}

fn main() {
    match var("CI") {
        Option::Some(_) => {
            match use_dummy() {
                Result::Ok(_) => {},
                Result::Err(_) => panic "dummy",
            };
        },
        Option::None => {},
    };
    match init() {
        Result::Ok(_) => {},
        Result::Err(_) => panic "init",
    };
    let w = 96;
    let h = 64;
    let win = match create("coil-sdl mandelbrot", w, h) {
        Result::Ok(v) => v,
        Result::Err(_) => panic "window",
    };
    let px: Vec<byte> = Vec::new();
    let y = 0;
    while y < h {
        let x = 0;
        while x < w {
            let c = mandel_byte(x, y, w, h);
            px.push(c);
            px.push((c as int / 2) as byte);
            px.push(32 as byte);
            px.push(255 as byte);
            x = x + 1;
        }
        y = y + 1;
    }
    match win.present_rgba(px, w, h) {
        Result::Ok(_) => {},
        Result::Err(_) => panic "present_rgba",
    };
    let start = ticks_ms();
    while ticks_ms() - start < 80 {
        match win.poll() {
            Result::Ok(ev) => match ev {
                Event::Quit => {
                    break;
                },
                default => {},
            },
            Result::Err(_) => {
                break;
            },
        };
    }
    win.drop();
    quit();
    write_all(stdout(), to_bytes(format("%s", "ok\n")));
}
