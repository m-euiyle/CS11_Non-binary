/* ============================================================================
 *  wave_director.c -- 15-minute combat pacing, horde rushes, locked boss arenas
 * ========================================================================== */
#include "wave_director.h"
#include "entities.h"
#include "map.h"

#define WAVE_DURATION              60.0f
#define SPAWN_GROUP_SIZE           50
#define WAVE_CONFIG_COUNT          15
#define RUSH_DURATION              10.0f
#define RUSH_ENEMY_COUNT           150
#define RING_ENEMY_COUNT           32
#define ENEMY_SPAWN_MARGIN         (MAX_ENEMY_RADIUS * 2.0f)

static void UpdateBossAI(GameWorld *w, float dt);

static const WaveConfig kWaveConfigs[16] = {
    [1] = { 8.0f, SPAWN_GROUP_SIZE, 1.0f, 1.0f, 2, 3, 2 },   /* minute 0 */
    [2] = { 7.0f, SPAWN_GROUP_SIZE * 1.2f, 1.1f, 1.05f, 2, 4, 2 },
    [3] = { 6.0f, SPAWN_GROUP_SIZE * 1.4f, 1.2f, 1.1f, 3, 5, 2 },
    [4] = { 5.5f, SPAWN_GROUP_SIZE * 1.6f, 1.3f, 1.15f, 3, 6, 3 },
    [5] = { 5.0f, SPAWN_GROUP_SIZE * 1.8f, 1.4f, 1.2f, 4, 8, 4 },   /* + BRUTE */
    [6] = { 4.5f, SPAWN_GROUP_SIZE * 2.0f, 1.5f, 1.25f, 5, 10, 5 },
    [7] = { 4.0f, SPAWN_GROUP_SIZE * 2.2f, 1.6f, 1.3f, 5, 12, 6 },   /* + RING */
    [8] = { 3.8f, SPAWN_GROUP_SIZE * 2.4f, 1.7f, 1.35f, 5, 14, 7 },
    [9] = { 3.6f, SPAWN_GROUP_SIZE * 2.6f, 1.8f, 1.4f, 6, 16, 8 },
    [10] = { 3.5f, SPAWN_GROUP_SIZE * 2.8f, 1.9f, 1.45f, 6, 18, 9 },
    [11] = { 3.3f, SPAWN_GROUP_SIZE * 3.0f, 2.0f, 1.5f, 7, 20, 10 },
    [12] = { 3.2f, SPAWN_GROUP_SIZE * 3.2f, 2.1f, 1.55f, 7, 22, 11 },
    [13] = { 3.0f, SPAWN_GROUP_SIZE * 3.4f, 2.2f, 1.6f, 8, 24, 12 },
    [14] = { 2.9f, SPAWN_GROUP_SIZE * 3.6f, 2.3f, 1.65f, 8, 26, 13 },
    [15] = { 2.8f, SPAWN_GROUP_SIZE * 3.8f, 2.4f, 1.7f, 9, 30, 15 },   /* + BRUTE */
};

/* ---- enemy spawning helpers -------------------------------------------- */
static const WaveConfig *GetWaveConfig(float runTimer)
{
    int minute = (int)(runTimer / WAVE_DURATION);
    if (minute < 0) minute = 0;
    if (minute >= WAVE_CONFIG_COUNT) minute = WAVE_CONFIG_COUNT - 1;
    return &kWaveConfigs[minute + 1];
}

