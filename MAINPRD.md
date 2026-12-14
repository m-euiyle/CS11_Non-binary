# Product Requirements Document (PRD) & Technical Architecture
**Project Name:** Survivor.io Clone (C / raylib)  
**Target Platform:** Desktop (Windows, Linux, macOS) with Touch/Mouse Virtual Joystick Emulation  
**Core Tech Stack:** C99/C11, raylib 5.x+, raymath.h  

---

## 1. Executive Summary
This project is a high-performance, data-oriented 2D roguelite bullet-hell survival game inspired by Habby's *Survivor.io*. The player navigates a 15-minute combat stage using a floating virtual joystick (mouse/touch or keyboard), automatically firing directional and auto-aimed abilities against escalating hordes of enemies. Players draft abilities from XP level-ups, collect paired supplies from timed supply crates and Lucky Chests, collect passive run items from item caches, evolve paired abilities, smash destructible props for pickups, and survive locked-arena boss encounters.

---

## 2. Core Gameplay Requirements

### 2.1 Controls & Input
* **Display:** Standard window size is 1920 × 1080.
* **Floating Virtual Joystick:** Clicking/touching anywhere on the screen anchors a virtual joystick origin. Dragging calculates a normalized direction vector (`moveDir`) and updates `facingDir` (used by directional weapons like Shotgun, Katana, and Brick).
* **Hybrid Desktop Support:** Simultaneous support for `WASD`/Arrow keys alongside mouse/touch virtual joystick input.
* **Pause:** `Esc` or `P` pauses active gameplay; the pause overlay resumes with the same keys, Enter, Space, or its Resume button. Simulation timers and world updates freeze while paused.

### 2.2 Combat, Ability & Item Progression
* **Ability inventory:** All nine weapons are abilities; equip up to 6 and rank each from 1 to 5. Level-up drafts show three mixed-category choices and favor owned weapon upgrades over new weapons in other categories.
* **Paired supplies:** Keep 6 supply slots, ranked 1 to 5. A rank-5 ability and its paired supply unlock that ability's **Red Star EVO**.
* **Run items:** A separate 6-slot passive inventory holds 12 item types ranked 1 to 3. Items are earned through rate-limited item-cache drops and occasional chest rewards, never ordinary level-up drafts.
* **EVO Mechanics:** A level-5 ability with its paired supply becomes eligible to evolve through a level-up draft or chest reward.

### 2.3 Stage Archetypes & World Props
* **Three Map Layouts:**
  1. *Open Plane:* Infinite scrolling in $X$ and $Y$ (e.g., Grasslands).
  2. *Vertical Corridor:* Bounded left/right walls with infinite vertical scrolling (e.g., City Highway).
  3. *Enclosed Box:* Fixed square arena with four walls (e.g., Laboratory).
* **Destructible Props:** Crates/barrels scattered across the world that break when hit by player abilities, dropping **Meat**, **Magnets**, **Bombs**, **Gold Coins**, or (at a rate-limited chance) an **Item Cache**.
* **Chest Tracker:** A HUD tracker displays the count, distance, and direction of the nearest active chest.

### 2.4 Wave Director & Locked Boss Arenas
* **15-Minute Chapter Timeline:**
  * **Swarm Rushes (e.g., 3:00, 7:00, 11:00):** Temporary overrides that flood the viewport with fast, low-HP enemies or spawn a contracting encirclement ring.
  * **Boss Encounters (5:00, 10:00, 15:00):** Clears/pushes back standard mobs, locks the player inside a large circular arena (with a visible dashed boundary ring), and spawns a Boss with an aura, state-based attack telegraphs, and a compact health bar below it. Defeat rewards a **Lucky Chest** (supply-only slot-machine roll).

### 2.5 Meta-Progression & Persistence
* **Out-of-Run Loadout:** 6 Equipment Slots (Weapon, Necklace, Gloves, Armor, Belt, Shoes) providing base ATK/HP bonuses.
* **Binary Save System:** Uses raylib's `SaveFileData()` and `LoadFileData()` to persist gold, unlocked chapters, and gear to `save.dat`.

---

## 3. Technical Architecture & Memory Model

To maintain a locked **60 FPS** with $2,000+$ enemies and $5,000+$ projectiles on screen:
1. **Zero Per-Frame Heap Allocations:** All gameplay entities reside inside a single heap-allocated `GameWorld` struct initialized at startup via `MemAlloc()`.
2. **Flat Object Pools:** Fixed-size arrays (`Enemy`, `Projectile`, `XpGem`, `Prop`, `DamageText`) managed via `active` flags and free-list cursors.
3. **Uniform Spatial Hash Grid:** World space around the camera is partitioned into $64 \times 64\text{ px}$ cells, reducing collision checks from $O(N \times M)$ to near $O(N)$.
4. **Batched Rendering:** Single texture atlas (`atlas.png`) rendered via `DrawTexturePro()` to minimize GPU draw calls.

