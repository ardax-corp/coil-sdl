use sdl::{create, init, quit, use_dummy, Event};
use clock::{sleep_ms};
use env::{var};
use io::{stdout};
use io::sync::{write_all};
use string::{format, to_bytes};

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
    let win = match create("coil-sdl clear", 320, 240) {
        Result::Ok(w) => w,
        Result::Err(_) => panic "window",
    };
    match win.set_vsync(true) {
        Result::Ok(_) => {},
        Result::Err(_) => {},
    };
    let frames = 0;
    while frames < 8 {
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
        let g = (frames * 20) % 256;
        match win.clear(32, g, 96, 255) {
            Result::Ok(_) => {},
            Result::Err(_) => panic "clear",
        };
        match win.present() {
            Result::Ok(_) => {},
            Result::Err(_) => panic "present",
        };
        sleep_ms(16);
        frames = frames + 1;
    }
    win.drop();
    quit();
    write_all(stdout(), to_bytes(format("%s", "ok\n")));
}
