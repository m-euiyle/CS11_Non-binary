/* ============================================================================
 *  spatial_grid.c -- 64x64 px uniform spatial hash (linked-list buckets)
 *  Zero allocations: head[] / next[] arrays live inside GameWorld.
 * ========================================================================== */
#include "spatial_grid.h"
#include "entities.h"
#include "wave_director.h"

#define BOSS_HIT_ID 1000000

static inline int CellCoord(float v) { return (int)floorf(v / GRID_CELL_SIZE); }

static inline uint32_t CellHash(int cx, int cy)
{
    uint32_t h = ((uint32_t)cx * 73856093u) ^ ((uint32_t)cy * 19349663u);
    return h & (GRID_BUCKETS - 1);
}

void GridClear(SpatialGrid *g)
{
    memset(g->head, 0xFF, sizeof(g->head));          /* every int = -1 (empty) */
}

void GridInsert(SpatialGrid *g, int index, Vector2 pos)
{
    uint32_t b = CellHash(CellCoord(pos.x), CellCoord(pos.y));
    g->next[index] = g->head[b];
    g->head[b] = index;
}

int GridQuery(SpatialGrid *g, Vector2 c, float r, int *out, int maxOut)
{
    int x0 = CellCoord(c.x - r), x1 = CellCoord(c.x + r);
    int y0 = CellCoord(c.y - r), y1 = CellCoord(c.y + r);
    int n = 0;

    g->curStamp++;                                   /* stamp avoids visiting a bucket twice on hash collisions */
    if (g->curStamp == 0) { memset(g->stamp, 0, sizeof(g->stamp)); g->curStamp = 1; }

    for (int cy = y0; cy <= y1; cy++) {
        for (int cx = x0; cx <= x1; cx++) {
            uint32_t b = CellHash(cx, cy);
            if (g->stamp[b] == g->curStamp) continue;
            g->stamp[b] = g->curStamp;
            for (int i = g->head[b]; i != -1; i = g->next[i]) {
                if (n >= maxOut) return n;
                out[n++] = i;
            }
        }
    }
    return n;
}

void BuildSpatialGrids(GameWorld *w)
{
    GridClear(&w->enemyGrid);
    GridClear(&w->propGrid);
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (w->enemies[i].active) GridInsert(&w->enemyGrid, i, w->enemies[i].position);
    }
    for (int i = 0; i < MAX_PROPS; i++) {
        if (w->props[i].active) GridInsert(&w->propGrid, i, w->props[i].position);
    }
}

int FindNearestEnemy(GameWorld *w, Vector2 pos, float maxRange)
{
    const SpatialGrid *g = &w->enemyGrid;
    int cx = CellCoord(pos.x), cy = CellCoord(pos.y);
    int maxRing = (int)ceilf(maxRange / GRID_CELL_SIZE) + 1;
    float bestSq = maxRange * maxRange;
    int best = -1;

    for (int r = 0; r <= maxRing; r++) {
        for (int dy = -r; dy <= r; dy++) {
            bool edgeRow = (dy == -r || dy == r);
            int step = edgeRow ? 1 : 2 * r;          /* interior rows: only the two ring cells */
            for (int dx = -r; dx <= r; dx += step) {
                uint32_t b = CellHash(cx + dx, cy + dy);
                for (int i = g->head[b]; i != -1; i = g->next[i]) {
                    const Enemy *e = &w->enemies[i];
                    if (!e->active) continue;
                    float d2 = DistSq(pos, e->position);
                    if (d2 < bestSq) { bestSq = d2; best = i; }
                }
            }
        }
        /* everything closer than r*CELL has been seen already */
        if (best >= 0 && sqrtf(bestSq) <= (float)r * GRID_CELL_SIZE) break;
    }
    return best;
}

void ResolveCollisions(GameWorld *w, float dt)
{
    (void)dt;
    Player *pl = &w->player;
    int cand[64];
    int propCand[16];

    for (int i = 0; i < MAX_PROJECTILES; i++) {
        Projectile *pr = &w->projectiles[i];
        if (!pr->active) continue;

        /* ---- hostile bullets vs player ---- */
        if (!pr->fromPlayer) {
            float rr = pr->radius + pl->radius;
            if (DistSq(pr->position, pl->position) < rr * rr) {
                DamagePlayer(w, pr->damage);
                pr->active = false;
            }
            continue;
        }
        if (pr->kind == PROJ_LOB) continue;          /* explodes on landing (UpdateProjectiles) */

        bool consumed = false;

        /* ---- vs enemies ---- */
        int n = GridQuery(&w->enemyGrid, pr->position, pr->radius + MAX_ENEMY_RADIUS, cand, 64);
        for (int k = 0; k < n && !consumed; k++) {
            int ei = cand[k];
            Enemy *e = &w->enemies[ei];
            if (!e->active) continue;
            if (ei == pr->lastHit[0] || ei == pr->lastHit[1]) continue;
            float rr = pr->radius + e->radius;
            if (DistSq(pr->position, e->position) >= rr * rr) continue;

            DamageEnemy(w, ei, pr->damage, Vector2Scale(Vector2Normalize(pr->velocity), 60.0f));
            pr->lastHit[1] = pr->lastHit[0];
            pr->lastHit[0] = ei;
            if (--pr->pierce < 0) consumed = true;
        }

        /* ---- vs boss ---- */
        if (!consumed && w->boss.active && pr->lastHit[0] != BOSS_HIT_ID && pr->lastHit[1] != BOSS_HIT_ID) {
            float rr = pr->radius + w->boss.radius;
            if (DistSq(pr->position, w->boss.position) < rr * rr) {
                bool crit = false;
                float dmg = ApplyCrit(w, pr->damage, &crit);
                DamageBoss(w, dmg, crit);
                pr->lastHit[1] = pr->lastHit[0];
                pr->lastHit[0] = BOSS_HIT_ID;
                if (--pr->pierce < 0) consumed = true;
            }
        }

        /* ---- vs destructible props ---- */
        if (!consumed) {
            int pn = GridQuery(&w->propGrid, pr->position, pr->radius + PROP_RADIUS, propCand, 16);
            for (int k = 0; k < pn; k++) {
                DestructibleProp *pp = &w->props[propCand[k]];
                if (!pp->active) continue;
                float rr = pr->radius + pp->radius;
                if (DistSq(pr->position, pp->position) < rr * rr) {
                    BreakProp(w, propCand[k]);
                    if (--pr->pierce < 0) { consumed = true; break; }
                }
            }
        }

        if (consumed) pr->active = false;
    }

    /* ---- enemy contact damage (i-frames in DamagePlayer throttle it) ---- */
    int n = GridQuery(&w->enemyGrid, pl->position, pl->radius + MAX_ENEMY_RADIUS, cand, 64);
    for (int k = 0; k < n; k++) {
        const Enemy *e = &w->enemies[cand[k]];
        if (!e->active) continue;
        float rr = pl->radius + e->radius * 0.85f;
        if (DistSq(pl->position, e->position) < rr * rr) {
            DamagePlayer(w, e->atk);
            break;
        }
    }
}
