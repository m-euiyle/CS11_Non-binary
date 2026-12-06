#ifndef WEAPONS_H
#define WEAPONS_H

#include "game_types.h"

typedef struct {
    const char *name;
    const char *evoName;
    SupplyId    supply;        /* paired passive that unlocks the Red Star EVO */
    float       cooldown;      /* base seconds */
    float       damage;        /* base damage at 1 star */
    int         count;         /* base projectile / orb / strike count */
    Color       color;
    const char *desc;
    const char *evoDesc;
} WeaponDef;

typedef struct {
    const char *name;
    const char *desc;          /* per-star bonus text */
    Color       color;
} SupplyDef;

const WeaponDef *GetWeaponDef(WeaponId id);
const SupplyDef *GetSupplyDef(SupplyId id);
const char      *GetWeaponDisplayName(const WeaponSlot *ws);

/* ---- inventory ------------------------------------------------------------- */
bool GiveWeapon(Player *p, WeaponId id);
int  FindWeaponSlot(const Player *p, WeaponId id);
int  FindSupplySlot(const Player *p, SupplyId id);
bool HasSupply(const Player *p, SupplyId id);
void RefreshWeaponStats(WeaponSlot *ws);
void RecalcPlayerStats(Player *p);              /* recompute atk/cd/duration/xp/hp multipliers from supplies */

/* ---- EVO -------------------------------------------------------------------- */
bool IsWeaponEvoEligible(const Player *p, int weaponSlotIndex);
void EvolveWeapon(Player *p, int weaponSlotIndex);

/* ---- per-frame --------------------------------------------------------------- */
void UpdateWeapons(GameWorld *w, float dt);
void UpdateZones(GameWorld *w, float dt);

/* ---- render helpers ---------------------------------------------------------- */
float   ForcefieldRadius(const WeaponSlot *ws);
bool    GuardianIsActive(const WeaponSlot *ws);
Vector2 GuardianOrbPosition(const Player *p, const WeaponSlot *ws, int orbIndex);

/* ---- level-up drafts and Lucky Chest ------------------------------------------ */
void        BuildLevelUpDraft(GameWorld *w);
void        ApplyUpgradeCard(GameWorld *w, const UpgradeCard *card);
void        StartChestRoll(GameWorld *w, int itemCount);
const char *CardTag(const UpgradeCard *c);
const char *CardTitle(const UpgradeCard *c);
const char *CardDescription(const UpgradeCard *c);
Color       CardColor(const UpgradeCard *c);

#endif /* WEAPONS_H */
