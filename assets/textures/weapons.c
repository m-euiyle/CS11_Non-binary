/* ============================================================================
 *  weapons.c -- Active weapons, passive supplies, EVOs, fusions, and drafts
 * ========================================================================== */
#include "weapons.h"
#include "entities.h"
#include "input.h"
#include "spatial_grid.h"
#include "wave_director.h"

#define GUARDIAN_ORBIT_RADIUS 105.0f
#define GUARDIAN_ORB_RADIUS   20.0f

typedef struct {
    WeaponId    core;
    WeaponId    partner;
    const char *name;
    const char *description;
    Color       color;
} FusionDef;

static const FusionDef kFusionDefs[] = {
    { WPN_KUNAI, WPN_SHOTGUN, "Tempest Blades",
      "Fires a stream of kunai and a spread of shotgun pellets.",
      { 160, 205, 255, 255 } },
    { WPN_BRICK, WPN_LIGHTNING, "Thunderstorm",
      "Lobs heavy explosives and calls lightning onto nearby enemies.",
      { 195, 160, 255, 255 } },
};

static const int kFusionDefCount =
    (int)(sizeof(kFusionDefs) / sizeof(kFusionDefs[0]));

static const FusionDef *GetFusionDef(WeaponId core, WeaponId partner)
{
    for (int i = 0; i < kFusionDefCount; i++) {
        if (kFusionDefs[i].core == core && kFusionDefs[i].partner == partner) {
            return &kFusionDefs[i];
        }
    }
    return NULL;
}

/* ---- static definition tables ------------------------------------------------ */
static const WeaponDef kWeaponDefs[WPN_COUNT] = {
    [WPN_KUNAI] = { "Kunai", "Spirit Shuriken", SUP_SCROLL, 0.80f, 14.0f, 1,
                    { 120, 200, 255, 255 },
                    "Throws kunai at the nearest enemy.",
                    "Endless rapid-fire stream of spirit blades." },
    [WPN_SHOTGUN] = { "Shotgun", "Gatling", SUP_BULLET, 1.10f, 9.0f, 5,
                    { 255, 170, 60, 255 },
                    "Blasts a cone of pellets ahead of you.",
                    "A constant hose of fast bullets ahead." },
    [WPN_FORCEFIELD] = { "Forcefield", "Pressure Forcefield", SUP_DRINK, 0.50f, 8.0f, 1,
                    { 90, 230, 200, 255 },
                    "A damaging aura surrounds you.",
                    "Bigger aura that slows enemies by 40%." },
    [WPN_GUARDIAN] = { "Guardian", "Defender", SUP_EXO, 3.50f, 10.0f, 2,
                    { 255, 230, 120, 255 },
                    "Spinning tops orbit and shred foes.",
                    "Permanent orbit that knocks enemies back." },
    [WPN_BRICK] = { "Brick", "Dumbbell", SUP_FITNESS, 1.60f, 30.0f, 1,
                    { 205, 120, 90, 255 },
                    "Lobs a heavy brick that explodes on impact.",
                    "Fires 8 heavy weights in every direction." },
    [WPN_LIGHTNING] = { "Lightning Emitter", "Supercell", SUP_CUBE, 1.90f, 35.0f, 1,
                    { 200, 170, 255, 255 },
                    "Strikes random enemies on screen.",
                    "Strikes leave lingering electric pools." },
};

static const SupplyDef kSupplyDefs[SUP_COUNT] = {
    [SUP_SCROLL]  = { "Koga Ninja Scroll", "+8% XP gain per star",              { 120, 220, 120, 255 } },
    [SUP_BULLET]  = { "Hi-Power Bullet",   "+10% all weapon ATK per star",      { 255, 150,  80, 255 } },
    [SUP_DRINK]   = { "Energy Drink",      "+1% max HP regen / 5s per star",    {  90, 230, 200, 255 } },
    [SUP_EXO]     = { "Exo-Bracer",        "+10% effect duration per star",     { 255, 220, 110, 255 } },
    [SUP_FITNESS] = { "Fitness Guide",     "+20% max HP per star",              { 235,  90,  90, 255 } },
    [SUP_CUBE]    = { "Energy Cube",       "-8% weapon cooldowns per star",     { 150, 170, 255, 255 } },
};

const WeaponDef *GetWeaponDef(WeaponId id) { return &kWeaponDefs[(id >= 0 && id < WPN_COUNT) ? id : WPN_KUNAI]; }
const SupplyDef *GetSupplyDef(SupplyId id) { return &kSupplyDefs[(id >= 0 && id < SUP_COUNT) ? id : SUP_SCROLL]; }

