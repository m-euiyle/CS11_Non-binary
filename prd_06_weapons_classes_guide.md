# PRD 06: Weapons & Classes Guide (Combat Reference, Balance Pass)

**Module Owner:** `src/weapons.c`, `src/weapons.h`, `include/game_types.h` (reference tables only)
**Dependencies:** `raylib.h`, `raymath.h`, `entities.h`, `spatial_grid.h`, `items.h`
**Relationship to other PRDs:** Splits the *progression reference* out of [PRD 02](prd_02_combat_supplies_evo_system.md). PRD 02 spec'izes the **systems** (slots, drafts, crates, chests); this PRD spec'izes the **content**: weapon identity, class taxonomy, per-weapon deep dives, recommended builds, and a core balance pass.

---

## 1. Overview & Objective

1. Define every weapon as a distinct combat *identity* with a clear role, weakness, and growth curve, rather than nine interchangeable damage sticks.
2. Group weapons into player-facing **Classes** that drive supply pairing, run-item synergies, and draft expectations.
3. Apply a **core balance pass** so every class is viable early (minutes 0–2), mid (3–9), and late (10–15), and so each weapon's EVO is meaningfully better than a pure rank-5 grind.
4. Provide an in-fiction, in-HUD reference a player can read (Loadout screen + pause screen) instead of generic card text.

Damage model conventions used throughout this PRD:

- **Single-target DPS** = damage ÷ cooldown (per projectile).
- **Cone/AoE DPS** = single-target DPS × expected hits (pellets touching a target, enemies inside radius).
- Rank multiplier per level $L$: damage ×$(1 + 0.10 \cdot (L-1))$, cooldown ×$(1 - 0.03 \cdot (L-1))$ (unchanged from PRD 02).

---

## 2. Class Taxonomy

Four canonical classes map to the existing `AbilityCategory` enum. The class is the *primary grouping* the guide, UI, and synergy suggestions key off of.

| Class | `AbilityCategory` | Identity | Weapons | Paired Supplies | Run-Item Synergy |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Ranged** | `ABILITY_CATEGORY_RANGED` | Precision, aim, reach | Kunai, Shotgun, Lightning Emitter | Koga Ninja Scroll, Hi-Power Bullet, Energy Cube | **Deadeye** (Sniper Lens + Piercing Rounds) |
| **Melee** | `ABILITY_CATEGORY_MELEE` | Close-range pressure, risk-for-reward | Katana, Forcefield | Sharpening Stone, Energy Drink | **Vanguard** (Honed Edge + Guard Wraps) |
| **Explosive** | `ABILITY_CATEGORY_EXPLOSIVE` | Area denial, crowd clear, traps | Brick, Minefield | Fitness Guide, Trapmaster's Toolkit | *(none yet — see §7.4)* |
| **Summoner** | `ABILITY_CATEGORY_SUMMONER` | Passive uptime, autopilot, tank-adjacent | Guardian, Drone Array | Exo-Bracer, Drone Core | **Overclock** (Servo Harness + Drone Battery) |

Rules:

