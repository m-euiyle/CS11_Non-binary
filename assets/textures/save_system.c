/* ============================================================================
 *  save_system.c -- Meta-progression, 6-slot gear and binary persistence
 * ========================================================================== */
#include "save_system.h"
#include "weapons.h"

static const float kRarityMult[RARITY_COUNT] = { 1.0f, 1.6f, 2.4f, 3.5f, 5.0f, 7.5f };
static const char *kRarityNames[RARITY_COUNT] = { "Common", "Good", "Better", "Excellent", "Epic", "Legend" };
static const Color kRarityColors[RARITY_COUNT] = {
    { 165, 165, 165, 255 },   /* Common    - gray   */
    {  80, 200,  90, 255 },   /* Good      - green  */
    {  70, 140, 255, 255 },   /* Better    - blue   */
    { 170,  90, 230, 255 },   /* Excellent - purple */
    { 250, 210,  60, 255 },   /* Epic      - yellow */
    { 235,  60,  60, 255 }    /* Legend    - red    */
};
static const char *kSlotNames[GEAR_SLOT_COUNT] = { "Weapon", "Necklace", "Gloves", "Armor", "Belt", "Shoes" };
static const char *kGearNames[GEAR_SLOT_COUNT][4] = {
    { NULL, NULL, NULL, NULL },
    { "Jade Pendant", "Ruby Choker", "Star Locket", "Dragon Torque" },
    { "Work Gloves",  "Combat Gloves", "Gauntlets",  "Shadow Grips" },
    { "Padded Vest",  "Kevlar Vest",   "Plate Armor", "Aegis Suit" },
    { "Utility Belt", "Leather Belt",  "Champion Belt", "Power Girdle" },
    { "Sneakers",     "Combat Boots",  "Wind Runners", "Jet Boots" }
};

/* ---- perk formulas (shared by UI text and ApplyLoadoutToPlayer) ------------ */
static float PerkXp(const GearItem *g)        { return 0.03f * (float)(g->rarity + 1); }
static float PerkCritChance(const GearItem *g){ return 0.03f * (float)(g->rarity + 1); }
static float PerkCritMult(const GearItem *g)  { return 1.5f + 0.1f * (float)g->rarity; }
static float PerkHeal(const GearItem *g)      { return 0.08f * (float)(g->rarity + 1); }
static float PerkSpeed(const GearItem *g)     { return 0.02f * (float)(g->rarity + 1); }

/* ---------------------------------------------------------------------------- */
static GearItem MakeGearItem(GearSlotType slot, int itemId, GearRarity rarity, int level)
{
    GearItem g;
    memset(&g, 0, sizeof(g));
    g.owned = true;
    g.itemId = itemId;
    g.slot = slot;
    g.rarity = rarity;
    g.level = level;
    float base = (slot <= GEAR_SLOT_GLOVES) ? 10.0f : 30.0f;      /* ATK slots : HP slots */
    g.baseStatValue = (int)(base * kRarityMult[rarity]);
    return g;
}

void InitDefaultSave(SaveData *s)
{
    memset(s, 0, sizeof(*s));                                      /* zero padding => stable file bytes */
    s->magic = SAVE_MAGIC;
    s->version = SAVE_VERSION;
    s->gold = 400;
    s->gems = 0;
    s->blueprints = 6;
    s->highestChapterUnlocked = 1;
    s->selectedChapter = 1;
    s->equipped[GEAR_SLOT_WEAPON] = MakeGearItem(GEAR_SLOT_WEAPON, WPN_KUNAI, RARITY_COMMON, 1);   /* Common Kunai */
    for (int slot = GEAR_SLOT_NECKLACE; slot < GEAR_SLOT_COUNT; slot++) {
        s->equipped[slot] = MakeGearItem((GearSlotType)slot, 0, RARITY_COMMON, 1);
    }
}

/* ---- validation: never trust bytes read from disk -------------------------- */
static bool ItemIsValid(const GearItem *g, bool mustBeOwned, int expectedSlot)
{
    if (!g->owned) return !mustBeOwned;
    if ((int)g->slot < 0 || (int)g->slot >= GEAR_SLOT_COUNT) return false;
    if (expectedSlot >= 0 && (int)g->slot != expectedSlot) return false;
    if ((int)g->rarity < 0 || (int)g->rarity >= RARITY_COUNT) return false;
    if (g->level < 1 || g->level > GEAR_MAX_LEVEL) return false;
    int maxId = (g->slot == GEAR_SLOT_WEAPON) ? (WPN_COUNT - 1) : 3;
    if (g->itemId < 0 || g->itemId > maxId) return false;
    if (g->baseStatValue < 0 || g->baseStatValue > 100000) return false;
    return true;
}

