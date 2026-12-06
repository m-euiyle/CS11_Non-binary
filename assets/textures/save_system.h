#ifndef SAVE_SYSTEM_H
#define SAVE_SYSTEM_H

#include "game_types.h"

#define SAVE_FILE_PATH   "save.dat"
#define SAVE_MAGIC       0x53555256u      /* "SURV" */
#define SAVE_VERSION     1u               /* bump whenever SaveData / GearItem layout changes */
#define INVENTORY_SIZE   64
#define GEAR_MAX_LEVEL   30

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
    RARITY_LEGEND,
    RARITY_COUNT
} GearRarity;

typedef struct {
    bool         owned;
    int          itemId;          /* weapon slot: WeaponId; others: cosmetic variant 0..3 */
    GearSlotType slot;
    GearRarity   rarity;
    int          level;
    int          baseStatValue;   /* ATK for top 3 slots, HP for bottom 3 slots */
} GearItem;

typedef struct {
    uint32_t magic;
    uint32_t version;
    int      gold;
    int      gems;
    int      blueprints;          /* "Design Blueprints" */
    int      highestChapterUnlocked;
    int      selectedChapter;
    GearItem equipped[GEAR_SLOT_COUNT];
    GearItem inventory[INVENTORY_SIZE];
} SaveData;

/* ---- persistence (raylib FileExists / LoadFileData / SaveFileData) -------- */
bool LoadPlayerSave(SaveData *outSave);            /* false => default profile was created */
bool WritePlayerSave(const SaveData *save);
void InitDefaultSave(SaveData *save);

/* ---- gear helpers ---------------------------------------------------------- */
int         GearStat(const GearItem *g);           /* current ATK/HP provided by the item */
int         GearUpgradeCostGold(const GearItem *g);
int         GearUpgradeCostBlueprints(const GearItem *g);
bool        TryUpgradeGear(SaveData *save, GearItem *g);   /* deducts currency + saves */
const char *GearItemName(const GearItem *g);
const char *GearSlotName(GearSlotType slot);
const char *RarityName(GearRarity r);
Color       RarityColor(GearRarity r);
const char *GearPerkText(const GearItem *g);
void        GetLoadoutTotals(const SaveData *save, int *outAtk, int *outHp);
bool        SwapEquippedWithInventory(SaveData *save, GearSlotType slot, int *cursor);

/* ---- run integration ------------------------------------------------------- */
void ApplyLoadoutToPlayer(const SaveData *save, Player *player);
void FinalizeRunRewards(const GameWorld *world, SaveData *save, RunSummary *out);

#endif /* SAVE_SYSTEM_H */
