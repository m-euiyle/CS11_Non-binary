/* ============================================================================
 *  game_types.h  --  Shared enums, constants and core structs (GameWorld)
 *  Data definitions only (plus a few tiny inline helpers). No .c file.
 * ========================================================================== */
#ifndef GAME_TYPES_H
#define GAME_TYPES_H

#include <stdbool.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include "raylib.h"
#include "raymath.h"

/* ----------------------------------------------------------------------------
 *  Window, pool capacities and gameplay constants
 * -------------------------------------------------------------------------- */
#define SCREEN_W              1280
#define SCREEN_H              720

#define MAX_ENEMIES           2500
#define MAX_PROJECTILES       5000
#define MAX_GEMS              2500
#define MAX_PROPS             128
#define MAX_PICKUPS           64
#define MAX_DAMAGE_TEXTS      160
#define MAX_FX                256
#define MAX_ZONES             48
#define MAX_WEAPON_SLOTS      6
#define MAX_SUPPLY_SLOTS      6
#define MAX_CHAPTERS          3

#define GRID_CELL_SIZE        64.0f
#define GRID_BUCKETS          8192            /* must be a power of two */
#define GRID_MAX_ITEMS        MAX_ENEMIES

#define JOY_MAX_RADIUS        65.0f
#define JOY_DEADZONE          8.0f

#define PLAYER_RADIUS         16.0f
#define PLAYER_BASE_SPEED     230.0f
#define PLAYER_BASE_HP        80.0f
#define PLAYER_PICKUP_RADIUS  90.0f
#define MAX_ENEMY_RADIUS      24.0f
#define PROP_RADIUS           20.0f

#define RUN_LENGTH_SECONDS    900.0f
#define BOSS_TELEGRAPH_TIME   1.0f
#define CORRIDOR_WIDTH        900.0f
#define BOX_SIZE              1600.0f
#define ARENA_SIZE            800.0f
#define RING_START_RADIUS     550.0f

/* ----------------------------------------------------------------------------
 *  Enumerations
 * -------------------------------------------------------------------------- */
typedef enum {
    STATE_TITLE = 0,
    STATE_LOADOUT,
    STATE_PLAYING,
    STATE_LEVEL_UP,
    STATE_CHEST_ROLL,
    STATE_PAUSED,
    STATE_GAME_OVER,
    STATE_VICTORY
} GameState;

typedef enum {
    MAP_INFINITE_PLANE = 0,
    MAP_VERTICAL_CORRIDOR,
    MAP_ENCLOSED_BOX
} MapType;

typedef enum {
    WPN_KUNAI = 0,
    WPN_SHOTGUN,
    WPN_FORCEFIELD,
    WPN_GUARDIAN,
    WPN_BRICK,
    WPN_LIGHTNING,
    WPN_COUNT
} WeaponId;

typedef enum {
    SUP_SCROLL = 0,     /* Koga Ninja Scroll  -> Kunai       */
    SUP_BULLET,         /* Hi-Power Bullet    -> Shotgun     */
    SUP_DRINK,          /* Energy Drink       -> Forcefield  */
    SUP_EXO,            /* Exo-Bracer         -> Guardian    */
    SUP_FITNESS,        /* Fitness Guide      -> Brick       */
    SUP_CUBE,           /* Energy Cube        -> Lightning   */
    SUP_COUNT
} SupplyId;

typedef enum { ENEMY_ZOMBIE = 0, ENEMY_BAT, ENEMY_BRUTE, ENEMY_RING, ENEMY_TYPE_COUNT } EnemyType;

typedef enum {
    PROJ_KUNAI = 0,
    PROJ_SHURIKEN,
    PROJ_PELLET,
    PROJ_BULLET,
    PROJ_LOB,           /* Brick / Dumbbell: lobbed on a gravity arc, explodes on landing */
    PROJ_BOSS_BULLET
} ProjectileKind;

typedef enum {
    PICKUP_GOLD = 0,
    PICKUP_MEAT,
    PICKUP_MAGNET,
    PICKUP_BOMB,
    PICKUP_CHEST
} PickupType;

typedef enum {
    FX_RING = 0,
    FX_POP,
    FX_BOLT,
    FX_SLAM,
    FX_SLASH,
    FX_MUZZLE,
    FX_AURA
} FxKind;

typedef enum { ITEM_RING_PICKUP = 0, ITEM_COUNT } ItemVariant;

/* ---------------------------------------------------------------------------- */
#define MAX_ITEMS           32       /* ring pickup items + other pickups */

typedef enum {
    BOSS_STATE_IDLE = 0,
    BOSS_STATE_TELEGRAPH,
    BOSS_STATE_ATTACKING,
    BOSS_STATE_RECOVER
} BossAIState;

