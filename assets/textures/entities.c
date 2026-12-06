/* ============================================================================
 *  entities.c -- Flat object pools, combat resolution, player/gems/pickups
 * ========================================================================== */
#include "entities.h"
#include "input.h"
#include "map.h"
#include "weapons.h"
#include "wave_director.h"
#include "renderer.h"
#include "spatial_grid.h"

/* O(1) amortized free-slot search using a rolling "last free index" cursor */
#define POOL_ACQUIRE(POOL, CAP, CURSOR, OUT)                                       \
    do {                                                                           \
        (OUT) = -1;                                                                \
        for (int n_ = 0; n_ < (CAP); n_++) {                                       \
            int i_ = (CURSOR) + n_;                                                \
            if (i_ >= (CAP)) i_ -= (CAP);                                          \
            if (!(POOL)[i_].active) {                                              \
                (OUT) = i_;                                                        \
                (CURSOR) = (i_ + 1 >= (CAP)) ? 0 : i_ + 1;                         \
                break;                                                             \
            }                                                                      \
        }                                                                          \
    } while (0)

typedef struct { float radius, hp, atk, speed; int xp; } EnemyStats;
static const EnemyStats kEnemyStats[ENEMY_TYPE_COUNT] = {
    [ENEMY_ZOMBIE] = { 14.0f,  18.0f,  6.0f,  70.0f, 1 },
    [ENEMY_BAT]    = { 10.0f,   8.0f,  4.0f, 150.0f, 1 },
    [ENEMY_BRUTE]  = { 22.0f,  90.0f, 14.0f,  55.0f, 5 },
    [ENEMY_RING]   = { 18.0f, 140.0f, 10.0f,  80.0f, 3 },
};

/* ---------------------------------------------------------------------------- */
int XpForLevel(int level)
{
    return (int)(5.0f + (float)level * 6.0f + (float)(level * level) * 0.4f);
}

void AddTrauma(GameWorld *w, float amount)
{
    w->trauma = fminf(1.0f, w->trauma + amount);
}

Rectangle GetWorldViewRect(const GameWorld *w)
{
    float hw = (float)GetScreenWidth()  * 0.5f / w->camera.zoom;
    float hh = (float)GetScreenHeight() * 0.5f / w->camera.zoom;
    return (Rectangle){ w->camera.target.x - hw, w->camera.target.y - hh, hw * 2.0f, hh * 2.0f };
}

/* ---------------------------------------------------------------------------- */
void InitGameWorld(GameWorld *w, const SaveData *save, int chapter)
{
    memset(w, 0, sizeof(*w));                                  /* full pool reset */

    w->state        = STATE_PLAYING;
    w->chapter      = chapter;
    w->chapterScale = 1.0f + 0.35f * (float)(chapter - 1);
    w->spawnTimer   = 0.8f;

    InitInput(&w->input);

    Player *p = &w->player;
    p->radius   = PLAYER_RADIUS;
    p->speed    = PLAYER_BASE_SPEED;
    p->level    = 1;
    p->xpToNext = XpForLevel(1);
    p->atkMult = p->cdMult = p->durMult = p->xpMult = 1.0f;
    p->critMult = 1.5f;
    p->healMult = 1.0f;
    p->baseMaxHp = PLAYER_BASE_HP;

    ApplyLoadoutToPlayer(save, p);                             /* gear ATK/HP/perks + starting weapon */
    RecalcPlayerStats(p);
    p->hp = p->maxHp;

    InitStageMap(w, MapTypeForChapter(chapter));

    w->camera.zoom   = 1.0f;
    w->camera.target = p->position;
    w->camera.offset = (Vector2){ (float)GetScreenWidth() * 0.5f, (float)GetScreenHeight() * 0.5f };
}

/* ---- spawners -------------------------------------------------------------- */
int SpawnEnemy(GameWorld *w, EnemyType type, Vector2 pos, float hpMult, float atkMult)
{
    int idx;
    POOL_ACQUIRE(w->enemies, MAX_ENEMIES, w->nextEnemy, idx);
    if (idx < 0) return -1;

    const EnemyStats *s = &kEnemyStats[type];
    float speedScale = 1.0f + fminf(w->runTimer / 60.0f, 15.0f) * 0.025f;

    Enemy *e = &w->enemies[idx];
    memset(e, 0, sizeof(*e));
    e->active   = true;
    e->type     = (uint8_t)type;
    e->position = pos;
    e->radius   = s->radius;
    e->maxHp    = e->hp = s->hp * hpMult;
    e->atk      = s->atk * atkMult;
    e->speed    = s->speed * speedScale;
    e->xpValue  = s->xp;
    w->aliveEnemies++;
    return idx;
}