static bool SaveIsValid(const SaveData *s)
{
    if (s->magic != SAVE_MAGIC || s->version != SAVE_VERSION) return false;
    if (s->gold < 0 || s->gems < 0 || s->blueprints < 0) return false;
    if (s->highestChapterUnlocked < 1 || s->highestChapterUnlocked > MAX_CHAPTERS) return false;
    if (s->selectedChapter < 1 || s->selectedChapter > s->highestChapterUnlocked) return false;
    for (int i = 0; i < GEAR_SLOT_COUNT; i++) {
        if (!ItemIsValid(&s->equipped[i], true, i)) return false;
    }
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (!ItemIsValid(&s->inventory[i], false, -1)) return false;
    }
    return true;
}

/* ---- raylib binary persistence --------------------------------------------- */
bool WritePlayerSave(const SaveData *save)
{
    return SaveFileData(SAVE_FILE_PATH, (void *)save, (int)sizeof(SaveData));
}

bool LoadPlayerSave(SaveData *outSave)
{
    bool ok = false;

    if (FileExists(SAVE_FILE_PATH)) {
        int bytesRead = 0;
        unsigned char *data = LoadFileData(SAVE_FILE_PATH, &bytesRead);
        if (data != NULL) {
            if (bytesRead == (int)sizeof(SaveData)) {              /* size mismatch => layout changed */
                SaveData tmp;
                memcpy(&tmp, data, sizeof(SaveData));
                if (SaveIsValid(&tmp)) { *outSave = tmp; ok = true; }
            }
            UnloadFileData(data);
        }
    }

    if (!ok) {                                                     /* missing / corrupt / old version */
        InitDefaultSave(outSave);
        WritePlayerSave(outSave);
    }
    return ok;
}

/* ---- gear ------------------------------------------------------------------ */
int GearStat(const GearItem *g)
{
    if (!g->owned) return 0;
    return (int)((float)g->baseStatValue * (1.0f + 0.18f * (float)(g->level - 1)));
}

int GearUpgradeCostGold(const GearItem *g)       { return 40 * g->level * ((int)g->rarity + 1); }
int GearUpgradeCostBlueprints(const GearItem *g) { return 1 + g->level / 3; }

bool TryUpgradeGear(SaveData *save, GearItem *g)
{
    if (!g->owned || g->level >= GEAR_MAX_LEVEL) return false;
    int gold = GearUpgradeCostGold(g);
    int bp   = GearUpgradeCostBlueprints(g);
    if (save->gold < gold || save->blueprints < bp) return false;
    save->gold -= gold;
    save->blueprints -= bp;
    g->level++;
    WritePlayerSave(save);                                         /* persist on every upgrade */
    return true;
}

const char *GearSlotName(GearSlotType slot) { return kSlotNames[slot]; }
const char *RarityName(GearRarity r)        { return kRarityNames[r]; }
Color       RarityColor(GearRarity r)       { return kRarityColors[r]; }

const char *GearItemName(const GearItem *g)
{
    if (!g->owned) return "Empty";
    if (g->slot == GEAR_SLOT_WEAPON) return GetWeaponDef((WeaponId)g->itemId)->name;
    return kGearNames[g->slot][g->itemId & 3];
}

const char *GearPerkText(const GearItem *g)
{
    switch (g->slot) {
        case GEAR_SLOT_WEAPON:   return "Starting weapon of every run";
        case GEAR_SLOT_NECKLACE: return TextFormat("+%d%% XP gain", (int)(PerkXp(g) * 100.0f + 0.5f));
        case GEAR_SLOT_GLOVES:   return TextFormat("+%d%% crit chance, x%.1f crit damage",
                                                   (int)(PerkCritChance(g) * 100.0f + 0.5f), PerkCritMult(g));
        case GEAR_SLOT_ARMOR:    return (g->rarity >= RARITY_EPIC) ? "Revive once per run"
                                                                   : "Revive once per run (Epic+)";
        case GEAR_SLOT_BELT:     return TextFormat("+%d%% healing received", (int)(PerkHeal(g) * 100.0f + 0.5f));
        case GEAR_SLOT_SHOES:    return TextFormat("+%d%% movement speed", (int)(PerkSpeed(g) * 100.0f + 0.5f));
        default: return "";
    }
}

void GetLoadoutTotals(const SaveData *save, int *outAtk, int *outHp)
{
    int atk = 0, hp = 0;
    for (int s = 0; s < GEAR_SLOT_COUNT; s++) {
        int v = GearStat(&save->equipped[s]);
        if (s <= GEAR_SLOT_GLOVES) atk += v; else hp += v;
    }
    *outAtk = atk;
    *outHp  = hp;
}

bool SwapEquippedWithInventory(SaveData *save, GearSlotType slot, int *cursor)
{
    for (int n = 1; n <= INVENTORY_SIZE; n++) {
        int idx = (*cursor + n) % INVENTORY_SIZE;
        if (save->inventory[idx].owned && save->inventory[idx].slot == slot) {
            GearItem tmp = save->equipped[slot];
            save->equipped[slot] = save->inventory[idx];
            save->inventory[idx] = tmp;                            /* old gear goes back into the bag */
            *cursor = idx;
            WritePlayerSave(save);
            return true;
        }
    }
    return false;
}