- A weapon belongs to exactly one class (immutable in code, via `WeaponDef.category`).
- Class membership does **not** gate anything mechanically today; §7.3 adds an optional **Class Affinity bonus** so class-focused builds feel intentional.
- The loadout screen and level-up cards should tag each weapon card with its class, colored per class: Ranged blue, Melee red, Explosive orange, Summoner teal (matching each weapon's `WeaponDef.color` family).

---

## 3. Weapon Catalog

### 3.1 Base Stat Sheet (current values, before §7.4 tuning)

All weapons: 6 equip slots, ranks 1–5, rank-5 + paired supply → Red Star EVO.

| Weapon | Class | Base CD (s) | Base Dmg | Base Cnt | Role | R1 single-target DPS |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| Kunai | Ranged | 0.80 | 14 | 1 | Reliable auto-target filler | 17.5 |
| Shotgun | Ranged | 1.10 | 9 | 5 | Front-cone burst, knockback | 40.9 (×pellets) |
| Lightning Emitter | Ranged | 1.90 | 35 | 1 | Screen-wide picks, boss chip | 18.4 |
| Katana | Melee | 1.05 | 24 | 1 | Aimed arc cleave | 22.9 (×hits) |
| Forcefield | Melee | 0.50 | 8 | 1 | Walk-into-them grind | 16.0 (aura) |
| Brick | Explosive | 1.60 | 30 | 1 | Aimed AoE denial | 18.8 (×AoE) |
| Minefield | Explosive | 5.50 | 28 | 2 | Zone control / chokes | burst 10.2 |
| Guardian | Summoner | 3.50 | 10 | 2 | Orbiting meat-shield shredder | 5.7 (uptime-based) |
| Drone Array | Summoner | 2.40 | 8 | 1 | Hovering escort fire | 3.3 |

### 3.2 Per-Weapon Deep Dives

Each entry lists: pattern, strength window, weakness, rank milestones (as implemented), EVO behavior, recommended pairing.

#### Ranged

- **Kunai → Spirit Shuriken** (EVO: `SUP_SCROLL`, XP-per-star)
  - *Pattern:* auto-aims nearest enemy via spatial grid; single kunai, no travel limit issues.
  - *Strength window:* everywhere — the safest early pick; its EVO turns it into a stream (0.06 s CD at 60% damage per blade, effectively pure DPS scaling for high-density waves).
  - *Weakness:* lowest per-hit damage of any ranged weapon; wasted against spread hordes without the EVO.
  - *Milestones:* R2 +12% blade speed; R3 +1 blade; R4 +1 pierce; R5 +1 blade & +1 pierce; L6 +1 pierce.
  - *Synergy:* Scroll (XP) makes Kunai the "engine" weapon — pick it on maps where XP is the bottleneck. Deadeye raises every other ranged weapon.

- **Shotgun → Gatling** (EVO: `SUP_BULLET`, ATK-per-star)
  - *Pattern:* 5-pellet cone along `facingDir`; strongest burst aimed at chases.
  - *Strength window:* minutes 0–5, best early weapon in the game; scales hard with Hi-Power Bullet.
  - *Weakness:* pellets miss dodgers/directionally-mistimed kites; useless behind you.
  - *Milestones:* R2 +12% pellet speed; R3 +2 pellets; R4 tighter spread; R5 +2 pellets & stronger knockback; L6 +2 bullets per volley (Gatling).
  - *EVO:* constant hose at 0.06 s CD, 70% damage — directional DPS that requires the player to face the flow of enemies.
  - *Fusion:* core of **Tempest Blades** (see §6).

- **Lightning Emitter → Supercell** (EVO: `SUP_CUBE`, cooldown-per-star)
  - *Pattern:* strikes $N$ random enemies inside the viewport; ignores walls/boundaries inside view.
  - *Strength window:* minutes 5+, excels vs swarms (each strike picks a different body) and bosses at range.
  - *Weakness:* random targeting can clump on already-doomed targets; early strikes are rare (1.9 s CD, 1 bolt).
  - *Milestones:* R2 +1 strike; R3 +1 strike; R4 +8 strike radius; R5 +1 strike & prioritize nearer threats; L6 +1 strike.
  - *EVO:* Supercell — strikes leave lingering electric `Zone` pools (tick damage).
  - *Fusion:* partner of **Thunderstorm** (see §6).

#### Melee

- **Katana → Blade Dance** (EVO: `SUP_SHARPENING_STONE`, melee-dmg-per-star)
  - *Pattern:* sweeping slash arc along `facingDir`; hits all enemies in the wedge.
  - *Strength window:* minute 3+, best when kiting *through* crowds (slash while running away is the survivor.io skill move).
  - *Weakness:* punishing to stand-still players — a miss hits nothing.
  - *Milestones:* R2 +12% reach; R3 +1 slash; R4 10% faster cooldown; R5 +1 slash; L6 +1 slash.
  - *EVO:* wider, faster radial blade dance — converts a cone into near-360° control.
  - *Synergy:* Sharpening Stone compounds melee scaling; Vanguard trades offense for survivability for the playstyle.

- **Forcefield → Pressure Forcefield** (EVO: `SUP_DRINK`, regen-per-star)
  - *Pattern:* constant damaging aura centered on the player, tick-rate driven (0.5 s).
  - *Strength window:* minutes 6+ — shines only when you *sit in the swarm*; anti-kite tool.
  - *Weakness:* zero range — the safer you play, the lower its effective DPS; overlaps Guardian's "tanky orbit" niche.
  - *Milestones:* R2 +8 bonus radius; R3 10% faster pulse; R4 15% slow; R5 +12 bonus radius & 25% slow; L6 +12 aura radius.
  - *EVO:* bigger-radius aura that slows enemies 40% — the slow makes it the glue for "stay in the fight" builds.

#### Explosive

- **Brick → Dumbbell** (EVO: `SUP_FITNESS`, max-HP-per-star)
  - *Pattern:* lobbed in a gravity arc toward `facingDir`, explodes on impact (AoE).
  - *Strength window:* minutes 2–8 — punishes packed corridors/clusters; the projectile leads, so aim ahead of movement.
  - *Weakness:* one target area per volley; single dodging boss rarely gets hit unless cornered.
  - *Milestones:* R2 +8 bonus blast radius; R3 +1 brick; R4 +12 radius & stronger knockback; R5 +1 brick; L6 +1 heavy weight per volley.
  - *EVO:* Dumbbell — 8 heavy weights thrown radially 360°, turning aimed denial into panic-button defense.
  - *Fusion:* core of **Thunderstorm** (see §6).

- **Minefield → Cluster Mines** (EVO: `SUP_TRAPMASTER_KIT`, mine-dmg-per-star)
  - *Pattern:* plants armed mines (`Mine.active` pool, 96 cap) that trigger on proximity; mines persist in the world.
  - *Strength window:* late game — rewards players who control *space* (doorways, corridors, boss arena edges); weakest in open plane early.
  - *Weakness:* 5.5 s cooldown, mines can be walked around; pays off only with movement patterns that funnel enemies.
  - *Milestones:* R2 +8 blast radius; R3 +1 mine; R4 faster arming & wider trigger; R5 +1 mine; L6 +1 mine.
  - *EVO:* cluster detonations split into additional blasts — converts single-mine kills into chain clears.

#### Summoner

- **Guardian → Defender** (EVO: `SUP_EXO`, duration-per-star)
  - *Pattern:* spinning tops orbit the player on a fixed radius (~105 px), contact damage with per-hit cooldown (`hitCd`).
  - *Strength window:* minutes 2+, its value *is* uptime — Exo-Bracer (duration) feeds it directly.
  - *Weakness:* lowest raw numbers in the game at R1; only worthwhile once orbiting coverage is continuous.
  - *Milestones:* R2 +0.45 s active duration; R3 +1 orb; R4 20% faster contact hits; R5 +1 orb; L6 +1 orb.
  - *EVO:* permanent uptime, knocks enemies back — the anti-crowd-bodyguard tool.

- **Drone Array → Sentinel Squadron** (EVO: `SUP_DRONE_CORE`, summoner-dmg-per-star)
  - *Pattern:* hovering drones positioned above the player fire at nearby enemies independently of the player's facing.
  - *Strength window:* minutes 1+ as a *background* DPS layer — its whole class advantage is "damage while you do something else."
  - *Weakness:* weakest single-source DPS early (3.3); drones cluster near the player, so long-range picks are lost.
  - *Milestones:* R2 +0.45 s firing uptime; R3 +1 drone; R4 faster firing & redeployment; R5 +1 drone; L6 +1 drone.
  - *EVO:* extra drones on the arc + faster fire.
  - *Synergy:* Overclock set is its class engine; Drone Core feeds both Summoner weapons.

---

## 4. Recommended Builds (Guide Content)

These are the four intended first-run trajectories. Level-up weight rules in PRD 02 (§2.5) already favor cross-category variety and prioritize EVO/fusion, so builds below are steering, not requirements.

1. **Sniper (Deadeye):** Kunai or Shotgun first → Lightning Emitter by minute 4. Pick Sniper Lens + Piercing Rounds from caches; target Deadeye (+15% ranged damage, +1 pierce for ranged). Supply path: Hi-Power Bullet for early shotgun dominance → Energy Cube for EVO cadence.
2. **Vanguard (Melee):** Katana early, Forcefield by minute 5. Honed Edge + Guard Wraps → Vanguard (+10% melee damage, −6% damage taken). Sharpening Stone unlocks Katana EVO; Energy Drink enables the slow-field grind.
3. **Overclocker (Summoner):** Guardian or Drone Array immediately (doubled new-weapon weights already favor them). Serveo Harness + Drone Battery → Overclock (+10% summoner damage, −5% CD). Exo-Bracer extends Guardian uptime.
4. **Demolisher (Explosive):** Brick by minute 2, Minefield in corridors. No dedicated synergy yet (see §7.4 proposal); Fitness Guide + Trapmaster's Toolkit carry the pairing role.

**Fusion-first plan:** Tempest Blades wants *both* Kunai and Shotgun at rank 5 (consumes Shotgun). Thunderstorm wants *both* Brick and Lightning at rank 5 (consumes Brick's slot for nothing — core is Brick). Players choosing fusion must accept losing the partner weapon before minute 10; the guide should say this out loud on the fusion card.

---

## 5. Supplies & EVO Reference

Supply pairing is per-weapon as coded in `kSupplyDefs`; per-star bonuses and EVO overrides are the source of truth in §3.2 and PRD 02 §2.3. Guide-relevant summary:

| Supply | Feeds class | Star effect (per star) |
| :--- | :--- | :--- |
| Koga Ninja Scroll | Ranged | +8% XP gain |
| Hi-Power Bullet | Ranged | +10% all weapon ATK |
| Energy Cube | Ranged | −8% weapon cooldowns |
| Sharpening Stone | Melee | +10% melee damage |
| Energy Drink | Melee | +1% max HP regen / 5s (regen flavor; Forcefield EVO adds 40% slow) |
| Trapmaster's Toolkit | Explosive | +10% Minefield damage |
| Fitness Guide | Explosive | +20% max HP |
| Exo-Bracer | Summoner | +10% effect duration |
| Drone Core | Summoner | +10% Summoner damage |

EVO eligibility is unchanged: `level == 5 && !isEvo && HasSupply(paired_supply)`, offered with weight 60 in drafts.

---

## 6. Fusion Reference

| Fusion | Core (survives at L6) | Partner (consumed) | Behavior |
| :--- | :--- | :--- | :--- |
| **Tempest Blades** | Kunai | Shotgun | Fires both weapon patterns: kunai stream + shotgun cone |
| **Thunderstorm** | Brick | Lightning Emitter | Lobbed explosives + lightning strikes |

- Both members must be at level 5; EVOs do not block fusion availability (a level-6 EVO'd weapon is no longer rank 5 eligible — document this on the draft card).
- Fused weapons keep the core's class for synergy purposes and gain the level-6 milestone from `ApplyWeaponLevel6Milestone()`.

---

## 7. Core Changes (Balance Pass)

Changes are scoped to `weapons.c` static tables plus two small APIs. Every value below is marked **current → proposed**; if the proposed value equals the current value, no code change is needed for that row.

### 7.1 Weapon base-stat tuning

Rationale: Guardian, Drone Array, and Minefield are weak in minutes 0–3 while Shotgun is dominant; Summoner/EVO paths need to be reachable, not just theoretically available. **Status: implemented** (values as of this revision).

| Weapon | Stat | Old → New | Rationale |
| :--- | :--- | :--- | :--- |
| Shotgun | base damage | 9 → **8** | Trim R1 dominance; still the cone king, Hi-Power Bullet still compounds it. |
| Lightning Emitter | base cooldown | 1.90 → **1.80** | Early ranged gap-filler; matches its "late-window" weakness only slightly. |
| Guardian | base damage | 10 → **11** | R1 orbit DPS 5.7 → 7.8; modest buff — Guardian is an uptime class, and Overclock/Exo-Bracer carry its scaling rather than flat base numbers. |
| Drone Array | base damage; cooldown | 8 → **10**; 2.40 → **2.20** | Background DPS should exist from minute 1; keeps Overclock meaningful early. |
| Minefield | base cooldown; trigger radius | 5.50 → **4.50**; base trigger radius ×**1.10** | Trapper payoff must arrive before the 15-minute run ends for non-corridor maps. |
| All others | — | unchanged | Balance holds. |

Guardrails: no weapon may exceed ~55 single-target DPS at rank 1 after tuning, and no class may have zero viable picks in minutes 0–2.

### 7.2 EVO behavior check-list

Confirmed good (no change): Kunai/Shotgun EVOs halve-plus cooldown; Brick EVO triples count; Lightning EVO enables Zone pools; Katana EVO converts cone→radial; Minefield EVO adds cluster blasts; Forcefield EVO adds the 40% slow; Guardian EVO adds permanent uptime. Not implemented (deferred): Drone Array EVO active-timer ×1.25 to mirror Exo-Bracer intent — revisit when tuning summoner uptime.

### 7.3 New: Class Affinity bonus — **implemented**

Mechanical identity for the classes, cheap to implement and fully data-driven:

- **Rule:** owning **3+ weapons** of one class grants that class's weapons **+8% damage and −5% cooldown**; owning **2** grants nothing (guide shows the threshold progress on the Loadout screen).
- **API:** `int ClassWeaponCount(const Player *p, AbilityCategory cat)` and `void RefreshClassAffinity(Player *p)` in `weapons.c`, plus `ClassAffineAtkMult`/`ClassAffineCdMult` accessors; multipliers are held in `Player.classAffineAtkMult[] / classAffineCdMult[]`, refreshed inside `RecalcPlayerStats()`, and applied live in `EffDamage()` / `EffCooldown()` so picking, swapping, or fusing weapons updates instantly.
- This interacts correctly with fusion (consumed partner removes a class member; e.g., consuming Shotgun drops Ranged to 2 if only Kunai remains, deactivating affinity — flag this on the fusion card text).

### 7.4 Proposed Explosive synergy (future PRD 02 follow-up, out of scope here)

The Trapper item effects (`RUN_ITEM_EFFECT_TRAP_TRIGGER`, `RUN_ITEM_EFFECT_LURE`, etc.) exist in `items.h` but no item of that family ships. Candidate for a later pass: **Snake Pit** synergy (a mine-item pair) so the Explosive class gets a complete synergy arc. Recorded as a TODO item, not implemented by this PRD.

- In-play HUD: a **class roster** lives under the synergy list on the passive-item panel, showing `<Class> n/3` per equipped class, turning green with `ACTIVE` once 3+ weapons of that class are equipped (threshold copy included in the header). This feeds §7.3. The separate loadout/menu screen class panel remains a follow-up.
- Level-up cards: append class tag + one-line role ("Ranged · picks off screen threats"). *(pending)*
- Fusion cards: show "consumes partner — you lose `<partner weapon>`". *(pending)*

---

## 8. C Data Structures & API Delta

`Player` gains per-category affinity multipliers:

```c
/* game_types.h — Player additions */
float classAffineAtkMult[ABILITY_CATEGORY_COUNT];
float classAffineCdMult[ABILITY_CATEGORY_COUNT];
```

`weapons.h` additions (all implemented in `weapons.c`):

```c
int   ClassWeaponCount(const Player *p, AbilityCategory cat);   /* -1 = not a stat-bearing category */
void  RefreshClassAffinity(Player *p);                          /* folded into RecalcPlayerStats */
float ClassAffineAtkMult(const Player *p, AbilityCategory cat);
float ClassAffineCdMult(const Player *p, AbilityCategory cat);
```

`RefreshWeaponStats()` keeps its existing contract (recompute from rank + isEvo + isFusion); affinity is **not** baked into base stats — it is applied on top at fire time in `EffDamage()` / `EffCooldown()` via the refreshed per-category multipliers, so rank-ups, fusion, and supply changes stay independent. `ClassWeaponCount()` counts a fused weapon by its core `WeaponId`, so fusion consumption correctly drops the old class count. On giving a weapon (`GiveWeapon`), `RecalcPlayerStats()` re-runs so the new weapon counts toward affinity immediately.

---

## 9. Acceptance Criteria

1. Every weapon displays class, role line, and (fused/evolved) state in level-up drafts and the in-play class roster. *(class roster shipped; card tags pending)*
2. Tuned values in §7.1 are applied in `kWeaponDefs`, and a rank-1 run with Shotgun picks remains sub-35 single-target DPS while Drone Array/Guardian/Minefield stay viable from minute 1.
3. Three matching-category equipped weapons apply the §7.3 affinity bonus (+8% damage, −5% cooldown) through `RecalcPlayerStats()` for both damage and cooldown effects; dropping below three removes it immediately (e.g., via fusion consumption).
4. Fusion cards name both required weapons, identify the consumed partner, and the fusion result shows both attack patterns for the run's remaining time.
5. EVO remains gated on paired supply at rank 5, weighted 60 in drafts; all 9 EVO behaviors in §3.2 are reachable in a 15-minute run on any of the three map archetypes.
6. PRD 02's draft weights (`12` rank-up / `10` new-off-category / `8` new-same-category / doubled Summoner new-weapon) are unchanged — this PRD only tunes weapon stats and presentation, never draft weighting.