static Vector2 RandomEnemySpawnPosition(const GameWorld *w)
{
    Rectangle view = GetWorldViewRect(w);
    float x = 0.0f;
    float y = 0.0f;

    if (w->mapType == MAP_VERTICAL_CORRIDOR) {
        x = RandRange(32.0f + MAX_ENEMY_RADIUS,
                      CORRIDOR_WIDTH - 32.0f - MAX_ENEMY_RADIUS);
        y = (GetRandomValue(0, 1) == 0)
            ? view.y - ENEMY_SPAWN_MARGIN
            : view.y + view.height + ENEMY_SPAWN_MARGIN;
    } else if (w->mapType == MAP_ENCLOSED_BOX) {
        Rectangle bounds = w->mapBounds;
        int side = GetRandomValue(0, 3);
        if (side == 0 || side == 1) {
            x = RandRange(bounds.x + MAX_ENEMY_RADIUS,
                          bounds.x + bounds.width - MAX_ENEMY_RADIUS);
            y = side == 0 ? bounds.y + MAX_ENEMY_RADIUS
                          : bounds.y + bounds.height - MAX_ENEMY_RADIUS;
        } else {
            x = side == 2 ? bounds.x + MAX_ENEMY_RADIUS
                          : bounds.x + bounds.width - MAX_ENEMY_RADIUS;
            y = RandRange(bounds.y + MAX_ENEMY_RADIUS,
                          bounds.y + bounds.height - MAX_ENEMY_RADIUS);
        }
    } else {
        int side = GetRandomValue(0, 3);
        if (side == 0 || side == 1) {
            x = RandRange(view.x, view.x + view.width);
            y = side == 0 ? view.y - ENEMY_SPAWN_MARGIN
                          : view.y + view.height + ENEMY_SPAWN_MARGIN;
        } else {
            x = side == 2 ? view.x - ENEMY_SPAWN_MARGIN
                          : view.x + view.width + ENEMY_SPAWN_MARGIN;
            y = RandRange(view.y, view.y + view.height);
        }
    }

    return (Vector2){ x, y };
}

static EnemyType PickWaveEnemyType(const WaveConfig *cfg)
{
    int totalWeight = cfg->wZombie + cfg->wBat + cfg->wBrute;
    if (totalWeight <= 0) return ENEMY_ZOMBIE;

    int roll = GetRandomValue(0, totalWeight - 1);
    if (roll < cfg->wZombie) return ENEMY_ZOMBIE;
    roll -= cfg->wZombie;
    if (roll < cfg->wBat) return ENEMY_BAT;
    return ENEMY_BRUTE;
}

static void SpawnWave(GameWorld *w, const WaveConfig *cfg)
{
    int batchSize = (int)ceilf((float)cfg->groupSize *
                               cfg->spawnInterval / WAVE_DURATION);
    if (batchSize < 1) batchSize = 1;

    for (int i = 0; i < batchSize; i++) {
        EnemyType type = PickWaveEnemyType(cfg);
        if (SpawnEnemy(w, type, RandomEnemySpawnPosition(w),
                       cfg->hpMult * w->chapterScale,
                       cfg->atkMult * w->chapterScale) < 0) {
            break;
        }
    }
}

static void SpawnRushEnemies(GameWorld *w, float dt)
{
    if (w->hordeRemaining <= 0) return;

    w->hordeAccum += dt;
    float interval = RUSH_DURATION / (float)RUSH_ENEMY_COUNT;
    while (w->hordeRemaining > 0 && w->hordeAccum >= interval) {
        EnemyType type = GetRandomValue(0, 1) == 0 ? ENEMY_BAT : ENEMY_ZOMBIE;
        SpawnEnemy(w, type, RandomEnemySpawnPosition(w), 0.65f, 0.8f);
        w->hordeRemaining--;
        w->hordeAccum -= interval;
    }
}

static void SpawnRingEnemies(GameWorld *w, const WaveConfig *cfg)
{
    for (int i = 0; i < RING_ENEMY_COUNT; i++) {
        float angle = 2.0f * PI * (float)i / (float)RING_ENEMY_COUNT;
        Vector2 offset = Vector2Scale(Vec2FromAngle(angle), w->ringRadius);
        int idx = SpawnEnemy(w, ENEMY_RING,
                             Vector2Add(w->ringCenter, offset),
                             cfg->hpMult, cfg->atkMult);
        if (idx >= 0) w->enemies[idx].ringAngle = angle;
    }
}

