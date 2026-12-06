#ifndef ENTITIES_H
#define ENTITIES_H

#include "game_types.h"
#include "save_system.h"

/* ---- world lifecycle ------------------------------------------------------- */
void InitGameWorld(GameWorld *world, const SaveData *save, int chapter);
Rectangle GetWorldViewRect(const GameWorld *world);

/* ---- O(1) amortized pool spawners (return slot index or -1 when full) ------- */
int  SpawnEnemy(GameWorld *w, EnemyType type, Vector2 pos, float hpMult, float atkMult);
int  SpawnProjectile(GameWorld *w, ProjectileKind kind, Vector2 pos, Vector2 vel,
                     float radius, float damage, float life, int pierce, bool fromPlayer);
int  SpawnLobProjectile(GameWorld *w, Vector2 start, Vector2 end, float duration,
                        float aoeRadius, float damage, float visualRadius);
int  SpawnGem(GameWorld *w, Vector2 pos, int value);
int  SpawnProp(GameWorld *w, Vector2 pos, int variant);
int  SpawnPickup(GameWorld *w, PickupType type, Vector2 pos, int value);
void SpawnFx(GameWorld *w, FxKind kind, Vector2 pos, Vector2 endPos, float radius, float life, Color color);

/* ---- combat resolution ------------------------------------------------------ */
float ApplyCrit(GameWorld *w, float dmg, bool *isCrit);
void  DamageEnemy(GameWorld *w, int idx, float dmg, Vector2 knock);
void  KillEnemy(GameWorld *w, int idx);
void  ApplyAreaDamage(GameWorld *w, Vector2 center, float radius, float dmg,
                      float knockback, float slowAmount, float slowTime);
void  BreakProp(GameWorld *w, int idx);
void  BreakPropsInCircle(GameWorld *w, Vector2 center, float radius);
void  DamagePlayer(GameWorld *w, float dmg);
void  HealPlayer(GameWorld *w, float amount);
void  AddXp(GameWorld *w, int amount);
int   XpForLevel(int level);
void  AddTrauma(GameWorld *w, float amount);

/* ---- per-frame updates ------------------------------------------------------ */
void UpdatePlayer(GameWorld *w, float dt);
void UpdateProjectiles(GameWorld *w, float dt);
void UpdateGems(GameWorld *w, float dt);
void UpdatePickups(GameWorld *w, float dt);
void UpdateEffects(GameWorld *w, float dt);      /* Fx + damage texts + banner/flash timers */
void TriggerScreenBomb(GameWorld *w);
void TriggerGlobalMagnet(GameWorld *w);

#endif /* ENTITIES_H */
