# Survivor.io Clone

A C99 desktop survival game built with raylib. The project uses CMake as its
recommended, cross-platform build system.

## Requirements

- CMake 3.16 or newer
- A C99-compatible compiler
- raylib 5.x or newer

Install raylib through your platform's package manager or from the official
raylib distribution. CMake will look for a raylib CMake package or
`pkg-config` package. If raylib is installed in a custom location, set
`RAYLIB_ROOT` to that installation prefix.

## Build

```sh
cmake -S . -B build
cmake --build build
```

For a custom raylib installation:

```sh
cmake -S . -B build -DRAYLIB_ROOT=/path/to/raylib
cmake --build build
```

On Windows, use forward slashes in the CMake path value, for example:
`-DRAYLIB_ROOT=C:/path/to/raylib`.
If `raymath.h` is kept in a separate raylib source checkout, also set
`-DRAYLIB_SOURCE_DIR=/path/to/raylib`.

The optional Makefile supports `pkg-config` or a custom prefix:

```sh
make
make RAYLIB_ROOT=/path/to/raylib
```

The Makefile also accepts `RAYLIB_SOURCE_DIR` when raylib headers live outside
the installation prefix.

The game saves player progress to `save.dat` in its working directory. Build
outputs and this local save file are excluded by `.gitignore`.
