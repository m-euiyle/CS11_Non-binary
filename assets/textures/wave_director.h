/* ============================================================================
 *  wave_director.h -- 15-minute combat pacing, horde rushes, locked boss arenas
 * ========================================================================== */
#ifndef WAVE_DIRECTOR_H
#define WAVE_DIRECTOR_H

#include "game_types.h"

/* ---- per-frame --------------------------------------------------------------- */
void UpdateWaveDirector(GameWorld *w, float dt);
void DamageBoss(GameWorld *w, float dmg, int crit);

/* ---- sequence start / end --------------------------------------------------- */
void StartBossFight(GameWorld *w, int bossId);
void EndBossFight(GameWorld *w);

/* ---- horde ring updates (encirclement contracts inward) ---------------------- */
void UpdateRingRush(GameWorld *w, float dt);
bool RingActive(GameWorld *w);

#endif /* WAVE_DIRECTOR_H */