int SpawnProjectile(GameWorld *w, ProjectileKind kind, Vector2 pos, Vector2 vel,
                    float radius, float damage, float life, int pierce, bool fromPlayer)
{
    int idx;
    POOL_ACQUIRE(w->projectiles, MAX_PROJECTILES, w->nextProjectile, idx);
    if (idx < 0) return -1;

    Projectile *pr = &w->projectiles[idx];
    memset(pr, 0, sizeof(*pr));
    pr->active = true;
    pr->fromPlayer = fromPlayer;
    pr->kind = (uint8_t)kind;
    pr->position = pos;
    pr->velocity = vel;
    pr->radius = radius;
    pr->damage = damage;
    pr->life = life;
    pr->pierce = pierce;
    pr->lastHit[0] = pr->lastHit[1] = -1;
    return idx;
}

int SpawnLobProjectile(GameWorld *w, Vector2 start, Vector2 end, float duration,
                       float aoeRadius, float damage, float visualRadius)
{
    Vector2 vel = Vector2Scale(Vector2Subtract(end, start), 1.0f / duration);
    int idx = SpawnProjectile(w, PROJ_LOB, start, vel, visualRadius, damage, duration, 0, true);
    if (idx < 0) return -1;
    Projectile *pr = &w->projectiles[idx];
    pr->start = start;
    pr->duration = duration;
    pr->aoeRadius = aoeRadius;
    return idx;
}

int SpawnGem(GameWorld *w, Vector2 pos, int value)
{
    int idx;
    POOL_ACQUIRE(w->gems, MAX_GEMS, w->nextGem, idx);
    if (idx < 0) { AddXp(w, value); return -1; }               /* pool full: award XP directly */
    XpGem *g = &w->gems[idx];
    memset(g, 0, sizeof(*g));
    g->active = true;
    g->position = pos;
    g->value = value;
    return idx;
}

int SpawnProp(GameWorld *w, Vector2 pos, int variant)
{
    int idx;
    POOL_ACQUIRE(w->props, MAX_PROPS, w->nextProp, idx);
    if (idx < 0) return -1;

    DestructibleProp *p = &w->props[idx];
    p->active = true;
    p->position = pos;
    p->radius = PROP_RADIUS;
    p->spriteVariant = variant;   /* 0=crate, 1=barrel, 2=cone, 3=suitcase */

    /* Drop props when they get too far (recycle to nearby location) */
    if (p->active) {
        float maxDist = 2000.0f;
        for (int i = w->nextProp - 5; i < MAX_PROPS && i >= 0; i--) {
            DestructibleProp *other = &w->props[i];
            if (!other->active) continue;
            float d2 = DistSq(pos, other->position);
            if (d2 > maxDist * maxDist) {
                p->position = Vector2Add(other->position,
                    Vector2Scale(Vec2FromAngle(RandRange(0.0f, 6.2831f)),
                                 RandRange(40.0f, 80.0f)));
                break;
            }
        }
    }

    return idx;
}

/* ---- prop destruction updates ------------------------------------------------ */
void UpdateProps(GameWorld *w, float dt)
{
    (void)dt;
    for (int i = w->nextProp - 5; i >= 0 && i < MAX_PROPS; i++) {
        DestructibleProp *p = &w->props[i];
        if (!p->active) continue;

        /* Despawn very distant props */
        float farSq = 2800.0f * 2800.0f;
        float d2 = DistSq(p->position, w->player.position);
        if (d2 > farSq && i != w->nextProp) {
            p->active = false;
        }
    }
}

int SpawnPickup(GameWorld *w, PickupType type, Vector2 pos, int value)
{
    int idx;
    POOL_ACQUIRE(w->pickups, MAX_PICKUPS, w->nextPickup, idx);
    if (idx < 0) return -1;
    WorldPickup *p = &w->pickups[idx];
    p->active = true;
    p->type = type;
    p->position = pos;
    p->radius = (type == PICKUP_CHEST) ? 28.0f : 16.0f;
    p->value = value;
    return idx;
}

void SpawnFx(GameWorld *w, FxKind kind, Vector2 pos, Vector2 endPos, float radius, float life, Color color)
{
    int idx;
    POOL_ACQUIRE(w->fx, MAX_FX, w->nextFx, idx);
    if (idx < 0) return;
    Fx *f = &w->fx[idx];
    f->active = true;
    f->kind = kind;
    f->position = pos;
    f->endPos = endPos;
    f->radius = radius;
    f->life = f->maxLife = life;
    f->color = color;
}

