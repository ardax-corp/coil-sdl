use tests::assert;
use sdl::{init, quit, create, use_dummy};
use simd::{features, backend_name, mandel_checksum, mandel_fill_ns, present_mandel, mode_scalar, mode_auto};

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

fn must_win(Result r) {
    match r {
        Result::Ok(v) => {
            must_unit(present_mandel(v, 16, 12, 0, 24, mode_auto()));
            v.drop();
        },
        Result::Err(_) => panic "expected Window",
    };
}

test("simd backend name and checksum match") {
    let name = backend_name();
    assert!(name != "");
    let feat = features();
    assert!(feat >= 0);
    let a = must_int(mandel_checksum(32, 24, 0, 24, mode_scalar()));
    let b = must_int(mandel_checksum(32, 24, 0, 24, mode_auto()));
    assert!(a == b);
    let ns = must_int(mandel_fill_ns(16, 12, 0, 8, mode_auto(), 2));
    assert!(ns > 0);
}

test("simd present_mandel dummy") {
    must_unit(use_dummy());
    must_unit(init());
    must_win(create("simd", 32, 24));
    quit();
}

test("simd bad size is Invalid") {
    match mandel_checksum(0, 8, 0, 24, mode_auto()) {
        Result::Ok(_) => panic "expected Invalid",
        Result::Err(_) => {},
    };
}
