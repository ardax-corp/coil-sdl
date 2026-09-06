use sdl::{Window, Event, create, init, quit, use_dummy};
use clock::{sleep_ms};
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

fn drain_quit(Window win) -> bool {
    let n = 0;
    while n < 16 {
        match win.poll() {
            Result::Ok(ev) => {
                if is_quit(ev) {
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

fn main() {
    match var("CI") {
        Result::Ok(_) => {
            must_unit(use_dummy());
        },
        Result::Err(_) => {},
    };
    must_unit(init());
    let win = must_win(create("coil-sdl clear", 320, 240));
    must_unit(win.set_vsync(false));
    let frames = 0;
    while frames < 8 {
        if drain_quit(win) {
            break;
        }
        let g = (frames * 20) % 256;
        must_unit(win.clear(32, g, 96, 255));
        must_unit(win.present());
        sleep_ms(16);
        frames = frames + 1;
    }
    win.drop();
    quit();
    write(stdout(), to_bytes(format("%s", "ok\n")));
}
