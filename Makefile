# coil-sdl — build the FFI artifact and run package tests.
#
# Targets:
#   make / make native  — build native/libsdl.{so,dylib,dll}
#   make smoke          — C ABI smoke test (after native)
#   make bench          — native SIMD vs scalar Mandelbrot throughput
#   make test           — coil language harness (needs `coil` on PATH)
#   make examples-ci    — run short dummy-driver demos (needs `coil` on PATH)
#   make clean          — remove build products

.PHONY: all native smoke bench test examples-ci write-lock clean dist

COIL ?= coil

all: native

native:
	$(MAKE) -C native artifact

smoke: native
	$(MAKE) -C native smoke

bench: native
	$(MAKE) -C native bench

# Host grant is CLI-only. Runtime dload still needs a native sha256 pin.
write-lock: native
	@lib=native/libsdl.so; \
	  if [ -f native/libsdl.dylib ]; then lib=native/libsdl.dylib; fi; \
	  if [ -f native/libsdl.dll ]; then lib=native/libsdl.dll; fi; \
	  if command -v sha256sum >/dev/null 2>&1; then hash=$$(sha256sum "$$lib" | awk '{print $$1}'); \
	  else hash=$$(shasum -a 256 "$$lib" | awk '{print $$1}'); fi; \
	  printf '%s\n' '[[package]]' "name = 'sdl'" '[[package.native]]' "sha256 = '$$hash'" > coil.lock

test: write-lock
	# -j 1: libSDL is not initialised from several workers at once (a parallel run
	# exits 1 without output on current coil).
	CI=true SDL_VIDEODRIVER=dummy $(COIL) test -j 1 --allow-dload sdl --ffi-search-path native

# Soft-skip demos: CI/dummy already exits after a few frames (see examples/).
examples-ci: write-lock
	CI=true SDL_VIDEODRIVER=dummy $(COIL) --allow-env --allow-dload sdl --ffi-search-path native examples/clear_loop.hy
	CI=true SDL_VIDEODRIVER=dummy $(COIL) --allow-env --allow-dload sdl --ffi-search-path native examples/mandelbrot.hy
	CI=true SDL_VIDEODRIVER=dummy $(COIL) --allow-env --allow-dload sdl --ffi-search-path native examples/simd_mandel.hy
	CI=true SDL_VIDEODRIVER=dummy $(COIL) --allow-env --allow-dload sdl --ffi-search-path native examples/simd_bench.hy

clean:
	$(MAKE) -C native clean

dist: native
	@$(MAKE) -C native print-artifact