const char *GetWeaponDisplayName(const WeaponSlot *ws)
{
    if (ws->isFusion) {
        const FusionDef *fusion = GetFusionDef(ws->id, ws->fusionPartner);
        if (fusion) return fusion->name;
    }
    const WeaponDef *d = GetWeaponDef(ws->id);
    return ws->isEvo ? d->evoName : d->name;
}

/* ---- inventory ---------------------------------------------------------------- */
int FindWeaponSlot(const Player *p, WeaponId id)
{
    for (int i = 0; i < MAX_WEAPON_SLOTS; i++) {
        if (p->weapons[i].level > 0 && p->weapons[i].id == id) return i;
    }
    return -1;
}

int FindSupplySlot(const Player *p, SupplyId id)
{
    for (int i = 0; i < MAX_SUPPLY_SLOTS; i++) {
        if (p->supplies[i].level > 0 && p->supplies[i].id == id) return i;
    }
    return -1;
}

bool HasSupply(const Player *p, SupplyId id) { return FindSupplySlot(p, id) >= 0; }

void RefreshWeaponStats(WeaponSlot *ws)
{
    const WeaponDef *d = GetWeaponDef(ws->id);
    int lv = (ws->level > 5) ? 5 : ws->level;
    float lvMult = 1.0f + 0.25f * (float)(lv - 1);

    ws->requiredSupply  = d->supply;
    ws->baseDamage      = d->damage * lvMult;
    ws->baseCooldown    = d->cooldown * (1.0f - 0.04f * (float)(lv - 1));
    ws->projectileCount = d->count;

    switch (ws->id) {
        case WPN_KUNAI:     ws->projectileCount += (lv >= 3) + (lv >= 5); break;
        case WPN_SHOTGUN:   ws->projectileCount += 2 * (lv >= 3) + 2 * (lv >= 5); break;
        case WPN_GUARDIAN:  ws->projectileCount += (lv >= 3) + (lv >= 5); break;
        case WPN_BRICK:     ws->projectileCount += (lv >= 3) + (lv >= 5); break;
        case WPN_LIGHTNING: ws->projectileCount += (lv >= 2) + (lv >= 3) + (lv >= 5); break;
        default: break;
    }

    if (ws->isEvo) {                                   /* Red Star overrides */
        switch (ws->id) {
            case WPN_KUNAI:      ws->baseCooldown = 0.06f; ws->baseDamage *= 0.6f; ws->projectileCount = 1; break;
            case WPN_SHOTGUN:    ws->baseCooldown = 0.06f; ws->baseDamage *= 0.7f; ws->projectileCount = 1; break;
            case WPN_FORCEFIELD: ws->baseDamage *= 1.3f; break;
            case WPN_GUARDIAN:   ws->baseDamage *= 1.3f; ws->projectileCount += 1; break;
            case WPN_BRICK:      ws->baseDamage *= 1.6f; ws->projectileCount = 8; break;
            case WPN_LIGHTNING:  ws->baseDamage *= 1.2f; ws->projectileCount = 5; break;
            default: break;
        }
    }
}

bool GiveWeapon(Player *p, WeaponId id)
{
    if (FindWeaponSlot(p, id) >= 0) return false;
    for (int i = 0; i < MAX_WEAPON_SLOTS; i++) {
        if (p->weapons[i].level == 0) {
            WeaponSlot *ws = &p->weapons[i];
            memset(ws, 0, sizeof(*ws));
            ws->id = id;
            ws->level = 1;
            RefreshWeaponStats(ws);
            return true;
        }
    }
    return false;
}

void RecalcPlayerStats(Player *p)
{
    int lv[SUP_COUNT] = { 0 };
    for (int i = 0; i < MAX_SUPPLY_SLOTS; i++) {
        if (p->supplies[i].level > 0) lv[p->supplies[i].id] = p->supplies[i].level;
    }
    p->xpMult  = 1.0f + 0.08f * (float)lv[SUP_SCROLL] + p->xpGearBonus;
    p->atkMult = 1.0f + 0.10f * (float)lv[SUP_BULLET];
    p->durMult = 1.0f + 0.10f * (float)lv[SUP_EXO];
    p->cdMult  = 1.0f - 0.08f * (float)lv[SUP_CUBE];

    float oldMax = p->maxHp;
    p->maxHp = p->baseMaxHp * (1.0f + 0.20f * (float)lv[SUP_FITNESS]);
    if (oldMax > 0.0f && p->maxHp > oldMax) p->hp += p->maxHp - oldMax;   /* new max HP is granted immediately */
    if (p->hp > p->maxHp) p->hp = p->maxHp;
}

