# coil-sdl — build the FFI artifact and run package tests.
#
# Targets:
#   make / make native  — build native/libsdl.{so,dylib,dll}
#   make smoke          — C ABI smoke test (after native)
#   make bench          — native SIMD vs scalar Mandelbrot throughput
#   make test           — coil language harness (needs `coil` on PATH)
#   make examples-ci    — run short dummy-driver demos (needs `coil` on PATH)
#   make clean          — remove build products

.PHONY: all native smoke bench test examples-ci clean dist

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

test: native
	# -j 1: libSDL is not initialised from several workers at once (a parallel run
	# exits 1 without output on current coil).
	CI=true SDL_VIDEODRIVER=dummy $(COIL) test -j 1 --allow-dload sdl $(SDL_PIN) --ffi-search-path native $(COIL_ROOTS)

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