static void UpdateEnemies(GameWorld *w, float dt)
{
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *enemy = &w->enemies[i];
        if (!enemy->active) continue;

        Vector2 toPlayer = Vector2Subtract(w->player.position, enemy->position);
        if (Vector2LengthSqr(toPlayer) > 0.0f) {
            toPlayer = Vector2Normalize(toPlayer);
        }

        float slow = 1.0f;
        if (enemy->slowTimer > 0.0f) {
            enemy->slowTimer = fmaxf(0.0f, enemy->slowTimer - dt);
            slow -= enemy->slowAmount;
        } else {
            enemy->slowAmount = 0.0f;
        }

        Vector2 velocity = Vector2Scale(toPlayer, enemy->speed * fmaxf(0.0f, slow));
        velocity = Vector2Add(velocity, enemy->knock);
        enemy->position = Vector2Add(enemy->position, Vector2Scale(velocity, dt));
        enemy->knock = Vector2Scale(enemy->knock, expf(-8.0f * dt));
        if (enemy->hitFlash > 0.0f) enemy->hitFlash = fmaxf(0.0f, enemy->hitFlash - dt);

        EnforceMapBoundaries(w, &enemy->position, enemy->radius);
    }
}

/* ---- wave director update -------------------------------------------------- */
void UpdateWaveDirector(GameWorld *w, float dt)
{
    if (w->state != STATE_PLAYING) return;

    if (w->boss.active) {
        UpdateBossAI(w, dt);
    } else {
        w->runTimer += dt;
    }

    UpdateEnemies(w, dt);

    /* Swarm rushes at 3:00, 7:00, 11:00 */
    const int rushTimes[] = { 180, 420, 660 };   /* seconds from start of chapter */
    for (int t = 0; t < 3; t++) {
        if (w->runTimer >= (float)rushTimes[t] && !w->rushTriggered[t]) {
            w->rushTriggered[t] = true;
            w->ringPending = true;
            w->hordeRemaining = RUSH_ENEMY_COUNT;
            w->hordeAccum = 0.0f;
        }
    }

    /* Ring encirclement */
    if (w->ringPending && !w->ringActive) {
        w->ringCenter = w->player.position;
        w->ringRadius = RING_START_RADIUS;
        w->ringDelay = 1.0f;
        w->ringActive = true;
        w->ringPending = false;
        SpawnRingEnemies(w, GetWaveConfig(w->runTimer));
    }
    if (w->ringActive) UpdateRingRush(w, dt);
    SpawnRushEnemies(w, dt);

    /* Spawn enemies normally */
    if (w->spawnTimer <= 0.0f) {
        const WaveConfig *cfg = GetWaveConfig(w->runTimer);
        SpawnWave(w, cfg);
        w->spawnTimer = cfg->spawnInterval;
    } else {
        w->spawnTimer -= dt;
    }

    /* Boss encounters at 5:00, 10:00, 15:00 */
    const int bossTimes[] = { 300, 600, 900 };
    for (int i = 0; i < 3; i++) {
        if (w->runTimer >= (float)bossTimes[i] && !w->bossTriggered[i]) {
            StartBossFight(w, i);
            break;
        }
    }
}

/* ---- ring rush update ---------------------------------------------------- */
void UpdateRingRush(GameWorld *w, float dt)
{
    w->ringRadius -= 25.0f * dt;   /* contract inward */
    if (w->ringRadius < RING_START_RADIUS - 280.0f) {
        w->ringActive = false;
    } else {
        for (int i = 0; i < MAX_ENEMIES; i++) {
            Enemy *e = &w->enemies[i];
            if (!e->active || e->type != ENEMY_RING) continue;
            e->position = Vector2Add(
                w->ringCenter,
                Vector2Scale(Vec2FromAngle(e->ringAngle), w->ringRadius));
        }
    }
}

/* ---- damage boss ------------------------------------------------------------- */
void DamageBoss(GameWorld *w, float dmg, int crit)
{
    BossEntity *boss = &w->boss;
    if (!boss->active || !boss->arenaLocked) return;

    bool isCrit = crit != 0;
    dmg = ApplyCrit(w, dmg, &isCrit);

    boss->hp -= (int)dmg;
    if (boss->hp < 0) boss->hp = 0;

    w->boss.hitFlash = 0.15f;
    if (boss->hp == 0) EndBossFight(w);
}

/* ---- ring damage ----------------------------------------------------------- */
void RingDamage(GameWorld *w, float radius)
{
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *e = &w->enemies[i];
        if (!e->active) continue;

        float dist = sqrtf(DistSq(e->position, w->ringCenter));
        if (dist < radius + e->radius) {
            DamageEnemy(w, i, e->atk * 0.5f, Vector2Zero());
        }
    }
}