/* ---- EVO ---------------------------------------------------------------------- */
bool IsWeaponEvoEligible(const Player *p, int idx)
{
    if (idx < 0 || idx >= MAX_WEAPON_SLOTS) return false;
    const WeaponSlot *ws = &p->weapons[idx];
    return ws->level == 5 && !ws->isEvo && !ws->isFusion &&
           HasSupply(p, ws->requiredSupply);
}

void EvolveWeapon(Player *p, int idx)
{
    if (!IsWeaponEvoEligible(p, idx)) return;
    WeaponSlot *ws = &p->weapons[idx];
    ws->level = 6;
    ws->isEvo = true;
    ws->cooldownTimer = 0.0f;
    RefreshWeaponStats(ws);
}

static bool FuseWeapons(Player *p, WeaponId coreId, WeaponId partnerId)
{
    if (!GetFusionDef(coreId, partnerId)) return false;

    int coreIndex = FindWeaponSlot(p, coreId);
    int partnerIndex = FindWeaponSlot(p, partnerId);
    if (coreIndex < 0 || partnerIndex < 0 || coreIndex == partnerIndex) return false;

    WeaponSlot *core = &p->weapons[coreIndex];
    WeaponSlot *partner = &p->weapons[partnerIndex];
    if (core->level != 5 || partner->level != 5 ||
        core->isEvo || partner->isEvo ||
        core->isFusion || partner->isFusion) {
        return false;
    }

    float combinedDamage = core->baseDamage + partner->baseDamage;
    float combinedCooldown = fminf(core->baseCooldown, partner->baseCooldown);
    int combinedCount = (core->projectileCount > partner->projectileCount)
        ? core->projectileCount : partner->projectileCount;

    core->level = 6;
    core->isEvo = false;
    core->isFusion = true;
    core->fusionPartner = partnerId;
    RefreshWeaponStats(core);
    core->baseDamage = combinedDamage * 0.65f;
    core->baseCooldown = fmaxf(0.12f, combinedCooldown * 0.9f);
    core->projectileCount = combinedCount;
    core->cooldownTimer = 0.0f;

    memset(partner, 0, sizeof(*partner));
    return true;
}

/* ---- effective stats (supplies are applied live, every shot) ------------------- */
static float EffCooldown(const Player *p, const WeaponSlot *ws) { return fmaxf(0.05f, ws->baseCooldown * p->cdMult); }
static float EffDamage(const Player *p, const WeaponSlot *ws)   { return ws->baseDamage * p->atkMult * (1.0f + p->baseAtk / 100.0f); }

float ForcefieldRadius(const WeaponSlot *ws)
{
    int lv = (ws->level > 5) ? 5 : ws->level;
    float r = 85.0f + 12.0f * (float)lv;
    return ws->isEvo ? r * 1.5f : r;
}

bool GuardianIsActive(const WeaponSlot *ws) { return ws->isEvo || ws->activeTimer > 0.0f; }

Vector2 GuardianOrbPosition(const Player *p, const WeaponSlot *ws, int k)
{
    int n = (ws->projectileCount > 0) ? ws->projectileCount : 1;
    float a = ws->angle + (2.0f * PI * (float)k) / (float)n;
    return Vector2Add(p->position, Vector2Scale(Vec2FromAngle(a), GUARDIAN_ORBIT_RADIUS));
}

/* ---- zones (Supercell pools) --------------------------------------------------- */
static void SpawnZone(GameWorld *w, Vector2 pos, float radius, float life, float dmg)
{
    for (int n = 0; n < MAX_ZONES; n++) {
        int i = (w->nextZone + n) % MAX_ZONES;
        if (w->zones[i].active) continue;
        Zone *z = &w->zones[i];
        z->active = true;
        z->position = pos;
        z->radius = radius;
        z->life = z->maxLife = life;
        z->tick = 0.0f;
        z->damage = dmg;
        w->nextZone = (i + 1) % MAX_ZONES;
        return;
    }
}

void UpdateZones(GameWorld *w, float dt)
{
    for (int i = 0; i < MAX_ZONES; i++) {
        Zone *z = &w->zones[i];
        if (!z->active) continue;
        z->life -= dt;
        z->tick -= dt;
        if (z->tick <= 0.0f) {
            ApplyAreaDamage(w, z->position, z->radius, z->damage, 0.0f, 0.25f, 0.5f);
            z->tick = 0.3f;
        }
        if (z->life <= 0.0f) z->active = false;
    }
}