/* ---- combat ---------------------------------------------------------------- */
float ApplyCrit(GameWorld *w, float dmg, bool *isCrit)
{
    bool crit = GetRandomValue(0, 999) < (int)(w->player.critChance * 1000.0f);
    if (isCrit) *isCrit = crit;
    return crit ? dmg * w->player.critMult : dmg;
}

void KillEnemy(GameWorld *w, int idx)
{
    Enemy *e = &w->enemies[idx];
    if (!e->active) return;
    e->active = false;
    w->aliveEnemies--;
    w->player.kills++;
    SpawnGem(w, e->position, e->xpValue);
    SpawnFx(w, FX_POP, e->position, Vector2Zero(), e->radius * 1.7f, 0.18f, ColorAlpha(WHITE, 0.7f));
}

void DamageEnemy(GameWorld *w, int idx, float dmg, Vector2 knock)
{
    Enemy *e = &w->enemies[idx];
    if (!e->active) return;
    bool crit = false;
    dmg = ApplyCrit(w, dmg, &crit);
    e->hp -= dmg;
    e->hitFlash = 0.1f;
    e->knock = Vector2Add(e->knock, knock);
    SpawnDamageNumber(w, e->position, (int)dmg, crit ? GOLD : WHITE, crit);
    if (e->hp <= 0.0f) KillEnemy(w, idx);
}

void BreakProp(GameWorld *w, int idx)
{
    DestructibleProp *pr = &w->props[idx];
    if (!pr->active) return;
    pr->active = false;

    /* Weighted drop table: Gold 45 / Meat 30 / Magnet 15 / Bomb 10 */
    int roll = GetRandomValue(0, 99);
    PickupType type;
    if      (roll < 45) type = PICKUP_GOLD;
    else if (roll < 75) type = PICKUP_MEAT;
    else if (roll < 90) type = PICKUP_MAGNET;
    else                type = PICKUP_BOMB;
    int value = (type == PICKUP_GOLD) ? GetRandomValue(10, 50) : 0;

    SpawnPickup(w, type, pr->position, value);
    SpawnFx(w, FX_POP, pr->position, Vector2Zero(), 34.0f, 0.22f, ColorAlpha((Color){ 200, 150, 80, 255 }, 0.8f));
}

void BreakPropsInCircle(GameWorld *w, Vector2 center, float radius)
{
    for (int i = 0; i < MAX_PROPS; i++) {
        DestructibleProp *pr = &w->props[i];
        if (!pr->active) continue;
        float rr = radius + pr->radius;
        if (DistSq(center, pr->position) <= rr * rr) BreakProp(w, i);
    }
}

void ApplyAreaDamage(GameWorld *w, Vector2 center, float radius, float dmg,
                     float knockback, float slowAmount, float slowTime)
{
    int cand[GRID_QUERY_CAP];
    int n = GridQuery(&w->enemyGrid, center, radius + MAX_ENEMY_RADIUS, cand, GRID_QUERY_CAP);
    for (int k = 0; k < n; k++) {
        int ei = cand[k];
        Enemy *e = &w->enemies[ei];
        if (!e->active) continue;
        float rr = radius + e->radius;
        float d2 = DistSq(center, e->position);
        if (d2 > rr * rr) continue;

        Vector2 kb = Vector2Zero();
        if (knockback > 0.0f) kb = Vector2Scale(Vector2Normalize(Vector2Subtract(e->position, center)), knockback);
        if (slowAmount > 0.0f) { e->slowAmount = slowAmount; e->slowTimer = slowTime; }
        DamageEnemy(w, ei, dmg, kb);
    }

    if (w->boss.active) {
        float rr = radius + w->boss.radius;
        if (DistSq(center, w->boss.position) <= rr * rr) {
            bool crit = false;
            float d = ApplyCrit(w, dmg, &crit);
            DamageBoss(w, d, crit);
        }
    }
    BreakPropsInCircle(w, center, radius);
}

void HealPlayer(GameWorld *w, float amount)
{
    Player *p = &w->player;
    float before = p->hp;
    p->hp = fminf(p->maxHp, p->hp + amount);
    if (p->hp - before >= 1.0f) {
        SpawnDamageNumber(w, p->position, (int)(p->hp - before), (Color){ 90, 255, 120, 255 }, false);
    }
}

