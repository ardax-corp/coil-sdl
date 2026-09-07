// Package-native SIMD kernels (same libsdl / dload("sdl")). Not HostInvoke.

use sdl::{Window, SdlError};

extern "sdl" {
    fn coil_simd_features() -> int;
    fn coil_simd_backend_name() -> string;
    fn coil_simd_mandel_checksum(int w, int h, int view, int max_iter, int mode) -> int;
    fn coil_simd_mandel_fill_ns(int w, int h, int view, int max_iter, int mode, int reps) -> int;
    fn coil_simd_present_mandel(int handle, int w, int h, int view, int max_iter, int mode) -> int;
}

fn mode_scalar() -> int {
    return 0;
}

fn mode_auto() -> int {
    return 1;
}

fn features() -> int {
    return coil_simd_features();
}

fn backend_name() -> string {
    return coil_simd_backend_name();
}

fn err_from_code(int code) -> SdlError {
    if code == -1 {
        return SdlError::Init;
    }
    if code == -2 {
        return SdlError::Window;
    }
    if code == -3 {
        return SdlError::Render;
    }
    if code == -5 {
        return SdlError::Present;
    }
    if code == -6 {
        return SdlError::Vulkan;
    }
    return SdlError::Invalid;
}

fn check_rc(int rc) -> Result<(), SdlError> {
    if rc < 0 {
        raise err_from_code(rc);
    }
    return ();
}

fn mandel_checksum(int w, int h, int view, int max_iter, int mode) -> Result<int, SdlError> {
    let sum = coil_simd_mandel_checksum(w, h, view, max_iter, mode);
    if sum < 0 {
        raise err_from_code(sum);
    }
    return sum;
}

fn mandel_fill_ns(int w, int h, int view, int max_iter, int mode, int reps) -> Result<int, SdlError> {
    let ns = coil_simd_mandel_fill_ns(w, h, view, max_iter, mode, reps);
    if ns < 0 {
        raise err_from_code(ns);
    }
    return ns;
}

fn present_mandel(Window win, int w, int h, int view, int max_iter, int mode) -> Result<(), SdlError> {
    if win.handle == 0 {
        raise SdlError::Invalid;
    }
    check_rc(coil_simd_present_mandel(win.handle, w, h, view, max_iter, mode))?;
    return ();
}
