# PRD 04: 15-Minute Wave Director & Locked Boss Arenas

**Module Owner:** `src/wave_director.c`, `src/wave_director.h`  
**Dependencies:** `raylib.h`, `raymath.h`, `entities.h`, `map.h`

---

## 1. Overview & Objective
Orchestrate the scripted 15-minute combat pacing of a *Survivor.io* chapter, including enemy stat scaling, timed horde/encirclement rushes, locked perimeter Boss fights at 5:00, 10:00, and 15:00, and the supply-only **Lucky Chest** slot-machine reward screen.

---

## 2. Functional Requirements

### 2.1 Chapter Timeline (`runTimer`)
* **0:00 – 15:00 Continuous Scaling:** Enemy spawn interval decreases and enemy HP/ATK scale according to a per-minute wave table (`WaveConfig waves[15]`).
* **Player-Level Scaling:** Newly spawned enemies and bosses also gain 5% HP and attack damage per player level above level 1, capped at +100%. This stacks with chapter and wave scaling; enemies already active are unchanged.
* **Swarm Rushes (3:00, 7:00, 11:00):**
  * **Horde Flood:** Spawns $150+$ fast, low-HP enemies (e.g., Bats/Zombies) from screen edges over 10 seconds.
  * **Encirclement Ring:** Spawns a closed circle of tough enemies ($R = 550\text{ px}$ around player) that slowly contracts inward, forcing the player to blast an escape gap.

### 2.2 Locked Boss Arena Sequence (5:00, 10:00, 15:00)
When `runTimer` crosses a boss timestamp:
1. **Arena Lockdown:**
   * Despawn or push back all standard enemies outside the arena bounds.
   * Spawn a visible red laser/hazard perimeter (`Rectangle arenaBounds`, e.g., $800 \times 800\text{ px}$ centered on the player).
   * Constrain `player.position` strictly inside `arenaBounds` until the boss dies.
2. **Boss AI & Telegraphed Attacks:**
   * Draw a compact world-space HP bar directly below the boss.
   * Add a colored aura, a pulsing danger-radius ring during `BOSS_TELEGRAPH`, and an expanding impact ring during `BOSS_ATTACK`. Briefly flash the boss when damaged.
   * **State Machine:** `BOSS_IDLE` $\rightarrow$ `BOSS_TELEGRAPH` (draws the warning ring for $1.0\text{ s}$) $\rightarrow$ `BOSS_ATTACK` (dash charge, radial bullet spiral, or jump slam) $\rightarrow$ `BOSS_COOLDOWN`.
3. **Boss Defeat & Lucky Chest (`STATE_CHEST_ROLL`):**
   * Remove `arenaBounds` lockdown.
   * Spawn a **Lucky Chest** pickup at the boss's death location.
   * Collecting the chest transitions to `STATE_CHEST_ROLL`, animating a 1-, 3-, or 5-card supply-only slot roll and awarding bonus gold.
   * Defeating the **15:00 Final Boss** triggers `STATE_VICTORY`.

---

## 3. C Data Structures & API Contract

```c
typedef enum {
    BOSS_STATE_IDLE,
    BOSS_STATE_TELEGRAPH,
    BOSS_STATE_ATTACKING,
    BOSS_STATE_RECOVER
} BossAIState;

typedef struct {
    bool active;
    int bossId;
    Vector2 position;
    Vector2 targetPos;
    float radius;
    int hp;
    int maxHp;
    BossAIState aiState;
    float stateTimer;
    Rectangle arenaBounds;
} BossEntity;

void UpdateWaveDirector(GameWorld *world, float dt);
void StartBossFight(GameWorld *world, int bossId);
void UpdateBossFight(GameWorld *world, float dt);
```

---

## 4. Acceptance Criteria
1. At 5:00, 10:00, and 15:00, the player is visibly boxed into a bounded arena and cannot flee off-screen.
2. Every boss attack displays a clear ground telegraph indicator at least $0.8\text{ s}$ before damage is dealt.
3. Defeating the 5:00 and 10:00 bosses drops a Lucky Chest, unlocks the arena perimeter, and resumes the wave timer cleanly.