void DamagePlayer(GameWorld *w, float dmg)
{
    Player *p = &w->player;
    if (p->invulnTimer > 0.0f || w->state != STATE_PLAYING) return;

    p->hp -= dmg;
    p->invulnTimer = 0.55f;
    p->hitFlash = 0.15f;
    AddTrauma(w, 0.25f);
    SpawnDamageNumber(w, p->position, (int)dmg, RED, false);

    if (p->hp > 0.0f) return;

    if (p->revives > 0) {                                      /* Epic+ armor perk */
        p->revives--;
        p->hp = p->maxHp * 0.5f;
        p->invulnTimer = 2.5f;
        for (int i = 0; i < MAX_ENEMIES; i++) {                /* shockwave clears the area */
            Enemy *e = &w->enemies[i];
            if (e->active && DistSq(e->position, p->position) < 350.0f * 350.0f) KillEnemy(w, i);
        }
        w->flashTimer = 0.4f;
        AddTrauma(w, 0.8f);
        SetBanner(w, "REVIVED!", 2.0f);
    } else {
        p->hp = 0.0f;
        w->state = STATE_GAME_OVER;
    }
}

void AddXp(GameWorld *w, int amount)
{
    Player *p = &w->player;
    p->xp += (int)ceilf((float)amount * p->xpMult);
    while (p->xp >= p->xpToNext) {
        p->xp -= p->xpToNext;
        p->level++;
        p->xpToNext = XpForLevel(p->level);
        w->pendingLevelUps++;
    }
}

/* ---- per-frame updates ------------------------------------------------------ */
void UpdatePlayer(GameWorld *w, float dt)
{
    Player *p = &w->player;
    UpdateInput(&w->input);

    p->position = Vector2Add(p->position, Vector2Scale(w->input.moveDir, p->speed * dt));
    EnforceMapBoundaries(w, &p->position, p->radius);
    if (w->boss.active && w->boss.arenaLocked) ConstrainToRect(&p->position, p->radius, w->boss.arenaBounds);

    float nearestDistSq = 1.0e30f;
    Vector2 targetPosition = Vector2Zero();
    bool hasTarget = false;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy *enemy = &w->enemies[i];
        if (!enemy->active) continue;

        float distSq = DistSq(p->position, enemy->position);
        if (distSq < nearestDistSq) {
            nearestDistSq = distSq;
            targetPosition = enemy->position;
            hasTarget = true;
        }
    }
    if (w->boss.active) {
        float distSq = DistSq(p->position, w->boss.position);
        if (distSq < nearestDistSq) {
            targetPosition = w->boss.position;
            hasTarget = true;
        }
    }
    if (hasTarget) {
        Vector2 aimDirection = Vector2Subtract(targetPosition, p->position);
        if (Vector2LengthSqr(aimDirection) > 1.0f) {
            w->input.facingDir = Vector2Normalize(aimDirection);
        }
    }

    if (p->invulnTimer > 0.0f) p->invulnTimer -= dt;
    if (p->hitFlash    > 0.0f) p->hitFlash    -= dt;

    /* Energy Drink: +1% max HP every 5 s per star */
    int drink = 0;
    for (int i = 0; i < MAX_SUPPLY_SLOTS; i++) {
        if (p->supplies[i].level > 0 && p->supplies[i].id == SUP_DRINK) drink = p->supplies[i].level;
    }
    if (drink > 0) {
        p->regenTimer += dt;
        if (p->regenTimer >= 5.0f) {
            p->regenTimer -= 5.0f;
            HealPlayer(w, p->maxHp * 0.01f * (float)drink * p->healMult);
        }
    }
}

static void LobImpact(GameWorld *w, const Projectile *pr)
{
    ApplyAreaDamage(w, pr->position, pr->aoeRadius, pr->damage, 140.0f, 0.0f, 0.0f);
    SpawnFx(w, FX_SLAM, pr->position, Vector2Zero(), pr->aoeRadius,
            0.3f, (Color){ 255, 190, 90, 255 });
    AddTrauma(w, 0.08f);
}

void UpdateProjectiles(GameWorld *w, float dt)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        Projectile *pr = &w->projectiles[i];
        if (!pr->active) continue;

        pr->position = Vector2Add(pr->position, Vector2Scale(pr->velocity, dt));

        if (pr->kind == PROJ_LOB) {
            pr->t += dt;
            if (pr->t >= pr->duration) { LobImpact(w, pr); pr->active = false; }
            continue;
        }
        pr->life -= dt;
        if (pr->life <= 0.0f) pr->active = false;
    }
}

