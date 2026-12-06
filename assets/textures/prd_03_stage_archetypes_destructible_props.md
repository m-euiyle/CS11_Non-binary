# PRD 03: Stage Archetypes & Destructible World Props

**Module Owner:** `src/map.c`, `src/map.h`, `src/entities.c`  
**Dependencies:** `raylib.h`, `raymath.h`, `game_types.h`

---

## 1. Overview & Objective
Support *Survivor.io*'s three distinct chapter topologies—**Open Plane**, **Vertical Corridor**, and **Enclosed Box**—alongside destructible crates/barrels that drop vital mid-run consumables (Meat, Magnets, Bombs, Gold).

---

## 2. Functional Requirements

### 2.1 Map Topologies (`MapType`)
1. **`MAP_INFINITE_PLANE` (e.g., Grasslands):**
   * Unbounded scrolling in both $X$ and $Y$.
   * Ground tiles wrap seamlessly around `camera.target` using modulo arithmetic (`floorf(pos / tileSize)`).
2. **`MAP_VERTICAL_CORRIDOR` (e.g., City Highway):**
   * Infinite scrolling in $Y$, hard collision walls at $X = -W/2$ and $X = +W/2$ (e.g., $W = 900\text{ px}$).
   * Enemies only spawn above/below the camera frustum, never outside the left/right walls.
3. **`MAP_ENCLOSED_BOX` (e.g., Laboratory / Square Challenge):**
   * Fixed arena (e.g., $1600 \times 1600\text{ px}$) bounded on all four sides.
   * Camera clamps at arena edges so black void never shows excessively, and player/enemy positions clamp inside wall margins.

### 2.2 Destructible Props & Consumable Drops
* **Prop Pool (`Prop props[128]`):** Wooden crates, barrels, or traffic cones spawned ahead of the player's movement vector (and recycled if $> 2000\text{ px}$ away).
* **Destruction Rules:** Props have $1\text{ HP}$ and break upon contact with any player projectile (`fromPlayer == true`) or AoE weapon.
* **Drop Table (Weighted RNG):**
  * **Gold Coin ($45\%$):** Adds $+10$ to $+50$ run gold.
  * **Ham / Meat ($30\%$):** Restores $30\%$ of `player.maxHp` immediately on pickup.
  * **Magnet ($15\%$):** Sets `gem.magnetized = true` for **every** active `XpGem` in the entire `GameWorld` pool simultaneously.
  * **Bomb ($10\%$):** Triggers a white screen flash, deals $999,999$ damage to all active non-boss enemies within the camera viewport, and drops their XP gems.

---

## 3. C Data Structures & API Contract

```c
typedef enum {
    MAP_INFINITE_PLANE,
    MAP_VERTICAL_CORRIDOR,
    MAP_ENCLOSED_BOX
} MapType;

typedef enum {
    PICKUP_GOLD,
    PICKUP_MEAT,
    PICKUP_MAGNET,
    PICKUP_BOMB
} PickupType;

typedef struct {
    bool active;
    Vector2 position;
    float radius;
    int spriteVariant;
} DestructibleProp;

typedef struct {
    bool active;
    PickupType type;
    Vector2 position;
    float radius;
} WorldPickup;

void InitStageMap(GameWorld *world, MapType type);
void EnforceMapBoundaries(GameWorld *world, Vector2 *pos, float radius);
void TriggerScreenBomb(GameWorld *world);
void TriggerGlobalMagnet(GameWorld *world);
```

---

## 4. Acceptance Criteria
1. Player and enemies cannot clip through corridor walls or box boundaries regardless of knockback or separation forces.
2. Picking up a Magnet visibly pulls hundreds of off-screen XP gems toward the player simultaneously at high speed.
3. Picking up a Bomb clears all standard enemies on screen without killing active Bosses (dealing a fixed percentage of Boss HP instead).