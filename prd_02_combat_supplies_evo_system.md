# PRD 02: Combat, Ability Progression, Supplies & Run Items

**Module Owner:** `src/weapons.c`, `src/weapons.h`  
**Dependencies:** `raylib.h`, `raymath.h`, `entities.h`, `spatial_grid.h`

---

## 1. Overview & Objective
Implement the combat progression loop with **6 equipped ability slots**, **6 paired-supply slots**, and a separate **6-slot passive run-item inventory**. All nine weapons are abilities. Abilities and paired supplies rank from 1 to 5; a rank-5 ability with its paired supply can unlock a **Red Star EVO**. Run items are independent passive bonuses, rank from 1 to 3, and come only from item caches and chests.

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
| `WPN_DRONE_ARRAY` | Drone Array | Hovering drones fire at nearby enemies from a fixed arc above the player | **Sentinel Squadron** | Adds drones to the overhead arc and fires faster |
| `WPN_KATANA` | Katana | Sweeping slashes follow `facingDir` | **Blade Dance** | Wider, faster radial blade attacks |
| `WPN_MINEFIELD` | Minefield | Places proximity-triggered mines | **Cluster Mines** | Detonations split into additional blasts |

### 2.3 Passive Supplies & EVO Pairing Table
| Supply ID | Name | Per-Star Stat Bonus (+1 to +5 Stars) | Unlocks EVO For |
| :--- | :--- | :--- | :--- |
| `SUP_SCROLL` | Koga Ninja Scroll | $+8\%$ XP Gain per star | `WPN_KUNAI` |
| `SUP_BULLET` | Hi-Power Bullet | $+10\%$ All Weapon ATK per star | `WPN_SHOTGUN` |
| `SUP_DRINK` | Energy Drink | $+1\%$ Max HP Regen every 5s per star | `WPN_FORCEFIELD` |
| `SUP_EXO` | Exo-Bracer | $+10\%$ Weapon Effect Duration per star | `WPN_GUARDIAN` |
| `SUP_FITNESS` | Fitness Guide | $+20\%$ Max HP per star | `WPN_BRICK` |
| `SUP_CUBE` | Energy Cube | $-8\%$ All Weapon Cooldowns per star | `WPN_LIGHTNING` |
| `SUP_DRONE_CORE` | Drone Core | $+10\%$ Summoner damage per star | `WPN_DRONE_ARRAY` |
| `SUP_SHARPENING_STONE` | Sharpening Stone | $+10\%$ Melee damage per star | `WPN_KATANA` |
| `SUP_TRAPMASTER_KIT` | Trapmaster's Toolkit | $+10\%$ Minefield damage per star | `WPN_MINEFIELD` |

### 2.4 EVO Eligibility & Level-Up Draft Pool
* **Condition:** `weapon.level == 5 && !weapon.isEvo && HasSupply(player, weapon.requiredSupply)`.
* When eligible, offer the **Red Star EVO** card in the weapon-only `STATE_LEVEL_UP` draft. Its paired supply can be earned from a timed supply crate or a **Lucky Chest**.

### 2.5 Level-Up Choices & Weapon Fusion
* Each level-up presents up to three distinct weapon choices: new weapons, weapon ranks, and eligible evolutions/fusions, with no class/category sections or filters. Supply cards are excluded from level-up drafts. If no weapon choices remain, each pending level-up grants 75 gold instead of displaying non-weapon cards.
* Balance weapon rank-ups and new unlocks with weights of 12 per eligible rank-up, 10 for an unowned weapon in a different category, and 8 for one in an already-owned category. Initial weapon choices have weight 8. Guardian and Drone Array new-weapon weights are doubled to make these summoner weapons appear more often. Eligible EVOs (weight 60) and fusions (weight 45) remain prioritized.
* Supply crates spawn every 120 seconds of active play when the player can still gain a supply. They spawn near the player and open a draft of up to three distinct supply cards; choosing one immediately unlocks or upgrades that supply. Crates remain in the world until collected and are included with chests in the chest tracker. Supply cards in crates favor the paired supply for weapons at level 4 or higher (weight 30); other supply unlocks and upgrades have weight 9.
* Lucky Chest rolls contain only supply cards plus the chest's existing bonus gold; they no longer roll weapon, EVO, or item rewards. If no supplies remain available, the chest shows no supply cards but still grants its bonus gold.
* Weapon rank-up cards are locked until that weapon is equipped; only equipped weapon slots can generate rank-up cards. If a weapon upgrade card refers to an unequipped weapon, replace it with that weapon's base unlock card. New unlock cards show the item's actual description rather than generic suggestion text.
* Weapon ranks 2–5 each grant a weapon-specific milestone, alongside +10% damage and -3% cooldown per rank. Reaching level 6 through EVO or fusion adds the final milestone below; level 6 is not a separate draft rank. Rank effects are recalculated from the weapon's current rank (not accumulated by mutation).
* Rank milestones (level 6 is applied when the weapon EVOs or fuses):