/* ---- firing patterns ------------------------------------------------------------ */
static void FireKunai(GameWorld *w, WeaponSlot *ws)
{
    Player *p = &w->player;
    Vector2 dir = w->input.facingDir;
    float dmg = EffDamage(p, ws);
    SpawnFx(w, FX_SLASH, p->position, Vector2Add(p->position, dir),
            32.0f, 0.14f, (Color){ 125, 205, 255, 255 });

    if (ws->isEvo) {                                           /* Spirit Shuriken: continuous stream */
        float a = atan2f(dir.y, dir.x) + RandRange(-0.07f, 0.07f);
        SpawnProjectile(w, PROJ_SHURIKEN, p->position, Vector2Scale(Vec2FromAngle(a), 950.0f), 10.0f, dmg, 0.9f, 1, true);
        return;
    }
    int n = ws->projectileCount;
    for (int k = 0; k < n; k++) {
        float off = ((float)k - (float)(n - 1) * 0.5f) * 0.14f;
        Vector2 d = Vector2Rotate(dir, off);
        SpawnProjectile(w, PROJ_KUNAI, p->position, Vector2Scale(d, 700.0f), 7.0f, dmg, 1.0f, 0, true);
    }
}

static void FireShotgun(GameWorld *w, WeaponSlot *ws)
{
    Player *p = &w->player;
    Vector2 dir = w->input.facingDir;                          /* directional weapon: follows facingDir */
    float base = atan2f(dir.y, dir.x);
    float dmg = EffDamage(p, ws);
    SpawnFx(w, FX_MUZZLE, p->position, Vector2Add(p->position, dir),
            52.0f, 0.16f, (Color){ 255, 180, 90, 255 });

    if (ws->isEvo) {                                           /* Gatling */
        float a = base + RandRange(-0.07f, 0.07f);
        SpawnProjectile(w, PROJ_BULLET, p->position, Vector2Scale(Vec2FromAngle(a), 1100.0f), 6.0f, dmg, 0.7f, 0, true);
        return;
    }
    int n = ws->projectileCount;
    const float cone = 0.70f;                                  /* ~40 degrees */
    for (int k = 0; k < n; k++) {
        float t = (n > 1) ? ((float)k / (float)(n - 1) - 0.5f) : 0.0f;
        float a = base + t * cone + RandRange(-0.03f, 0.03f);
        SpawnProjectile(w, PROJ_PELLET, p->position, Vector2Scale(Vec2FromAngle(a), RandRange(620.0f, 760.0f)),
                        6.0f, dmg, 0.45f, 0, true);
    }
}

static void FireForcefield(GameWorld *w, WeaponSlot *ws)
{
    Player *p = &w->player;
    float r = ForcefieldRadius(ws);
    float dmg = EffDamage(p, ws);
    SpawnFx(w, FX_AURA, p->position, Vector2Zero(), r,
            0.22f, (Color){ 90, 230, 200, 220 });
    if (ws->isEvo) ApplyAreaDamage(w, p->position, r, dmg, 0.0f, 0.40f, 0.8f * p->durMult);   /* 40% slow */
    else           ApplyAreaDamage(w, p->position, r, dmg, 0.0f, 0.0f, 0.0f);
}

static void UpdateGuardian(GameWorld *w, WeaponSlot *ws, float dt)
{
    Player *p = &w->player;
    int lv = (ws->level > 5) ? 5 : ws->level;

    if (!GuardianIsActive(ws)) {
        ws->cooldownTimer -= dt;
        if (ws->cooldownTimer <= 0.0f) ws->activeTimer = (2.6f + 0.35f * (float)lv) * p->durMult;
        return;
    }

    ws->angle += 3.2f * dt;
    if (!ws->isEvo) {                                          /* Defender has permanent uptime */
        ws->activeTimer -= dt;
        if (ws->activeTimer <= 0.0f) {
            ws->activeTimer = 0.0f;
            ws->cooldownTimer = fmaxf(0.5f, ws->baseCooldown * p->cdMult);
        }
    }

    float dmg = EffDamage(p, ws);
    float knock = ws->isEvo ? 260.0f : 70.0f;
    int cand[48];
    for (int k = 0; k < ws->projectileCount; k++) {
        Vector2 op = GuardianOrbPosition(p, ws, k);
        int n = GridQuery(&w->enemyGrid, op, GUARDIAN_ORB_RADIUS + MAX_ENEMY_RADIUS, cand, 48);
        for (int j = 0; j < n; j++) {
            Enemy *e = &w->enemies[cand[j]];
            if (!e->active || e->guardianCd > 0.0f) continue;
            float rr = GUARDIAN_ORB_RADIUS + e->radius;
            if (DistSq(op, e->position) >= rr * rr) continue;
            e->guardianCd = 0.4f;
            SpawnFx(w, FX_POP, op, Vector2Zero(), 18.0f,
                    0.12f, (Color){ 255, 230, 120, 255 });
            DamageEnemy(w, cand[j], dmg, Vector2Scale(Vector2Normalize(Vector2Subtract(e->position, op)), knock));
        }
        if (w->boss.active && w->boss.hitCd <= 0.0f) {
            float rr = GUARDIAN_ORB_RADIUS + w->boss.radius;
            if (DistSq(op, w->boss.position) < rr * rr) {
                bool crit = false;
                DamageBoss(w, ApplyCrit(w, dmg, &crit), crit);
                SpawnFx(w, FX_POP, op, Vector2Zero(), 22.0f,
                        0.14f, (Color){ 255, 230, 120, 255 });
                w->boss.hitCd = 0.4f;
            }
        }
        BreakPropsInCircle(w, op, GUARDIAN_ORB_RADIUS);
    }
}

