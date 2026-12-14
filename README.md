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

## Gameplay

The game opens at a main menu. Start a run with the on-screen button or
Enter/Space; after a run ends, choose Retry or Main Menu with the buttons, or
use R and M. The screen gains a red tint when player health falls below 25%.
The three enemy archetypes have separate telegraphs: zombies mark a charge,
bats mark a dive path, and brutes mark a ground slam. Bosses use those same
archetypes and attack styles. Runs offer six passive items in an eight-slot
inventory. Pair Servo Harness + Drone Battery for Overclock (+10% summon damage,
-5% cooldown), Sniper Lens + Piercing Rounds for Deadeye (+15% ranged damage,
+1 pierce), or Honed Edge + Guard Wraps for Vanguard (+10% melee damage, -6%
damage taken).

The local top-10 leaderboard is available from the main menu with the
Leaderboard button or L. Runs are ranked by chapter progress, active run time,
kills, bosses defeated, and victory; recorded rows include those stats and gold
earned. Run time includes boss encounters and excludes pauses and upgrade
choices. The leaderboard is saved to `leaderboard.dat` in the working directory.

The game saves player progress to `save.dat` in its working directory. Build
outputs and local save files are excluded by `.gitignore`.
