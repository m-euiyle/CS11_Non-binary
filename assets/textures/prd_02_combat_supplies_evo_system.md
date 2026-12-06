# PRD 02: Combat, Dual-Slot Inventory & EVO Evolution System

**Module Owner:** `src/weapons.c`, `src/weapons.h`  
**Dependencies:** `raylib.h`, `raymath.h`, `entities.h`, `spatial_grid.h`

---

## 1. Overview & Objective
Implement *Survivor.io*'s signature dual-inventory progression loop: **6 Active Weapon Slots** and **6 Passive Supply Slots**. Each item levels from 1 to 5 Stars, and combining a 5-Star Active Weapon with its corresponding Passive Supply unlocks a **Red Star EVO** transformation.

---

## 2. Functional Requirements

### 2.1 Dual 6-Slot Inventory
* **Active Weapons (`Weapon weapons[6]`):** Automatically execute attacks based on individual cooldown timers (`timer <= 0.0f`).
* **Passive Supplies (`Supply supplies[6]`):** Stat-modifying items that scale all active weapons or player attributes globally.

### 2.2 Weapon Archetypes & Targeting Rules
| Weapon ID | Base Name | Targeting Logic | EVO Name (Red Star) | EVO Behavior |
| :--- | :--- | :--- | :--- | :--- |
| `WPN_KUNAI` | Kunai | Auto-aims nearest active enemy | **Spirit Shuriken** | Continuous rapid-fire stream, zero cooldown |
| `WPN_SHOTGUN` | Shotgun | Fires 5-pellet cone along `facingDir` | **Gatling** | Continuous high-velocity bullet hose along `facingDir` |
| `WPN_FORCEFIELD` | Forcefield | Constant circular AoE centered on player | **Pressure Forcefield** | Larger radius, applies 40% movement slow to enemies |
| `WPN_GUARDIAN` | Guardian | Spinning tops orbiting player at fixed radius | **Defender** | Permanent uptime (no despawn), knocks back mobs |
| `WPN_BRICK` | Brick | Lobbed upward with gravity arc | **Dumbbell** | Fires 8 heavy weights radially in $360^\circ$ |
| `WPN_LIGHTNING` | Lightning Emitter | Strikes $N$ random enemies inside viewport | **Supercell** | Leaves lingering electric AoE pools on impact |

### 2.3 Passive Supplies & EVO Pairing Table
| Supply ID | Name | Per-Star Stat Bonus (+1 to +5 Stars) | Unlocks EVO For |
| :--- | :--- | :--- | :--- |
| `SUP_SCROLL` | Koga Ninja Scroll | $+8\%$ XP Gain per star | `WPN_KUNAI` |
| `SUP_BULLET` | Hi-Power Bullet | $+10\%$ All Weapon ATK per star | `WPN_SHOTGUN` |
| `SUP_DRINK` | Energy Drink | $+1\%$ Max HP Regen every 5s per star | `WPN_FORCEFIELD` |
| `SUP_EXO` | Exo-Bracer | $+10\%$ Weapon Effect Duration per star | `WPN_GUARDIAN` |
| `SUP_FITNESS` | Fitness Guide | $+20\%$ Max HP per star | `WPN_BRICK` |
| `SUP_CUBE` | Energy Cube | $-8\%$ All Weapon Cooldowns per star | `WPN_LIGHTNING` |

### 2.4 EVO Eligibility & Level-Up Draft Pool
* **Condition:** `weapon.level == 5 && !weapon.isEvo && HasSupply(player, weapon.requiredSupply)`.
* When eligible, replace standard level-up options for that weapon with its **Red Star EVO** card in the `STATE_LEVEL_UP` draft or guarantee it inside a Boss **Lucky Chest**.

### 2.5 Level-Up Choices & Weapon Fusion
* Each level-up presents three distinct choices from a balanced pool of new weapons, weapon ranks, supplies, and eligible evolutions. Surface a new weapon while a weapon slot is available without making every early draft three new weapons.
* Weapon-to-weapon fusion is offered when both members of a curated recipe reach level 5. Selecting the fusion transforms the recipe's core weapon to level 6 and consumes its partner, freeing that weapon slot. Paired-supply EVOs remain available as a separate progression path.
* Initial fusion recipes:
  * **Tempest Blades:** Kunai (core) + Shotgun (consumed partner); fires both weapon patterns.
  * **Thunderstorm:** Brick (core) + Lightning Emitter (consumed partner); combines lobbed explosives and lightning strikes.
* Fusion cards identify both required weapons, and an unavailable or already-fused recipe is not offered.

---

## 3. C Data Structures & API Contract

```c
typedef struct {
    WeaponId id;
    SupplyId requiredSupply;
    int level;              // 1..5, or 6 when EVO'd or fused
    bool isEvo;
    bool isFusion;
    WeaponId fusionPartner;
    float baseCooldown;
    float cooldownTimer;
    float baseDamage;
    int projectileCount;
} WeaponSlot;

typedef struct {
    SupplyId id;
    int level;              // 1..5
} SupplySlot;

void UpdateWeapons(GameWorld *world, float dt);
bool IsWeaponEvoEligible(const Player *p, int weaponSlotIndex);
void EvolveWeapon(Player *p, int weaponSlotIndex);
```

---

## 4. Acceptance Criteria
1. Passive supplies dynamically recalculate effective cooldowns, damage, and durations across all equipped weapons immediately upon selection.
2. A 5-Star weapon cannot evolve unless its paired passive supply is currently owned in one of the 6 supply slots.
3. Directional weapons (`Shotgun`, `Katana`) accurately follow `facingDir`, while auto-targeted weapons (`Kunai`) query the spatial grid for the closest enemy.
4. Level-up drafts offer three distinct cards and surface an unowned weapon while an active weapon slot is open.
5. A fusion is available only when both recipe weapons are at level 5; applying it consumes the partner slot and gives the core weapon the recipe's fused attack behavior.