#ifndef SPATIAL_GRID_H
#define SPATIAL_GRID_H

#include "game_types.h"

#define GRID_QUERY_CAP 512

void GridClear(SpatialGrid *g);
void GridInsert(SpatialGrid *g, int index, Vector2 pos);

/* Collect candidate indices whose cell overlaps the AABB of (center, radius).
   Candidates are NOT distance-filtered: callers do the exact circle test. */
int  GridQuery(SpatialGrid *g, Vector2 center, float radius, int *out, int maxOut);

/* Rebuilds both grids from the active pools (call once per frame, after spawning). */
void BuildSpatialGrids(GameWorld *world);

/* Closest active enemy within maxRange (expanding ring search), or -1. */
int  FindNearestEnemy(GameWorld *world, Vector2 pos, float maxRange);

/* Player projectiles vs enemies/boss/props, boss bullets vs player, enemy contact damage. */
void ResolveCollisions(GameWorld *world, float dt);

#endif /* SPATIAL_GRID_H */