---

## 4. Required C Source & Header Files

Below is the complete modular file structure needed to compile and run the game cleanly:

```text
survivor_io_c/
├── Makefile / CMakeLists.txt    # Build script linking -lraylib -lm
├── assets/
│   ├── atlas.png                # Combined sprite sheet (player, mobs, weapons, UI)
│   └── sfx/                     # Hit ticks, level-up chimes, boss sirens
└── src/
    ├── main.c                   # Entry point, game-state loop, pause and reward screens
    ├── game_types.h             # Shared enums, constants, and core structs (GameWorld)
    ├── input.c / input.h        # Floating virtual joystick (mouse/touch) & WASD normalization
    ├── entities.c / entities.h  # Object pool management (spawn/despawn for mobs, bullets, gems, props)
    ├── spatial_grid.c / .h      # 2D uniform spatial hash grid for fast circle-circle collisions
    ├── weapons.c / weapons.h    # Ability attacks, paired supplies, EVOs, filters, and drafts
    ├── items.c / items.h        # Separate passive run-item catalog, ranks, and effect helpers
    ├── wave_director.c / .h     # 15-min timeline, horde rushes, enemy steering, and boss arena logic
    ├── map.c / map.h              # Map layouts, boundaries, background tiles, and chest tracker
    ├── save_system.c / .h       # Binary serialization of gold, chapters, and 6-slot gear loadout
    └── renderer.c / renderer.h  # Camera2D management, screen shake, batched sprite drawing, floating text
```

---

## 5. Module Responsibilities Breakdown

| File Pair | Primary Responsibility | Key Functions |
| :--- | :--- | :--- |
| **`main.c`** | Initializes the raylib window, owns the game-state loop and draws HUD, reward, and pause overlays. | `main()`, `UpdateGame()`, `DrawGame()`, `DrawPauseScreen()` |
| **`game_types.h`** | Central header containing `MAX_*` pool capacities, `Player`, `Enemy`, `Projectile`, `Weapon`, `Supply`, `Boss`, and `GameWorld` structs. | Data definitions only (no `.c` file) |
| **`input.c / .h`** | Tracks touch/mouse press origin (`joyOrigin`) and current drag (`joyCurrent`) to compute movement and `facingDir`. | `UpdateInput()`, `GetMoveVector()` |
| **`entities.c / .h`** | Handles `memset` world resets and $O(1)$ amortized pool allocation using `lastFreeIndex` cursors. | `InitGameWorld()`, `SpawnEnemy()`, `SpawnProjectile()`, `SpawnProp()` |
| **`spatial_grid.c / .h`** | Clears buckets every frame, inserts active enemies/props by grid cell, and resolves projectile & player collisions. | `ClearGrid()`, `InsertEnemyToGrid()`, `ResolveCollisions()` |
| **`weapons.c / .h`** | Updates ability attacks, applies supply/item modifiers, builds weighted level-up drafts, and checks EVO eligibility. | `UpdateWeapons()`, `BuildLevelUpDraft()`, `IsWeaponEvoEligible()` |
| **`items.c / .h`** | Defines the separate run-item inventory, three-rank acquisition, and playstyle-specific passive effects. | `BuildRunItemDraft()`, `ApplyRunItemCard()` |
| **`wave_director.c / .h`** | Reads `runTimer` to spawn waves, triggers swarm rushes, updates enemy separation boids, and manages boss arena barriers & AI phases. | `UpdateWaveDirector()`, `StartBossEncounter()`, `UpdateBossAI()` |
| **`map.c / .h`** | Enforces stage collision boundaries, renders map backgrounds, and tracks active chests in the HUD. | `InitStageMap()`, `EnforceMapBoundaries()`, `DrawChestTracker()` |
| **`renderer.c / .h`** | Manages `Camera2D` follow + trauma screen shake, hit-flash shaders/tints, and floating damage numbers. | `UpdateCameraShake()`, `DrawWorldEntities()`, `SpawnDamageNumber()` |
| **`save_system.c / .h`** | Reads/writes player meta-progression (`SaveData` struct) and calculates starting gear stats before a run begins. | `LoadPlayerSave()`, `WritePlayerSave()`, `ApplyGearStats()` |

---

## 6. Build & Compilation Command
To compile all `.c` files together using GCC/Clang:
```bash
gcc src/*.c -o survivor_clone -O2 -Wall -lraylib -lm -lpthread -ldl -lrt -lX11
```
*(On Windows with MinGW, link `-lraylib -lopengl32 -lgdi32 -lwinmm`.)*