typedef enum { BOSS_ATK_DASH = 0, BOSS_ATK_SPIRAL, BOSS_ATK_SLAM } BossAttack;

typedef enum {
    CARD_WEAPON_NEW = 0,
    CARD_WEAPON_UP,
    CARD_WEAPON_EVO,
    CARD_WEAPON_FUSION,
    CARD_SUPPLY_NEW,
    CARD_SUPPLY_UP,
    CARD_GOLD,
    CARD_HEAL
} CardType;

/* ----------------------------------------------------------------------------
 *  Input
 * -------------------------------------------------------------------------- */
typedef struct {
    bool    active;
    Vector2 origin;       /* Screen-space anchor where touch/click started   */
    Vector2 current;      /* Current clamped drag position                   */
    Vector2 moveDir;      /* Normalized movement vector (0,0 when idle)      */
    Vector2 facingDir;    /* Last non-zero normalized direction ({1,0} init) */
    float   maxRadius;    /* Default 65                                      */
    float   deadzone;     /* Default 8                                       */
    /* internals */
    bool    pointerWasDown;
    double  lastJoyActivation;
    double  lastKeyActivation;
} VirtualJoystick;

/* ----------------------------------------------------------------------------
 *  Inventory
 * -------------------------------------------------------------------------- */
typedef struct {
    WeaponId id;
    SupplyId requiredSupply;
    int      level;           /* 0 = empty, 1..5 stars, 6 when EVO'd or fused */
    bool     isEvo;
    bool     isFusion;
    WeaponId fusionPartner;
    float    baseCooldown;    /* seconds, before player multipliers       */
    float    cooldownTimer;
    float    baseDamage;      /* before player multipliers                */
    int      projectileCount;
    float    activeTimer;     /* Guardian uptime                          */
    float    angle;           /* Guardian orbit angle                     */
} WeaponSlot;

typedef struct {
    SupplyId id;
    int      level;           /* 0 = empty slot, 1..5 */
} SupplySlot;

typedef struct {
    Vector2 position;
    float   radius;
    float   hp, maxHp, baseMaxHp;
    float   baseAtk;          /* flat ATK from gear                       */
    float   speed;
    float   invulnTimer, hitFlash, regenTimer;
    int     level, xp, xpToNext;
    WeaponSlot weapons[MAX_WEAPON_SLOTS];
    SupplySlot supplies[MAX_SUPPLY_SLOTS];
    /* derived (RecalcPlayerStats) */
    float   atkMult, cdMult, durMult, xpMult;
    /* gear perks (ApplyLoadoutToPlayer) */
    float   xpGearBonus, critChance, critMult, healMult, speedBonus;
    int     revives;
    /* run stats */
    int     runGold;
    int     kills;
} Player;

/* ----------------------------------------------------------------------------
 *  Pooled entities
 * -------------------------------------------------------------------------- */
typedef struct {
    bool    active;
    uint8_t type;
    Vector2 position;
    Vector2 knock;
    float   radius;
    float   hp, maxHp;
    float   atk;
    float   speed;
    float   slowTimer, slowAmount;
    float   hitFlash;
    float   guardianCd;
    float   ringAngle;
    int     xpValue;
} Enemy;

typedef struct {
    bool    active;
    bool    fromPlayer;
    uint8_t kind;
    Vector2 position;
    Vector2 velocity;
    Vector2 start;            /* PROJ_LOB */
    float   radius;
    float   damage;
    float   life;
    int     pierce;           /* extra enemies it can pass through */
    int     lastHit[2];
    float   t, duration;      /* PROJ_LOB arc progress */
    float   aoeRadius;        /* PROJ_LOB explosion radius */
} Projectile;

typedef struct {
    bool    active;
    Vector2 position;
    int     value;
    float   speed;
    bool    magnetized;
} XpGem;

typedef struct {
    bool    active;
    Vector2 position;
    float   radius;
    int     spriteVariant;
} DestructibleProp;

typedef struct {
    bool       active;
    PickupType type;
    Vector2    position;
    float      radius;
    int        value;         /* gold amount / chest item count */
} WorldPickup;

typedef struct {
    bool    active;
    Vector2 position;
    int     value;
    float   life, maxLife;
    Color   color;
    bool    crit;
} DamageText;

typedef struct {
    bool    active;
    FxKind  kind;
    Vector2 position;
    Vector2 endPos;
    float   radius;
    float   life, maxLife;
    Color   color;
} Fx;

typedef struct {              /* Supercell lingering electric pool */
    bool    active;
    Vector2 position;
    float   radius;
    float   life, maxLife;
    float   tick;
    float   damage;
} Zone;

/* ----------------------------------------------------------------------------
 *  Boss, waves, cards, results
 * -------------------------------------------------------------------------- */