static void FireBrick(GameWorld *w, WeaponSlot *ws)
{
    Player *p = &w->player;
    float dmg = EffDamage(p, ws);
    int lv = (ws->level > 5) ? 5 : ws->level;
    SpawnFx(w, FX_MUZZLE, p->position,
            Vector2Add(p->position, w->input.facingDir),
            34.0f, 0.14f, (Color){ 230, 145, 105, 255 });

    if (ws->isEvo) {                                           /* Dumbbell: 8 heavy weights, 360 degrees */
        float phase = RandRange(0.0f, 2.0f * PI);
        for (int k = 0; k < 8; k++) {
            float a = phase + (2.0f * PI * (float)k) / 8.0f;
            Vector2 end = Vector2Add(p->position, Vector2Scale(Vec2FromAngle(a), RandRange(210.0f, 270.0f)));
            SpawnLobProjectile(w, p->position, end, 0.9f, 85.0f, dmg, 14.0f);
        }
        return;
    }
    int n = ws->projectileCount;
    for (int k = 0; k < n; k++) {
        Vector2 d = Vector2Rotate(w->input.facingDir, ((float)k - (float)(n - 1) * 0.5f) * 0.35f);
        Vector2 end = Vector2Add(p->position, Vector2Scale(d, RandRange(150.0f, 250.0f)));
        SpawnLobProjectile(w, p->position, end, 0.75f, 65.0f + 4.0f * (float)lv, dmg, 11.0f);
    }
}

static void LightningStrike(GameWorld *w, WeaponSlot *ws, Vector2 target)
{
    Player *p = &w->player;
    float dmg = EffDamage(p, ws);
    ApplyAreaDamage(w, target, 48.0f, dmg, 0.0f, 0.0f, 0.0f);
    Vector2 sky = { target.x + RandRange(-30.0f, 30.0f), target.y - 700.0f };
    SpawnFx(w, FX_BOLT, sky, target, 0.0f, 0.22f, (Color){ 210, 190, 255, 255 });
    SpawnFx(w, FX_RING, target, Vector2Zero(), 48.0f, 0.25f, (Color){ 200, 170, 255, 255 });
    AddTrauma(w, 0.03f);
    if (ws->isEvo) SpawnZone(w, target, 58.0f, 2.5f * p->durMult, dmg * 0.35f);   /* Supercell pool */
}

static bool FireLightning(GameWorld *w, WeaponSlot *ws)
{
    Rectangle view = GetWorldViewRect(w);
    int want = ws->projectileCount;
    if (want > 8) want = 8;
    int sel[8];
    int nSel = 0, seen = 0;

    for (int i = 0; i < MAX_ENEMIES; i++) {                    /* reservoir-sample enemies inside the viewport */
        const Enemy *e = &w->enemies[i];
        if (!e->active || !CheckCollisionPointRec(e->position, view)) continue;
        seen++;
        if (nSel < want) sel[nSel++] = i;
        else {
            int j = GetRandomValue(0, seen - 1);
            if (j < want) sel[j] = i;
        }
    }

    Vector2 targets[8];
    int nt = 0;
    for (int s = 0; s < nSel; s++) targets[nt++] = w->enemies[sel[s]].position;
    if (nt == 0 && w->boss.active) targets[nt++] = w->boss.position;
    if (nt == 0) return false;

    for (int t = 0; t < nt; t++) LightningStrike(w, ws, targets[t]);
    return true;
}

static bool FireFusion(GameWorld *w, WeaponSlot *ws)
{
    const FusionDef *fusion = GetFusionDef(ws->id, ws->fusionPartner);
    if (!fusion) return false;

    if (fusion->core == WPN_KUNAI && fusion->partner == WPN_SHOTGUN) {
        FireKunai(w, ws);
        FireShotgun(w, ws);
    } else if (fusion->core == WPN_BRICK && fusion->partner == WPN_LIGHTNING) {
        FireBrick(w, ws);
        FireLightning(w, ws);
    }
    return true;
}