/* ---- loadout -> player ------------------------------------------------------ */
void ApplyLoadoutToPlayer(const SaveData *save, Player *p)
{
    float atk = 0.0f, hp = 0.0f;
    for (int s = 0; s < GEAR_SLOT_COUNT; s++) {
        float v = (float)GearStat(&save->equipped[s]);
        if (s <= GEAR_SLOT_GLOVES) atk += v; else hp += v;
    }
    p->baseAtk   = atk;
    p->baseMaxHp = PLAYER_BASE_HP + hp;

    p->xpGearBonus = 0.0f;
    p->critChance  = 0.05f;
    p->critMult    = 1.5f;
    p->healMult    = 1.0f;
    p->speedBonus  = 0.0f;
    p->revives     = 0;

    const GearItem *g;
    g = &save->equipped[GEAR_SLOT_NECKLACE]; if (g->owned) p->xpGearBonus = PerkXp(g);
    g = &save->equipped[GEAR_SLOT_GLOVES];   if (g->owned) { p->critChance += PerkCritChance(g); p->critMult = PerkCritMult(g); }
    g = &save->equipped[GEAR_SLOT_ARMOR];    if (g->owned && g->rarity >= RARITY_EPIC) p->revives = 1;
    g = &save->equipped[GEAR_SLOT_BELT];     if (g->owned) p->healMult = 1.0f + PerkHeal(g);
    g = &save->equipped[GEAR_SLOT_SHOES];    if (g->owned) p->speedBonus = PerkSpeed(g);
    p->speed = PLAYER_BASE_SPEED * (1.0f + p->speedBonus);

    /* Weapon slot decides the Level-1 starting weapon */
    g = &save->equipped[GEAR_SLOT_WEAPON];
    WeaponId start = (g->owned && g->itemId >= 0 && g->itemId < WPN_COUNT) ? (WeaponId)g->itemId : WPN_KUNAI;
    GiveWeapon(p, start);
}

/* ---- end-of-run rewards ----------------------------------------------------- */
static GearRarity RollRarity(int chapter, bool victory, int bosses)
{
    float w[RARITY_COUNT] = { 50.0f, 28.0f, 14.0f, 6.0f, 1.8f, 0.2f };
    float shift = 1.0f + 0.25f * (float)(chapter - 1) + (victory ? 0.5f : 0.0f) + 0.15f * (float)bosses;
    float sum = 0.0f;
    for (int i = 0; i < RARITY_COUNT; i++) {
        if (i >= 2) w[i] *= powf(shift, (float)(i - 1));
        sum += w[i];
    }
    float roll = Rand01() * sum;
    for (int i = 0; i < RARITY_COUNT; i++) {
        if (roll < w[i]) return (GearRarity)i;
        roll -= w[i];
    }
    return RARITY_COMMON;
}

void FinalizeRunRewards(const GameWorld *w, SaveData *save, RunSummary *out)
{
    memset(out, 0, sizeof(*out));
    out->victory = (w->state == STATE_VICTORY);
    out->kills   = w->player.kills;
    out->time    = w->runTimer;

    int gold = w->player.runGold + w->player.kills / 5 + (out->victory ? 500 * w->chapter : 0);
    int bp   = (int)(w->runTimer / 120.0f) + 2 * w->bossesDefeated + (out->victory ? 3 : 0);
    out->gold = gold;
    out->blueprints = bp;

    const int cap = 999999999;
    save->gold       = (save->gold + gold > cap) ? cap : save->gold + gold;
    save->blueprints = (save->blueprints + bp > cap) ? cap : save->blueprints + bp;

    if (out->victory && w->chapter >= save->highestChapterUnlocked && w->chapter < MAX_CHAPTERS) {
        save->highestChapterUnlocked = w->chapter + 1;
        out->unlockedChapter = true;
    }

    /* gear drop */
    int dropChance = out->victory ? 70 : (w->bossesDefeated > 0 ? 35 : 15);
    if (GetRandomValue(0, 99) < dropChance) {
        for (int i = 0; i < INVENTORY_SIZE; i++) {
            if (save->inventory[i].owned) continue;
            GearSlotType slot = (GearSlotType)GetRandomValue(0, GEAR_SLOT_COUNT - 1);
            int itemId = (slot == GEAR_SLOT_WEAPON) ? GetRandomValue(0, WPN_COUNT - 1) : GetRandomValue(0, 3);
            GearRarity r = RollRarity(w->chapter, out->victory, w->bossesDefeated);
            save->inventory[i] = MakeGearItem(slot, itemId, r, 1);
            out->gotDrop = true;
            out->dropSlot = (int)slot;
            out->dropRarity = (int)r;
            out->dropItemId = itemId;
            break;
        }
    }

    WritePlayerSave(save);                                         /* persist on Victory / Game Over */
}
