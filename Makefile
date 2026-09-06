# coil-sdl — build the FFI artifact and run package tests.
#
# Targets:
#   make / make native  — build native/libsdl.{so,dylib,dll}
#   make smoke          — C ABI smoke test (after native)
#   make test           — coil language harness (needs `coil` on PATH)
#   make examples-ci    — run short dummy-driver demos (needs `coil` on PATH)
#   make clean          — remove build products

.PHONY: all native smoke test examples-ci write-lock clean dist

COIL ?= coil

all: native

native:
	$(MAKE) -C native artifact

smoke: native
	$(MAKE) -C native smoke

# Host grant is CLI-only. Runtime dload still needs a native sha256 pin.
write-lock: native
	@lib=native/libsdl.so; \
	  if [ -f native/libsdl.dylib ]; then lib=native/libsdl.dylib; fi; \
	  if [ -f native/libsdl.dll ]; then lib=native/libsdl.dll; fi; \
	  if command -v sha256sum >/dev/null 2>&1; then hash=$$(sha256sum "$$lib" | awk '{print $$1}'); \
	  else hash=$$(shasum -a 256 "$$lib" | awk '{print $$1}'); fi; \
	  printf '%s\n' '[[package]]' "name = 'sdl'" '[[package.native]]' "sha256 = '$$hash'" > coil.lock

test: write-lock
	CI=true SDL_VIDEODRIVER=dummy $(COIL) test --allow-dload sdl --ffi-search-path native

# Soft-skip demos: CI/dummy already exits after a few frames (see examples/).
examples-ci: write-lock
	CI=true SDL_VIDEODRIVER=dummy $(COIL) --allow-dload sdl --ffi-search-path native examples/clear_loop.hy
	CI=true SDL_VIDEODRIVER=dummy $(COIL) --allow-dload sdl --ffi-search-path native examples/mandelbrot.hy

clean:
	$(MAKE) -C native clean

dist: native
	@$(MAKE) -C native print-artifact