/* ---- main weapon update ---------------------------------------------------------- */
void UpdateWeapons(GameWorld *w, float dt)
{
    Player *p = &w->player;

    for (int s = 0; s < MAX_WEAPON_SLOTS; s++) {
        WeaponSlot *ws = &p->weapons[s];
        if (ws->level <= 0) continue;

        if (ws->id == WPN_GUARDIAN) { UpdateGuardian(w, ws, dt); continue; }

        ws->cooldownTimer -= dt;
        if (ws->cooldownTimer > 0.0f) continue;

        float cd = EffCooldown(p, ws);
        bool fired = true;
        if (ws->isFusion) {
            fired = FireFusion(w, ws);
        } else {
            switch (ws->id) {
                case WPN_KUNAI:      FireKunai(w, ws); break;
                case WPN_SHOTGUN:    FireShotgun(w, ws); break;
                case WPN_FORCEFIELD: FireForcefield(w, ws); break;
                case WPN_BRICK:      FireBrick(w, ws); break;
                case WPN_LIGHTNING:  fired = FireLightning(w, ws); break;
                default: fired = false; break;
            }
        }
        if (fired) {
            ws->cooldownTimer += cd;                           /* carry remainder for steady fire rate */
            if (ws->cooldownTimer < -cd) ws->cooldownTimer = 0.0f;
        } else {
            ws->cooldownTimer = 0.25f;                         /* nothing to strike: retry shortly */
        }
    }
    UpdateZones(w, dt);
}

/* ---- level-up drafts and chest rolls ----------------------------------------------- */
typedef struct {
    UpgradeCard card;
    int         weight;
    bool        used;
} Candidate;

static int SupplyWeight(const Player *p, SupplyId id, bool owned)
{
    if (owned) return 9;
    for (int i = 0; i < MAX_WEAPON_SLOTS; i++) {               /* steer the player toward EVO partners */
        const WeaponSlot *ws = &p->weapons[i];
        if (ws->level >= 4 && !ws->isEvo && !ws->isFusion &&
            ws->requiredSupply == id) return 30;
    }
    return 9;
}

static void AddCandidate(Candidate *out, int *n, int cap, CardType type, int id, int newLevel, int weight)
{
    if (*n >= cap) return;
    out[*n].card = (UpgradeCard){ type, id, newLevel };
    out[*n].weight = weight;
    out[*n].used = false;
    (*n)++;
}

static int BuildCandidates(const Player *p, Candidate *out, int cap)
{
    int n = 0;
    bool weaponFree = false, supplyFree = false;
    for (int i = 0; i < MAX_WEAPON_SLOTS; i++) if (p->weapons[i].level == 0)  weaponFree = true;
    for (int i = 0; i < MAX_SUPPLY_SLOTS; i++) if (p->supplies[i].level == 0) supplyFree = true;

    for (int i = 0; i < MAX_WEAPON_SLOTS; i++) {
        const WeaponSlot *ws = &p->weapons[i];
        if (ws->level <= 0) continue;
        if (IsWeaponEvoEligible(p, i))  AddCandidate(out, &n, cap, CARD_WEAPON_EVO, ws->id, 6, 60);   /* heavily prioritized */
        else if (!ws->isFusion && ws->level < 5) AddCandidate(out, &n, cap, CARD_WEAPON_UP, ws->id, ws->level + 1, 12);
    }

    for (int i = 0; i < kFusionDefCount; i++) {
        const FusionDef *fusion = &kFusionDefs[i];
        int coreIndex = FindWeaponSlot(p, fusion->core);
        int partnerIndex = FindWeaponSlot(p, fusion->partner);
        if (coreIndex < 0 || partnerIndex < 0) continue;

        const WeaponSlot *core = &p->weapons[coreIndex];
        const WeaponSlot *partner = &p->weapons[partnerIndex];
        if (core->level == 5 && partner->level == 5 &&
            !core->isEvo && !partner->isEvo &&
            !core->isFusion && !partner->isFusion) {
            AddCandidate(out, &n, cap, CARD_WEAPON_FUSION,
                         fusion->core, fusion->partner, 45);
        }
    }

    if (weaponFree) {
        for (int id = 0; id < WPN_COUNT; id++) {
            if (FindWeaponSlot(p, (WeaponId)id) < 0) AddCandidate(out, &n, cap, CARD_WEAPON_NEW, id, 1, 8);
        }
    }
    for (int i = 0; i < MAX_SUPPLY_SLOTS; i++) {
        const SupplySlot *sl = &p->supplies[i];
        if (sl->level > 0 && sl->level < 5) {
            AddCandidate(out, &n, cap, CARD_SUPPLY_UP, sl->id, sl->level + 1, SupplyWeight(p, sl->id, true));
        }
    }
    if (supplyFree) {
        for (int id = 0; id < SUP_COUNT; id++) {
            if (!HasSupply(p, (SupplyId)id)) {
                AddCandidate(out, &n, cap, CARD_SUPPLY_NEW, id, 1, SupplyWeight(p, (SupplyId)id, false));
            }
        }
    }
    return n;
}