| Weapon | Rank 2 | Rank 3 | Rank 4 | Rank 5 | Level 6 final milestone |
|---|---|---|---|---|---|
| Kunai | +12% blade speed | +1 blade | +1 pierce per blade | +1 blade and +1 pierce | +1 pierce |
| Shotgun | +12% pellet speed | +2 pellets | Tighter spread | +2 pellets and stronger knockback | Gatling fires +2 bullets per volley |
| Forcefield | +8 bonus radius | 10% faster damage pulse | 15% slow | +12 bonus radius and 25% slow | +12 aura radius |
| Guardian | +0.45 s active duration | +1 orb | 20% faster contact hits | +1 orb | +1 orb |
| Brick | +8 bonus blast radius | +1 brick | +12 bonus radius and stronger knockback | +1 brick | +1 heavy weight per volley |
| Lightning Emitter | +1 strike | +1 strike | +8 strike radius | +1 strike and prioritize nearer threats | +1 strike |
| Drone Array | +0.45 s firing uptime | +1 hovering drone | Faster firing and redeployment | +1 hovering drone | +1 hovering drone |
| Katana | +12% reach | +1 slash | 10% faster cooldown | +1 slash | +1 slash |
| Minefield | +8 blast radius | +1 mine | Faster arming and wider trigger | +1 mine | +1 mine |
* Weapon-to-weapon fusion is offered when both members of a curated recipe reach level 5. Selecting the fusion transforms the recipe's core weapon to level 6 and consumes its partner, freeing that weapon slot. Paired-supply EVOs remain available as a separate progression path.
* Initial fusion recipes:
  * **Tempest Blades:** Kunai (core) + Shotgun (consumed partner); fires both weapon patterns.
  * **Thunderstorm:** Brick (core) + Lightning Emitter (consumed partner); combines lobbed explosives and lightning strikes.
* Fusion cards identify both required weapons, and an unavailable or already-fused recipe is not offered.

### 2.6 Passive run items
* Ability categories remain relevant to weapon/item effects, but level-up offers are not separated or filtered by category.
* Items use a distinct six-slot inventory and do not appear in ordinary level-up or Lucky Chest drafts. Item-cache drops open a three-card item choice.
* Item caches drop from destructible props at a low rate and are rate-limited. Caches are not spawned when the item inventory is full and every owned item is rank 3.
* Items rank from 1 to 3. Duplicate item rewards raise rank; new item rewards require a free slot. Item effects update immediately.

| Playstyle | Passive items | Effect per rank |
|---|---|---|
| Summoner | Servo Harness | Summoner cooldown -5% |
| Summoner | Drone Battery | Summoner damage +10% |
| Summoner | Recall Beacon | Summon uptime +10% |
| Ranged | Sniper Lens | Ranged damage +8% |
| Ranged | Piercing Rounds | Ranged projectiles pierce +1 target |
| Ranged | Quickloader | Ranged cooldown -5% |
| Melee | Honed Edge | Melee damage +10% |
| Melee | Guard Wraps | Damage taken -4% (capped at 20%) |
| Melee | Blood Sigil | Melee hits heal 1% of base damage per rank |
| Trapper | Tripwire Kit | Mine trigger radius +12% |
| Trapper | Quick-Set Mechanism | Mine arming and deployment cooldown -8% |
| Trapper | Lure Beacon | Attracts nearby mobs toward active mines within 110 units per rank |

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

typedef struct {
    RunItemId id;
    int rank;               // 1..3
} RunItemSlot;

void UpdateWeapons(GameWorld *world, float dt);
bool IsWeaponEvoEligible(const Player *p, int weaponSlotIndex);
void EvolveWeapon(Player *p, int weaponSlotIndex);
```

---

## 4. Acceptance Criteria
1. Paired supplies dynamically recalculate effective cooldowns, damage, and durations across all equipped abilities immediately upon selection.
2. A 5-Star weapon cannot evolve unless its paired passive supply is currently owned in one of the 6 supply slots.
3. Directional weapons (`Shotgun`, `Katana`) accurately follow `facingDir`, while auto-targeted weapons (`Kunai`) query the spatial grid for the closest enemy.
4. Level-up drafts offer exactly three distinct cards; weapon rank-ups are generated only for equipped weapons, and any rank-up for an unequipped weapon resolves to its base unlock card.
5. A fusion is available only when both recipe weapons are at level 5; applying it consumes the partner slot and gives the core weapon the recipe's fused attack behavior.
6. Level-up drafts offer only weapon cards without separate category sections or filters; paired supplies are earned from timed supply crates and supply-only Lucky Chests.
7. Run items are separate from supplies, never appear in ordinary level-up drafts, and cannot exceed six slots or rank 3.
8. Item caches and chests can grant items; full, fully ranked inventories do not produce unusable item rewards.