typedef struct {
    bool        active;
    int         bossId;
    Vector2     position;
    Vector2     targetPos;
    float       radius;
    int         hp;
    int         maxHp;
    BossAIState aiState;
    float       stateTimer;
    Rectangle   arenaBounds;
    /* extras */
    bool        arenaLocked;
    int         attack;       /* BossAttack */
    int         lastAttack;
    Vector2     startPos;
    Vector2     dashDir;
    float       attackTimer;
    float       attackDuration;
    float       shotTimer;
    float       spiralAngle;
    float       z;            /* jump height for slam */
    float       hitFlash;
    float       hitCd;        /* per-hit cooldown for orbiting weapons */
} BossEntity;

typedef struct {
    float spawnInterval;      /* seconds between spawn groups */
    int   groupSize;
    float hpMult;
    float atkMult;
    int   maxAlive;
    int   wZombie, wBat, wBrute;  /* spawn weights */
} WaveConfig;

typedef struct {
    CardType type;
    int      id;              /* WeaponId or SupplyId, depending on type */
    int      newLevel;        /* New rank, or partner WeaponId for fusion */
} UpgradeCard;

typedef struct {
    int         count;        /* 1, 3 or 5 */
    UpgradeCard cards[5];
    float       timer;
    int         bonusGold;
} ChestRoll;

typedef struct {
    bool  victory;
    int   kills;
    float time;
    int   gold;
    int   blueprints;
    bool  unlockedChapter;
    bool  gotDrop;
    int   dropSlot, dropRarity, dropItemId;
} RunSummary;

/* ----------------------------------------------------------------------------
 *  Uniform spatial hash grid (64 px cells, linked-list buckets, zero alloc)
 * -------------------------------------------------------------------------- */
typedef struct {
    int      head[GRID_BUCKETS];
    int      next[GRID_MAX_ITEMS];
    uint32_t stamp[GRID_BUCKETS];
    uint32_t curStamp;
} SpatialGrid;

/* ----------------------------------------------------------------------------
 *  GameWorld : the single heap-allocated struct holding every gameplay pool
 * -------------------------------------------------------------------------- */
typedef struct {
    GameState state;
    MapType   mapType;
    int       chapter;
    float     chapterScale;
    Rectangle mapBounds;          /* MAP_ENCLOSED_BOX only */

    float runTimer;               /* seconds into the chapter (frozen in boss fights) */
    float animTime;
    float spawnTimer;
    float propSpawnTimer;

    VirtualJoystick input;
    Player          player;
    Camera2D        camera;
    float           trauma;
    float           flashTimer;
    char            bannerText[48];
    float           bannerTimer;

    /* wave director */
    bool      bossTriggered[3];
    bool      rushTriggered[3];
    int       hordeRemaining;
    float     hordeAccum;
    bool      ringPending;
    float     ringDelay;
    bool      ringActive;
    Vector2   ringCenter;
    float     ringRadius;
    int       bossesDefeated;
    BossEntity boss;

    /* level-up draft / chest */
    UpgradeCard draft[3];
    int         draftCount;
    int         pendingLevelUps;
    ChestRoll   chest;

    /* results */
    RunSummary summary;
    bool       resultsApplied;

    /* pools + free-list cursors */
    int aliveEnemies;
    int nextEnemy, nextProjectile, nextGem, nextProp, nextPickup, nextText, nextFx, nextZone;

    Enemy            enemies[MAX_ENEMIES];
    Projectile       projectiles[MAX_PROJECTILES];
    XpGem            gems[MAX_GEMS];
    DestructibleProp props[MAX_PROPS];
    WorldPickup      pickups[MAX_PICKUPS];
    DamageText       texts[MAX_DAMAGE_TEXTS];
    Fx               fx[MAX_FX];
    Zone             zones[MAX_ZONES];

    SpatialGrid enemyGrid;
    SpatialGrid propGrid;
} GameWorld;

/* ----------------------------------------------------------------------------
 *  Tiny inline helpers
 * -------------------------------------------------------------------------- */
static inline float Rand01(void)                  { return (float)GetRandomValue(0, 10000) / 10000.0f; }
static inline float RandRange(float a, float b)   { return a + (b - a) * Rand01(); }
static inline Vector2 Vec2FromAngle(float a)      { return (Vector2){ cosf(a), sinf(a) }; }
static inline float DistSq(Vector2 a, Vector2 b)  { float dx = a.x - b.x, dy = a.y - b.y; return dx * dx + dy * dy; }
static inline void  SetBanner(GameWorld *w, const char *text, float seconds)
{
    strncpy(w->bannerText, text, sizeof(w->bannerText) - 1);
    w->bannerText[sizeof(w->bannerText) - 1] = '\0';
    w->bannerTimer = seconds;
}

#endif /* GAME_TYPES_H */