static int PickWeighted(const Candidate *c, int n)
{
    int total = 0;
    for (int i = 0; i < n; i++) if (!c[i].used) total += c[i].weight;
    if (total <= 0) return -1;
    int r = GetRandomValue(0, total - 1);
    for (int i = 0; i < n; i++) {
        if (c[i].used) continue;
        if (r < c[i].weight) return i;
        r -= c[i].weight;
    }
    return -1;
}

static int PickCandidateType(const Candidate *c, int n, CardType type)
{
    int count = 0;
    for (int i = 0; i < n; i++) {
        if (!c[i].used && c[i].card.type == type) count++;
    }
    if (count == 0) return -1;

    int pick = GetRandomValue(0, count - 1);
    for (int i = 0; i < n; i++) {
        if (c[i].used || c[i].card.type != type) continue;
        if (pick == 0) return i;
        pick--;
    }
    return -1;
}

void BuildLevelUpDraft(GameWorld *w)
{
    Candidate c[32];
    int n = BuildCandidates(&w->player, c, 32);
    w->draftCount = 0;

    static const CardType preferredTypes[] = {
        CARD_WEAPON_EVO,
        CARD_WEAPON_FUSION,
        CARD_WEAPON_NEW
    };
    for (int i = 0; i < (int)(sizeof(preferredTypes) / sizeof(preferredTypes[0])) &&
                    w->draftCount < 3; i++) {
        int k = PickCandidateType(c, n, preferredTypes[i]);
        if (k < 0) continue;
        w->draft[w->draftCount++] = c[k].card;
        c[k].used = true;
    }

    while (w->draftCount < 3) {
        int k = PickWeighted(c, n);
        if (k < 0) break;
        w->draft[w->draftCount++] = c[k].card;
        c[k].used = true;
    }
    int fb = 0;
    while (w->draftCount < 3) {                                /* everything maxed: fall back to rewards */
        w->draft[w->draftCount++] = (UpgradeCard){ (fb % 2 == 0) ? CARD_GOLD : CARD_HEAL, 0, 75 };
        fb++;
    }
}

void ApplyUpgradeCard(GameWorld *w, const UpgradeCard *card)
{
    Player *p = &w->player;
    switch (card->type) {
        case CARD_WEAPON_NEW:
            GiveWeapon(p, (WeaponId)card->id);
            break;
        case CARD_WEAPON_UP: {
            int s = FindWeaponSlot(p, (WeaponId)card->id);
            if (s >= 0 && p->weapons[s].level < 5) { p->weapons[s].level++; RefreshWeaponStats(&p->weapons[s]); }
        } break;
        case CARD_WEAPON_EVO: {
            int s = FindWeaponSlot(p, (WeaponId)card->id);
            if (s >= 0) EvolveWeapon(p, s);
        } break;
        case CARD_WEAPON_FUSION:
            if (!FuseWeapons(p, (WeaponId)card->id, (WeaponId)card->newLevel)) {
                TraceLog(LOG_WARNING, "Could not fuse weapons %d and %d",
                         card->id, card->newLevel);
            }
            break;
        case CARD_SUPPLY_NEW:
            for (int i = 0; i < MAX_SUPPLY_SLOTS; i++) {
                if (p->supplies[i].level == 0) {
                    p->supplies[i].id = (SupplyId)card->id;
                    p->supplies[i].level = 1;
                    break;
                }
            }
            RecalcPlayerStats(p);                              /* effective stats update immediately */
            break;
        case CARD_SUPPLY_UP: {
            int s = FindSupplySlot(p, (SupplyId)card->id);
            if (s >= 0 && p->supplies[s].level < 5) p->supplies[s].level++;
            RecalcPlayerStats(p);
        } break;
        case CARD_GOLD:
            p->runGold += (card->newLevel > 0) ? card->newLevel : 75;
            break;
        case CARD_HEAL:
            HealPlayer(w, p->maxHp * 0.30f * p->healMult);
            break;
    }
}

