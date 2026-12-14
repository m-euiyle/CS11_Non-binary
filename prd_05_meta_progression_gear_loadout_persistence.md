# PRD 05: Meta-Progression, 6-Slot Gear Loadout & Binary Save System

**Module Owner:** `src/save_system.c`, `src/save_system.h`, `src/ui.c`  
**Dependencies:** `raylib.h`, `game_types.h`

---

## 1. Overview & Objective
Provide *Survivor.io*'s out-of-run progression loop: a pre-run equipment loadout screen featuring **6 Gear Slots**, rarity tiers, gold upgrades, chapter selection, and persistent binary serialization using raylib's file I/O API.

---

## 2. Functional Requirements

### 2.1 6-Slot Equipment System (`EquipmentSlot`)
Before entering a stage (`STATE_LOADOUT`), the player equips one item in each of the 6 slots:
1. **Weapon** (Determines starting Level-1 active weapon in-run + flat ATK)
2. **Necklace** (Flat ATK + passive skill bonus perk)
3. **Gloves** (Flat ATK + critical strike chance/damage perk)
4. **Armor** (Flat Max HP + revive-once-per-run perk at Epic+)
5. **Belt** (Flat Max HP + shield/heal boost perk)
6. **Shoes** (Flat Max HP + base movement speed bonus)

### 2.2 Rarity Tiers & Upgrading
* **Rarity Tiers:** `RARITY_COMMON` (Gray), `RARITY_GOOD` (Green), `RARITY_BETTER` (Blue), `RARITY_EXCELLENT` (Purple), `RARITY_EPIC` (Yellow), `RARITY_LEGEND` (Red).
* Players spend persistent **Gold** and **Design Blueprints** earned from runs to level up equipped items, directly increasing `player.baseAtk` and `player.maxHp` at `InitGameWorld()`.

### 2.3 Binary Save & Load (`save.dat`)
* **File Versioning:** Include a `uint32_t magicHeader` (`0x53555256`) and `uint32_t version` at the top of `SaveData` to prevent crashes if struct layouts change.
* **Raylib Persistence API:**
  * Use `FileExists("save.dat")` and `LoadFileData("save.dat", &bytesRead)` on boot (remembering to call `UnloadFileData()`).
  * Use `SaveFileData("save.dat", &saveData, sizeof(SaveData))` whenever gear is upgraded or a run ends (Victory or Game Over).

---

## 3. C Data Structures & API Contract

```c
typedef enum {
    GEAR_SLOT_WEAPON = 0,
    GEAR_SLOT_NECKLACE,
    GEAR_SLOT_GLOVES,
    GEAR_SLOT_ARMOR,
    GEAR_SLOT_BELT,
    GEAR_SLOT_SHOES,
    GEAR_SLOT_COUNT
} GearSlotType;

typedef enum {
    RARITY_COMMON,
    RARITY_GOOD,
    RARITY_BETTER,
    RARITY_EXCELLENT,
    RARITY_EPIC,
    RARITY_LEGEND
} GearRarity;

typedef struct {
    bool owned;
    int itemId;
    GearSlotType slot;
    GearRarity rarity;
    int level;
    int baseStatValue;      // ATK for top 3 slots, HP for bottom 3 slots
} GearItem;

typedef struct {
    uint32_t magic;
    uint32_t version;
    int gold;
    int gems;
    int highestChapterUnlocked;
    int selectedChapter;
    GearItem equipped[GEAR_SLOT_COUNT];
    GearItem inventory[64];
} SaveData;

bool LoadPlayerSave(SaveData *outSave);
bool WritePlayerSave(const SaveData *save);
void ApplyLoadoutToPlayer(const SaveData *save, Player *player);
```

---

## 4. Acceptance Criteria
1. Launching the game for the first time without `save.dat` initializes a clean default profile with a Common Kunai and creates `save.dat` cleanly.
2. Upgrading gear in the loadout screen deducts gold, persists across application restarts, and visibly increases starting HP/damage inside the next run.
3. Corrupted or mismatched `magic`/`version` headers gracefully fall back to default save initialization without segmentation faults.