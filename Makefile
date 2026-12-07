# coil-sdl — build the FFI artifact and run package tests.
#
# Targets:
#   make / make native  — build native/libsdl.{so,dylib,dll}
#   make smoke          — C ABI smoke test (after native)
#   make bench          — native SIMD vs scalar Mandelbrot throughput
#   make test           — coil language harness: sdl2 tests, then sdl3 ones
#                         when SDL3 is found (needs `coil` on PATH)
#   make test-sdl2 / test-sdl3 — one half
#   make sdl3           — build SDL3 from source into build/sdl3 (cmake, ninja)
#   make layout-check   — src/sdl3's struct offsets and constants against
#                         the SDL3 headers (compile time only)
#   make examples-ci    — run short dummy-driver demos (needs `coil` on PATH)
#   make clean          — remove build products

.PHONY: all native smoke bench test test-sdl2 test-sdl3 sdl3 layout-check examples-ci clean dist

COIL ?= coil
# Extra module roots for `make test` (CI passes the coil-stdlib checkout).
COIL_ROOTS ?=

all: native

native:
	$(MAKE) -C native artifact

smoke: native
	$(MAKE) -C native smoke

bench: native
	$(MAKE) -C native bench

# SHA-256 of a built native library ($(1) = path without extension). coil's
# dload gate needs `--dload-pin STEM=SHA256` (or `--dload-trusted STEM`).
lib_sha = $(shell lib=$(1).so; [ -f $(1).dylib ] && lib=$(1).dylib; [ -f $(1).dll ] && lib=$(1).dll; \
	if command -v sha256sum >/dev/null 2>&1; then sha256sum "$$lib"; else shasum -a 256 "$$lib"; fi 2>/dev/null | awk '{print $$1}')
SDL_PIN = --dload-pin sdl=$(call lib_sha,native/libsdl)

test: test-sdl2 test-sdl3

test-sdl2: native
	# -j 1: libSDL is not initialised from several workers at once (a parallel run
	# exits 1 without output on current coil).
	CI=true SDL_VIDEODRIVER=dummy $(COIL) test -j 1 --allow-dload sdl $(SDL_PIN) --ffi-search-path native $(COIL_ROOTS) tests/sdl2

# SDL3 (sdl3::…): no shim, coil loads libSDL3 itself. SDL3_PREFIX is where
# it is installed: build/sdl3 after `make sdl3`, else pkg-config's, else
# /usr/local. Without one, test-sdl3 says so and passes.
SDL3_VERSION ?= 3.4.22
SDL3_SHA256 ?= 60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427
SDL3_PREFIX ?= $(firstword $(wildcard $(CURDIR)/build/sdl3) $(shell pkg-config --variable=prefix sdl3 2>/dev/null) /usr/local)
SDL3_LIBDIR = $(firstword $(wildcard $(SDL3_PREFIX)/lib/libSDL3.so* $(SDL3_PREFIX)/lib/libSDL3*.dylib $(SDL3_PREFIX)/lib64/libSDL3.so* $(SDL3_PREFIX)/lib/x86_64-linux-gnu/libSDL3.so* $(SDL3_PREFIX)/bin/SDL3.dll))
SDL3_GRANTS = --allow-env --allow-dload SDL3 --dload-trusted SDL3 --ffi-search-path $(dir $(SDL3_LIBDIR))

test-sdl3:
ifeq ($(SDL3_LIBDIR),)
	@echo "test-sdl3: no libSDL3 under $(SDL3_PREFIX) (make sdl3, or SDL3_PREFIX=...): skipped"
else
	CI=true SDL_VIDEODRIVER=dummy SDL_AUDIO_DRIVER=dummy $(COIL) test -j 1 $(SDL3_GRANTS) $(COIL_ROOTS) tests/sdl3
endif

# SDL3 from the release tarball, checked against SDL3_SHA256. The X11,
# Wayland, PulseAudio/PipeWire and ALSA back ends are loaded at run time,
# so their development files only need to be present here.
sdl3:
	@mkdir -p build
	test -f build/SDL3-$(SDL3_VERSION).tar.gz || curl -fsSL -o build/SDL3-$(SDL3_VERSION).tar.gz \
		https://github.com/libsdl-org/SDL/releases/download/release-$(SDL3_VERSION)/SDL3-$(SDL3_VERSION).tar.gz
	echo "$(SDL3_SHA256)  build/SDL3-$(SDL3_VERSION).tar.gz" | sha256sum -c -
	rm -rf build/SDL3-$(SDL3_VERSION) && tar -C build -xzf build/SDL3-$(SDL3_VERSION).tar.gz
	cmake -S build/SDL3-$(SDL3_VERSION) -B build/sdl3-build -G Ninja -DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_INSTALL_PREFIX=$(CURDIR)/build/sdl3 -DSDL_TESTS=OFF -DSDL_STATIC=OFF \
		-DCMAKE_C_FLAGS=-Wno-error=incompatible-pointer-types
	cmake --build build/sdl3-build && cmake --install build/sdl3-build

layout-check:
	$(CC) -std=c11 -fsyntax-only -I$(SDL3_PREFIX)/include native/sdl3_layout.c
	@echo "layout-check: src/sdl3 matches the SDL3 headers in $(SDL3_PREFIX)/include"

# Soft-skip demos: CI/dummy already exits after a few frames (see examples/).
# Mandelbrot uses one band: CI coil caps the reactor at 1 worker.
examples-ci: native
	CI=true SDL_VIDEODRIVER=dummy $(COIL) --allow-env --allow-dload sdl $(SDL_PIN) --ffi-search-path native examples/clear_loop.coil
	CI=true SDL_VIDEODRIVER=dummy COIL_SDL_MANDEL_WORKERS=1 $(COIL) --allow-env --allow-dload sdl $(SDL_PIN) --ffi-search-path native examples/mandelbrot.coil
	CI=true SDL_VIDEODRIVER=dummy $(COIL) --opt-level none --allow-env --allow-dload sdl $(SDL_PIN) --ffi-search-path native examples/simd_mandel.coil
	CI=true SDL_VIDEODRIVER=dummy $(COIL) --allow-env --allow-dload sdl $(SDL_PIN) --ffi-search-path native examples/simd_bench.coil

clean:
	$(MAKE) -C native clean

dist: native
	@$(MAKE) -C native print-artifact
