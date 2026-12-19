CC      ?= gcc
CFLAGS  ?= -std=gnu99 -O2 -Isrc
LDFLAGS ?= -L/usr/lib/$(ARCH)-linux-gnu

ARCH      := $(shell dpkg --print-architecture 2>/dev/null || echo i386)
VENDOR    := $(CURDIR)/.vendor/root
VENDOR_LIB := $(VENDOR)/usr/lib/$(ARCH)-linux-gnu
VENDOR_INC := $(VENDOR)/usr/include
VENDOR_INCARCH := $(VENDOR)/usr/include/$(ARCH)-linux-gnu

# If apt could not resolve SDL2 (TrixiePup dbus pins), build_and_run.sh
# extracts the .debs into .vendor/root. Use them automatically when present.
ifneq ($(wildcard $(VENDOR)/usr/include/SDL2/SDL.h),)
# sources use <SDL2/SDL.h>, so the parent include dir is what matters
SDL_CFLAGS := -I$(VENDOR_INC) -I$(VENDOR_INCARCH)
SDL_LIBS   := -L$(VENDOR_LIB) -Wl,-rpath,$(VENDOR_LIB) -lSDL2
else
SDL_CFLAGS := $(shell pkg-config --cflags sdl2 2>/dev/null)
SDL_LIBS   := $(shell pkg-config --libs sdl2 2>/dev/null)
endif

# Debian multiarch keeps libc headers (sys/types.h etc.) here; Puppy's gcc
# does not always search it by default.
CFLAGS += -I/usr/include/$(ARCH)-linux-gnu
CFLAGS += $(SDL_CFLAGS)

# GitHub Actions builds a real 32-bit i386 binary with `gcc -m32` (see
# .github/workflows/release.yml). Opt in with M32=1 — a plain local `make`
# must stay architecture-neutral (dpkg on the phone may report i386 while
# the compiler itself is aarch64).
ifneq ($(M32),)
CFLAGS  += -m32
LDFLAGS += -m32
endif

LDLIBS  = $(SDL_LIBS) -lGL -lm

SRC  := $(wildcard src/*.c)
OBJ  := $(SRC:.c=.o)
TARGET := polystrike

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJ)
	@if [ -f $(TARGET) ]; then rm -f $(TARGET); fi

.PHONY: all clean
