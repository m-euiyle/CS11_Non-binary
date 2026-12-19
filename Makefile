# ============================================================================
# NonBinary - Build System
# ============================================================================

RAYLIB_ROOT ?=
RAYLIB_SOURCE_DIR ?= $(RAYLIB_ROOT)/../raylib
PKG_CONFIG ?= pkg-config
RAYLIB_CFLAGS := $(shell $(PKG_CONFIG) --cflags raylib 2>/dev/null)
RAYLIB_LIBS := $(shell $(PKG_CONFIG) --libs raylib 2>/dev/null)

ifeq ($(strip $(RAYLIB_LIBS)),)
ifneq ($(strip $(RAYLIB_ROOT)),)
RAYLIB_CFLAGS = -I"$(RAYLIB_ROOT)/include" -I"$(RAYLIB_SOURCE_DIR)/src"
RAYLIB_LIBS = -L"$(RAYLIB_ROOT)/lib" -lraylib
ifeq ($(OS),Windows_NT)
RAYLIB_LIBS += -lopengl32 -lgdi32 -lwinmm
else ifeq ($(shell uname -s),Darwin)
RAYLIB_LIBS += -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
else
RAYLIB_LIBS += -lm -lpthread -ldl -lrt -lX11
endif
endif
endif

CFLAGS ?= -Wall -Wextra -O2 -std=c99
CFLAGS += -Iinclude $(RAYLIB_CFLAGS)
LDFLAGS += $(RAYLIB_LIBS)

TARGET = NonBinary_io
SRCDIR = src
BUILDDIR = build

# Source files (all C, no .cpp)
SRCS = $(SRCDIR)/main.c $(SRCDIR)/input.c $(SRCDIR)/audio.c $(SRCDIR)/entities.c $(SRCDIR)/spatial_grid.c $(SRCDIR)/weapons.c $(SRCDIR)/items.c $(SRCDIR)/wave_director.c $(SRCDIR)/map.c $(SRCDIR)/renderer.c $(SRCDIR)/save_system.c $(SRCDIR)/leaderboard.c

# Header files
HDRS = include/game_types.h include/input.h include/audio.h include/entities.h include/spatial_grid.h include/weapons.h include/items.h include/wave_director.h include/map.h include/renderer.h include/ui.h include/save_system.h include/leaderboard.h

OBJS = $(SRCS:.c=.o)

.PHONY: all clean run check-raylib

all: check-raylib $(TARGET)

check-raylib:
ifeq ($(strip $(RAYLIB_LIBS)),)
	@echo "raylib not found via pkg-config; set RAYLIB_ROOT to its install prefix." >&2
	@exit 1
else
	@:
endif

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

$(SRCDIR)/%.o: $(SRCDIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILDDIR)/* $(TARGET)

run: $(TARGET)
	./$(TARGET)
