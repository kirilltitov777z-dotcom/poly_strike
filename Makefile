CC      ?= gcc
CFLAGS  ?= -std=gnu99 -O2 -Wall -Wextra -Isrc
LDFLAGS ?=
SDL_CFLAGS := $(shell pkg-config --cflags sdl2 2>/dev/null)
SDL_LIBS   := $(shell pkg-config --libs sdl2 2>/dev/null)
CFLAGS  += $(SDL_CFLAGS)
LDLIBS   = $(SDL_LIBS) -lGL -lm

SRC  := $(wildcard src/*.c)
OBJ  := $(SRC:.c=.o)
TARGET := poly_strike

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJ) $(TARGET)

.PHONY: all clean