/* ---- ring pickup ----------------------------------------------------------- */
void RingPickup(GameWorld *w)
{
    SpawnPickup(w, PICKUP_CHEST, w->ringCenter, 1);
}

/* ---- boss fight sequence ------------------------------------------------- */
static const int kBossHp[] = { 5000, 12000, 20000 };   /* chapters 5, 10, 15 */
static const int kBossIds[] = { 1, 2, 3 };

void StartBossFight(GameWorld *w, int bossId)
{
    w->bossTriggered[bossId] = true;

    /* Lock arena bounds (800x800 px centered on player) */
    Rectangle arena = { w->player.position.x - ARENA_SIZE * 0.5f,
                        w->player.position.y - ARENA_SIZE * 0.5f,
                        ARENA_SIZE, ARENA_SIZE };

    /* Push back standard enemies outside arena */
    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy *e = &w->enemies[i];
        if (!e->active) continue;
        float rr = e->radius + ARENA_SIZE * 1.2f;
        if (DistSq(e->position, w->player.position) > rr * rr) KillEnemy(w, i);
    }

    /* Spawn boss */
    int hp = kBossHp[bossId];
    int xp = hp / 5;

    BossEntity *boss = &w->boss;
    memset(boss, 0, sizeof(*boss));
    boss->active = true;
    boss->arenaLocked = true;
    boss->hp = boss->maxHp = hp;
    boss->position = w->player.position;
    boss->radius = 48.0f;
    boss->aiState = BOSS_STATE_IDLE;
    boss->arenaBounds = arena;
    boss->bossId = kBossIds[bossId];
    boss->startPos = w->player.position;

    AddXp(w, xp);
}

void EndBossFight(GameWorld *w)
{
    BossEntity *boss = &w->boss;
    if (!boss->active) return;

    Vector2 position = boss->position;
    w->boss.active = false;
    w->boss.arenaLocked = false;
    w->bossesDefeated++;
    SpawnPickup(w, PICKUP_CHEST, position, 1);
    SetBanner(w, "BOSS DEFEATED!", 2.0f);

}

/* ---- boss AI update ------------------------------------------------------- */
static void UpdateBossAI(GameWorld *w, float dt)
{
    if (!w->boss.active || !w->boss.arenaLocked) return;

    BossEntity *boss = &w->boss;
    boss->attackTimer += dt;

    switch (boss->aiState) {
        case BOSS_STATE_IDLE:
            if (boss->attackTimer >= 2.0f) {
                boss->aiState = BOSS_STATE_TELEGRAPH;
                boss->attackTimer = 0.0f;
            }
            break;

        case BOSS_STATE_TELEGRAPH:
            if (boss->attackTimer >= BOSS_TELEGRAPH_TIME) {
                boss->aiState = BOSS_STATE_ATTACKING;
                boss->attackTimer = 0.0f;
                float distSq = DistSq(w->player.position, boss->position);
                float attackRadius = boss->radius + w->player.radius + 100.0f;
                if (distSq <= attackRadius * attackRadius) {
                    DamagePlayer(w, 20.0f + 10.0f * (float)(boss->bossId - 1));
                }
            }
            break;

        case BOSS_STATE_ATTACKING:
            if (boss->attackTimer >= 0.6f) {
                boss->aiState = BOSS_STATE_RECOVER;
                boss->attackTimer = 0.0f;
            }
            break;

        case BOSS_STATE_RECOVER:
            if (boss->attackTimer >= 2.0f) {
                boss->aiState = BOSS_STATE_IDLE;
                boss->attackTimer = 0.0f;
            }
            break;
    }
}

/* ---- lucky chest spawn ---------------------------------------------------- */
void SpawnLuckyChest(GameWorld *w)
{
    Vector2 position = Vector2Add(w->player.position,
        (Vector2){RandRange(-100.0f, 100.0f), RandRange(-100.0f, 100.0f)});
    SpawnPickup(w, PICKUP_CHEST, position, 1);
}

/* ---- ring pickup ----------------------------------------------------------- */
void UpdateRingPickup(GameWorld *w, float dt)
{
    (void)w;
    (void)dt;
}
