use tests::assert;
use sdl::{Window, SdlError, Event, init, quit, create, create_vulkan, use_dummy, last_error, video_driver, ticks_ms};

fn must_win(Result r) -> Window {
    return match r {
        Result::Ok(v) => v,
        Result::Err(_) => panic "expected Window",
    };
}

fn must_unit(Result r) {
    match r {
        Result::Ok(_) => {},
        Result::Err(_) => panic "expected Ok",
    };
}

fn must_int(Result r) -> int {
    return match r {
        Result::Ok(v) => v,
        Result::Err(_) => panic "expected int",
    };
}

fn must_event(Result r) -> Event {
    return match r {
        Result::Ok(v) => v,
        Result::Err(_) => panic "expected Event",
    };
}

fn expect_window(Result r) {
    match r {
        Result::Ok(_) => panic "expected Window err",
        Result::Err(e) => match e {
            SdlError::Window => {},
            default => panic "expected Window",
        },
    };
}

fn expect_invalid_unit(Result r) {
    match r {
        Result::Ok(_) => panic "expected Invalid",
        Result::Err(e) => match e {
            SdlError::Invalid => {},
            default => panic "expected Invalid",
        },
    };
}

fn expect_invalid_int(Result r) {
    match r {
        Result::Ok(_) => panic "expected Invalid",
        Result::Err(e) => match e {
            SdlError::Invalid => {},
            default => panic "expected Invalid",
        },
    };
}

fn expect_invalid_event(Result r) {
    match r {
        Result::Ok(_) => panic "expected Invalid",
        Result::Err(e) => match e {
            SdlError::Invalid => {},
            default => panic "expected Invalid",
        },
    };
}

fn expect_vulkan_int(Result r) {
    match r {
        Result::Ok(_) => panic "expected Vulkan",
        Result::Err(e) => match e {
            SdlError::Vulkan => {},
            default => panic "expected Vulkan",
        },
    };
}

test("dummy init creates and presents") {
    must_unit(use_dummy());
    must_unit(init());
    let win = must_win(create("coil-sdl test", 32, 24));
    assert!(must_int(win.width()) == 32);
    assert!(must_int(win.height()) == 24);
    must_unit(win.set_title("coil-sdl test fps"));
    must_unit(win.set_vsync(false));
    must_unit(win.clear(10, 20, 30, 255));
    must_unit(win.present());
    let ev = must_event(win.poll());
    match ev {
        Event::None => {},
        Event::Other => {},
        Event::Quit => {},
        default => {},
    };
    assert!(ticks_ms() >= 0);
    let drv = video_driver();
    assert!(drv != "");
    win.drop();
    quit();
}

test("present_rgba sequential path") {
    must_unit(use_dummy());
    must_unit(init());
    let win = must_win(create("rgba", 8, 8));
    let px: Vec<byte> = Vec::new();
    let i = 0;
    while i < 64 {
        let shade = i * 3;
        px.push(255 as byte);
        px.push(shade as byte);
        px.push(64 as byte);
        px.push(255 as byte);
        i = i + 1;
    }
    must_unit(win.present_rgba(px, 8, 8));
    win.drop();
    quit();
}

test("present_rgba bulk with interior zeros") {
    must_unit(use_dummy());
    must_unit(init());
    let win = must_win(create("rgba-bulk", 4, 2));
    let px: Vec<byte> = Vec::new();
    let i = 0;
    while i < 32 {
        px.push(0 as byte);
        i = i + 1;
    }
    px[0] = 1 as byte;
    px[4] = 2 as byte;
    px[31] = 255 as byte;
    must_unit(win.present_rgba(px, 4, 2));
    win.drop();
    quit();
}

test("zero size is Window") {
    must_unit(use_dummy());
    must_unit(init());
    expect_window(create("bad", 0, 0));
    assert!(last_error() != "");
    quit();
}

test("dropped window is Invalid") {
    must_unit(use_dummy());
    must_unit(init());
    let win = must_win(create("drop", 16, 16));
    win.drop();
    expect_invalid_unit(win.set_title("gone"));
    expect_invalid_unit(win.clear(0, 0, 0, 255));
    expect_invalid_unit(win.present());
    expect_invalid_int(win.width());
    expect_invalid_event(win.poll());
    win.drop();
    quit();
}

test("wrong rgba length is Invalid") {
    must_unit(use_dummy());
    must_unit(init());
    let win = must_win(create("len", 4, 4));
    let px: Vec<byte> = Vec::new();
    px.push(1 as byte);
    expect_invalid_unit(win.present_rgba(px, 4, 4));
    win.drop();
    quit();
}

test("blit window is not vulkan") {
    must_unit(use_dummy());
    must_unit(init());
    let win = must_win(create("not-vk", 16, 16));
    match win.is_vulkan() {
        Result::Ok(v) => {
            assert!(v == false);
        },
        Result::Err(_) => panic "is_vulkan",
    };
    expect_vulkan_int(win.vulkan_ext_count());
    win.drop();
    quit();
}

test("dummy vulkan create is Window or ok") {
    must_unit(use_dummy());
    must_unit(init());
    match create_vulkan("vk", 32, 24) {
        Result::Ok(win) => {
            match win.is_vulkan() {
                Result::Ok(v) => {
                    assert!(v == true);
                },
                Result::Err(_) => panic "is_vulkan",
            };
            win.drop();
        },
        Result::Err(e) => match e {
            SdlError::Window => {},
            default => panic "expected Window",
        },
    };
    quit();
}
