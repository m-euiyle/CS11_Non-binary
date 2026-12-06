# ============================================================================
# Survivor.io Clone - Build System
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
CFLAGS += -I. $(RAYLIB_CFLAGS)
LDFLAGS += $(RAYLIB_LIBS)

TARGET = survivor_io
SRCDIR = .
BUILDDIR = build

# Source files (all C, no .cpp)
SRCS = main.c input.c entities.c spatial_grid.c weapons.c wave_director.c map.c renderer.c save_system.c

# Header files
HDRS = game_types.h input.h entities.h spatial_grid.h weapons.h wave_director.h map.h renderer.h ui.h save_system.h

OBJS = $(SRCDIR)/main.o $(SRCDIR)/input.o $(SRCDIR)/entities.o $(SRCDIR)/spatial_grid.o $(SRCDIR)/weapons.o $(SRCDIR)/wave_director.o $(SRCDIR)/map.o $(SRCDIR)/renderer.o $(SRCDIR)/save_system.o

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