void StartChestRoll(GameWorld *w, int itemCount)
{
    ChestRoll *cr = &w->chest;
    memset(cr, 0, sizeof(*cr));
    cr->count = (itemCount <= 1) ? 1 : (itemCount <= 3 ? 3 : 5);

    for (int i = 0; i < cr->count; i++) {
        Candidate c[32];
        int n = BuildCandidates(&w->player, c, 32);
        UpgradeCard card = { CARD_GOLD, 0, 75 };
        int evo = -1;
        for (int j = 0; j < n; j++) if (c[j].card.type == CARD_WEAPON_EVO) { evo = j; break; }

        if (evo >= 0 && GetRandomValue(0, 99) < 85) {          /* slot roll heavily favours EVO */
            card = c[evo].card;
        } else {
            for (int j = 0; j < n; j++) if (c[j].card.type == CARD_WEAPON_EVO) c[j].used = true;
            int k = PickWeighted(c, n);
            if (k >= 0) card = c[k].card;
        }
        cr->cards[i] = card;
        ApplyUpgradeCard(w, &card);                            /* applied sequentially so later slots see it */
    }

    cr->bonusGold = 100 * cr->count * w->chapter;
    w->player.runGold += cr->bonusGold;
    w->state = STATE_CHEST_ROLL;
    ResetInput(&w->input);
}

/* ---- card text ------------------------------------------------------------------------ */
const char *CardTag(const UpgradeCard *c)
{
    switch (c->type) {
        case CARD_WEAPON_NEW: return "NEW WEAPON";
        case CARD_WEAPON_UP:  return "WEAPON UP";
        case CARD_WEAPON_EVO: return "RED STAR EVO";
        case CARD_WEAPON_FUSION: return "WEAPON FUSION";
        case CARD_SUPPLY_NEW: return "NEW SUPPLY";
        case CARD_SUPPLY_UP:  return "SUPPLY UP";
        case CARD_GOLD:       return "BONUS";
        case CARD_HEAL:       return "RECOVER";
    }
    return "";
}

const char *CardTitle(const UpgradeCard *c)
{
    switch (c->type) {
        case CARD_WEAPON_NEW: return GetWeaponDef((WeaponId)c->id)->name;
        case CARD_WEAPON_UP:  return TextFormat("%s Lv.%d", GetWeaponDef((WeaponId)c->id)->name, c->newLevel);
        case CARD_WEAPON_EVO: return GetWeaponDef((WeaponId)c->id)->evoName;
        case CARD_WEAPON_FUSION: {
            const FusionDef *fusion = GetFusionDef((WeaponId)c->id, (WeaponId)c->newLevel);
            return fusion ? fusion->name : "Weapon Fusion";
        }
        case CARD_SUPPLY_NEW: return GetSupplyDef((SupplyId)c->id)->name;
        case CARD_SUPPLY_UP:  return TextFormat("%s Lv.%d", GetSupplyDef((SupplyId)c->id)->name, c->newLevel);
        case CARD_GOLD:       return "Gold Pouch";
        case CARD_HEAL:       return "Roast Meat";
    }
    return "";
}

const char *CardDescription(const UpgradeCard *c)
{
    switch (c->type) {
        case CARD_WEAPON_NEW:
        case CARD_WEAPON_UP:  return GetWeaponDef((WeaponId)c->id)->desc;
        case CARD_WEAPON_EVO: return GetWeaponDef((WeaponId)c->id)->evoDesc;
        case CARD_WEAPON_FUSION: {
            const FusionDef *fusion = GetFusionDef((WeaponId)c->id, (WeaponId)c->newLevel);
            return fusion ? fusion->description : "Combine two max-rank weapons.";
        }
        case CARD_SUPPLY_NEW:
        case CARD_SUPPLY_UP:  return GetSupplyDef((SupplyId)c->id)->desc;
        case CARD_GOLD:       return TextFormat("+%d gold this run", c->newLevel > 0 ? c->newLevel : 75);
        case CARD_HEAL:       return "Restore 30% of max HP.";
    }
    return "";
}

Color CardColor(const UpgradeCard *c)
{
    switch (c->type) {
        case CARD_WEAPON_NEW:
        case CARD_WEAPON_UP:
        case CARD_WEAPON_EVO: return GetWeaponDef((WeaponId)c->id)->color;
        case CARD_WEAPON_FUSION: {
            const FusionDef *fusion = GetFusionDef((WeaponId)c->id, (WeaponId)c->newLevel);
            return fusion ? fusion->color : WHITE;
        }
        case CARD_SUPPLY_NEW:
        case CARD_SUPPLY_UP:  return GetSupplyDef((SupplyId)c->id)->color;
        case CARD_GOLD:       return GOLD;
        case CARD_HEAL:       return (Color){ 240, 110, 130, 255 };
    }
    return WHITE;
}
