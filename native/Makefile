# Build libsdl for coil-sdl FFI.

ARTIFACT_DIR ?= .

CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=c11

UNAME_S := $(shell uname -s 2>/dev/null)

ifdef MSYSTEM
  PLATFORM := windows
else ifeq ($(OS),Windows_NT)
  PLATFORM := windows
else ifeq ($(UNAME_S),Darwin)
  PLATFORM := macos
else
  PLATFORM := linux
  ifneq ($(shell $(CC) -dumpmachine 2>/dev/null | grep -o musl),)
    PLATFORM := linux-musl
  endif
endif

SDL_CFLAGS := $(shell pkg-config --cflags sdl2 2>/dev/null)
SDL_LIBS := $(shell pkg-config --libs sdl2 2>/dev/null)
ifeq ($(SDL_LIBS),)
  ifeq ($(PLATFORM),macos)
    SDL_CFLAGS := $(shell sdl2-config --cflags 2>/dev/null)
    SDL_LIBS := $(shell sdl2-config --libs 2>/dev/null)
    ifeq ($(SDL_LIBS),)
      SDL_LIBS := -lSDL2
    endif
  else ifeq ($(PLATFORM),windows)
    SDL_LIBS := -lSDL2
  else
    SDL_LIBS := -lSDL2
  endif
endif

ifeq ($(PLATFORM),macos)
  LIB := libsdl.dylib
  CFLAGS_PIC := -fPIC
  LDFLAGS_SHLIB := -dynamiclib
  SMOKE_RPATH :=
else ifeq ($(PLATFORM),windows)
  LIB := libsdl.dll
  CFLAGS_PIC :=
  LDFLAGS_SHLIB := -shared
  SMOKE_RPATH :=
else
  LIB := libsdl.so
  CFLAGS_PIC := -fPIC
  LDFLAGS_SHLIB := -shared
  SMOKE_RPATH := -Wl,-rpath,'$$ORIGIN'
endif

LIB_PATH := $(ARTIFACT_DIR)/$(LIB)

SIMD_OBJS := simd/mandel_scalar.o simd/mandel_simd.o simd/api.o
ifeq ($(shell $(CC) --version 2>/dev/null | grep -ci clang),0)
  SCALAR_NOVEC := -fno-tree-vectorize -fno-tree-loop-vectorize
else
  SCALAR_NOVEC := -fno-vectorize -fno-slp-vectorize
endif

.PHONY: all artifact clean smoke bench print-artifact print-platform

all: artifact

artifact: $(LIB_PATH)

print-platform:
	@echo $(PLATFORM)

print-artifact:
	@echo $(LIB_PATH)

sdl.o: sdl.c sdl.h simd.h
	$(CC) $(CFLAGS) $(CFLAGS_PIC) $(SDL_CFLAGS) -c -o $@ sdl.c

simd/mandel_scalar.o: simd/mandel_scalar.c simd/mandel.h
	$(CC) $(CFLAGS) $(CFLAGS_PIC) $(SCALAR_NOVEC) -c -o $@ simd/mandel_scalar.c

simd/mandel_simd.o: simd/mandel_simd.c simd/mandel.h
	$(CC) $(CFLAGS) $(CFLAGS_PIC) -c -o $@ simd/mandel_simd.c

simd/api.o: simd/api.c simd/mandel.h simd.h sdl.h
	$(CC) $(CFLAGS) $(CFLAGS_PIC) -c -o $@ simd/api.c

$(LIB_PATH): sdl.o $(SIMD_OBJS)
	$(CC) $(LDFLAGS_SHLIB) -o $@ $^ $(SDL_LIBS)

smoke.bin: smoke.c sdl.h simd.h $(LIB_PATH)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -o $@ smoke.c -L$(ARTIFACT_DIR) -lsdl $(SMOKE_RPATH) $(SDL_LIBS)

smoke: smoke.bin
	CI=true SDL_VIDEODRIVER=dummy ./smoke.bin

simd-bench.bin: simd/bench.c simd.h sdl.h $(LIB_PATH)
	$(CC) $(CFLAGS) -o $@ simd/bench.c -L$(ARTIFACT_DIR) -lsdl $(SMOKE_RPATH)

bench: simd-bench.bin
	./simd-bench.bin

clean:
	rm -f sdl.o $(SIMD_OBJS) smoke.bin smoke simd-bench.bin \
		$(ARTIFACT_DIR)/libsdl.so \
		$(ARTIFACT_DIR)/libsdl.dylib \
		$(ARTIFACT_DIR)/libsdl.dll \
		$(ARTIFACT_DIR)/sdl.dll