void UpdateGems(GameWorld *w, float dt)
{
    Player *p = &w->player;
    float pickupR = PLAYER_PICKUP_RADIUS;
    float pickupSq = pickupR * pickupR;
    float farSq = 3000.0f * 3000.0f;

    for (int i = 0; i < MAX_GEMS; i++) {
        XpGem *g = &w->gems[i];
        if (!g->active) continue;

        float d2 = DistSq(g->position, p->position);
        if (!g->magnetized) {
            if (d2 < pickupSq) { g->magnetized = true; g->speed = 300.0f; }
            else if (d2 > farSq) g->active = false;            /* left far behind */
            continue;
        }

        g->speed = fminf(g->speed + 2200.0f * dt, 1700.0f);
        float d = sqrtf(d2);
        if (d <= p->radius + 6.0f || d <= g->speed * dt) {
            AddXp(w, g->value);
            g->active = false;
        } else {
            g->position = Vector2Add(g->position, Vector2Scale(Vector2Subtract(p->position, g->position), g->speed * dt / d));
        }
    }
}

static void CollectPickup(GameWorld *w, WorldPickup *pk)
{
    Player *p = &w->player;
    switch (pk->type) {
        case PICKUP_GOLD:
            p->runGold += pk->value;
            SpawnDamageNumber(w, p->position, pk->value, GOLD, false);
            break;
        case PICKUP_MEAT:
            HealPlayer(w, p->maxHp * 0.30f * p->healMult);
            break;
        case PICKUP_MAGNET:
            TriggerGlobalMagnet(w);
            break;
        case PICKUP_BOMB:
            TriggerScreenBomb(w);
            break;
        case PICKUP_CHEST:
            StartChestRoll(w, pk->value);
            break;
    }
    pk->active = false;
}

void UpdatePickups(GameWorld *w, float dt)
{
    (void)dt;
    Player *p = &w->player;
    for (int i = 0; i < MAX_PICKUPS; i++) {
        WorldPickup *pk = &w->pickups[i];
        if (!pk->active) continue;
        float rr = pk->radius + p->radius + 6.0f;
        float d2 = DistSq(pk->position, p->position);
        if (d2 <= rr * rr) {
            CollectPickup(w, pk);
            if (w->state != STATE_PLAYING) return;             /* chest opened: stop processing this frame */
        } else if (d2 > 2800.0f * 2800.0f && pk->type != PICKUP_CHEST) {
            pk->active = false;
        }
    }
}

void UpdateEffects(GameWorld *w, float dt)
{
    w->animTime += dt;
    if (w->flashTimer  > 0.0f) w->flashTimer  -= dt;
    if (w->bannerTimer > 0.0f) w->bannerTimer -= dt;

    for (int i = 0; i < MAX_FX; i++) {
        Fx *f = &w->fx[i];
        if (!f->active) continue;
        f->life -= dt;
        if (f->life <= 0.0f) f->active = false;
    }
    for (int i = 0; i < MAX_DAMAGE_TEXTS; i++) {
        DamageText *t = &w->texts[i];
        if (!t->active) continue;
        t->life -= dt;
        t->position.y -= 42.0f * dt;
        if (t->life <= 0.0f) t->active = false;
    }
}

/* ---- prop destruction helpers ------------------------------------------------ */
void TriggerScreenBomb(GameWorld *w)
{
    Rectangle view = GetWorldViewRect(w);
    Vector2 viewCenter = { view.x + view.width * 0.5f, view.y + view.height * 0.5f };
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *e = &w->enemies[i];
        if (!e->active || e->type == ENEMY_BRUTE || e->type == ENEMY_RING) continue;

        float d2 = DistSq(e->position, viewCenter);
        if (d2 <= view.width * view.width) {
            w->boss.active = true;    /* temporary flag for DamageBoss */
            DamageBoss(w, 999999.0f, false);   /* full bomb damage */
            w->boss.active = false;
        }
    }

    SpawnFx(w, FX_POP, viewCenter, Vector2Zero(), 640.0f, 1.2f, ColorAlpha((Color){ 255, 255, 255, 255 }, 0.9f));
    AddTrauma(w, 1.5f);
}

void TriggerGlobalMagnet(GameWorld *w)
{
    for (int i = 0; i < MAX_GEMS; i++) {
        XpGem *g = &w->gems[i];
        if (!g->active) continue;
        g->magnetized = true;
        SpawnFx(w, FX_RING, g->position, Vector2Zero(), 36.0f, 0.15f, ColorAlpha(WHITE, 0.8f));
    }
}
