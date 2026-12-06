/* ============================================================================
 *  map.c -- Three map layouts (infinite, corridor, box) + destructible props
 * ========================================================================== */
#include "map.h"
#include "entities.h"

#define TILE_SIZE        64.0f
#define CORRIDOR_WALL_THICKNESS 32.0f
#define MAP_PADDING      50.0f

/* ---------------------------------------------------------------------------- */
MapType MapTypeForChapter(int chapter)
{
    if (chapter <= 4) return MAP_INFINITE_PLANE;   /* chapters 1-4: open world */
    if (chapter <= 7) return MAP_VERTICAL_CORRIDOR; /* chapters 5-7: city highway */
    return MAP_ENCLOSED_BOX;                        /* chapters 8+: lab arena */
}

/* ---------------------------------------------------------------------------- */
void InitStageMap(GameWorld *world, MapType type)
{
    world->mapType = type;

    if (type == MAP_ENCLOSED_BOX) {
        world->mapBounds = (Rectangle){
            world->player.position.x - BOX_SIZE * 0.5f,
            world->player.position.y - BOX_SIZE * 0.5f,
            BOX_SIZE, BOX_SIZE
        };
    } else {
        world->mapBounds = (Rectangle){ 0, 0, 99999, 99999 };
    }

    /* Spawn some destructible props ahead of player */
    int propCount = GetRandomValue(5, 15);
    for (int i = 0; i < propCount; i++) {
        Vector2 pos = Vector2Add(world->player.position,
            Vector2Scale(Vec2FromAngle(GetRandomValue(0.0f, 6.283f)),
                RandRange(400.0f, 1200.0f)));
        /* Avoid spawning props too far from camera view */
        float distSq = DistSq(pos, world->player.position);
        if (distSq > 4500.0f * 4500.0f) continue;

        SpawnProp(world, pos, GetRandomValue(0, 3));   /* 0=crate, 1=barrel, 2=cone, 3=suitcase */
    }
}

/* ---------------------------------------------------------------------------- */
void EnforceMapBoundaries(GameWorld *world, Vector2 *pos, float radius)
{
    switch (world->mapType) {
        case MAP_INFINITE_PLANE:
            /* No boundaries - just tile wrapping for ground rendering */
            break;

        case MAP_VERTICAL_CORRIDOR:
            /* Clamp X to corridor width with padding */
            if (pos->x < CORRIDOR_WALL_THICKNESS + radius) pos->x = CORRIDOR_WALL_THICKNESS + radius;
            if (pos->x > CORRIDOR_WIDTH - CORRIDOR_WALL_THICKNESS - radius) pos->x = CORRIDOR_WIDTH - CORRIDOR_WALL_THICKNESS - radius;
            break;

        case MAP_ENCLOSED_BOX:
            /* Clamp to box boundaries with padding */
            float halfBox = BOX_SIZE * 0.5f;
            if (pos->x < MAP_PADDING + radius) pos->x = MAP_PADDING + radius;
            if (pos->x > halfBox - radius) pos->x = halfBox - radius;
            if (pos->y < MAP_PADDING + radius) pos->y = MAP_PADDING + radius;
            if (pos->y > BOX_SIZE - MAP_PADDING - radius) pos->y = BOX_SIZE - MAP_PADDING - radius;
            break;
    }
}

/* ---------------------------------------------------------------------------- */
void ConstrainToRect(Vector2 *pos, float radius, Rectangle arenaBounds)
{
    /* Clamp player position strictly inside the arena */
    float minx = arenaBounds.x + radius + 8.0f;
    float maxx = arenaBounds.x + arenaBounds.width - radius - 8.0f;
    float miny = arenaBounds.y + radius + 8.0f;
    float maxy = arenaBounds.y + arenaBounds.height - radius - 8.0f;

    if (pos->x < minx) pos->x = minx;
    if (pos->x > maxx) pos->x = maxx;
    if (pos->y < miny) pos->y = miny;
    if (pos->y > maxy) pos->y = maxy;
}

/* ---------------------------------------------------------------------------- */
void DrawMapBackground(const GameWorld *world)
{
    Rectangle view = GetWorldViewRect(world);

    switch (world->mapType) {
        case MAP_INFINITE_PLANE: {
            /* Seamless ground tiling using modulo wrapping */
            DrawRectangle(view.x, view.y, view.width, view.height,
                (Color){ 76, 175, 80, 255 });   /* grass green */

            /* Decorative ground elements */
            int startX = (int)floorf(view.x / TILE_SIZE) - 1;
            int endX = (int)ceilf((view.x + view.width) / TILE_SIZE) + 1;
            int startY = (int)floorf(view.y / TILE_SIZE) - 1;
            int endY = (int)ceilf((view.y + view.height) / TILE_SIZE) + 1;

            for (int tileY = startY; tileY < endY; tileY++) {
                for (int tileX = startX; tileX < endX; tileX++) {
                    if (((tileX + tileY) & 1) == 0) {
                        float tx = (float)tileX * TILE_SIZE;
                        float ty = (float)tileY * TILE_SIZE;
                        DrawRectangle((int)(tx + 4.0f), (int)(ty + 4.0f),
                            (int)(TILE_SIZE - 8.0f), (int)(TILE_SIZE - 8.0f),
                            (Color){ 54, 139, 34, 200 });   /* darker grass patches */
                    }
                }
            }
            break;
        }

        case MAP_VERTICAL_CORRIDOR: {
            /* Corridor walls with traffic markings */
            float halfView = view.width * 0.5f / world->camera.zoom;

            DrawRectangle(view.x - CORRIDOR_WALL_THICKNESS, view.y,
                CORRIDOR_WALL_THICKNESS, view.height, (Color){ 42, 36, 39, 255 });   /* road asphalt */
            DrawRectangle(view.x + GetScreenWidth(), view.y,
                CORRIDOR_WALL_THICKNESS, view.height, (Color){ 42, 36, 39, 255 });

            /* Horizontal lane markers */
            for (int y = (int)(view.y + 100); y < (int)(view.y + view.height - 100); y += 120) {
                DrawRectangle(view.x - CORRIDOR_WALL_THICKNESS, y,
                    GetScreenWidth() - (CORRIDOR_WALL_THICKNESS * 2), 40,
                    (Color){ 255, 255, 255, 180 });
            }

            /* Side pillars */
            DrawRectangle(view.x - CORRIDOR_WALL_THICKNESS, view.y,
                200.0f, view.height, (Color){ 76, 83, 91, 255 });   /* concrete side walls */
            DrawRectangle(view.x + GetScreenWidth(), view.y,
                200.0f, view.height, (Color){ 76, 83, 91, 255 });

            break;
        }

        case MAP_ENCLOSED_BOX: {
            /* Laboratory arena with grid background */
            float halfView = view.width * 0.5f / world->camera.zoom;

            /* Ceiling */
            DrawRectangle(view.x - halfView, view.y,
                view.width + halfView * 2, 100.0f, (Color){ 30, 46, 71, 255 });   /* ceiling blue */

            /* Floor */
            DrawRectangle(view.x - halfView, view.y + 100.0f,
                view.width + halfView * 2, view.height - 200.0f,
                (Color){ 45, 63, 98, 255 });   /* lab floor */

            /* Grid lines */
            for (int x = (int)(view.x - halfView + 16); x < (int)(view.x + halfView - 16); x += 80) {
                DrawRectangleV((Vector2){ x, view.y },
                    (Vector2){ x, view.y + GetScreenHeight() },
                    2.0f, (Color){ 94, 147, 255, 150 });
            }
            for (int y = (int)(view.y + 100 + 16); y < (int)(view.y + view.height - 100); y += 80) {
                DrawRectangleV((Vector2){ view.x - halfView, y },
                    (Vector2){ view.x + halfView, y },
                    2.0f, (Color){ 94, 147, 255, 150 });
            }

            /* Corner pillars */
            DrawRectangle(view.x - halfView, view.y - 80, 60, 80,
                (Color){ 56, 93, 144, 255 });
            DrawRectangle(view.x + GetScreenWidth() - 60, view.y - 80, 60, 80,
                (Color){ 56, 93, 144, 255 });

            break;
        }
    }
}

/* ---- destructible prop rendering helpers ---------------------------------- */
void DrawProp(const GameWorld *world, int idx)
{
    DestructibleProp *p = &world->props[idx];
    if (!p->active) return;

    Rectangle rect = (Rectangle){ p->position.x - p->radius, p->position.y - p->radius,
                                  p->radius * 2.0f, p->radius * 2.0f };

    switch (p->spriteVariant) {
        case 0: /* Crate */
            DrawRectangleV((Vector2){ p->position.x, p->position.y }, rect.size,
                ColorAlpha((Color){ 139, 69, 19, 255 }, 0.95f));   /* brown wood */
            DrawRectangle(rect.x + rect.width * 0.2f, rect.y + rect.height * 0.8f,
                rect.width * 0.15f, rect.height * 0.2f, ColorAlpha(WHITE, 0.9f));   /* top highlight */
            break;
        case 1: /* Barrel */
            DrawCircleV((Vector2){ p->position.x, p->position.y }, p->radius + 2.0f,
                ColorAlpha((Color){ 101, 67, 33, 255 }, 0.9f));   /* dark brown */
            DrawRing(p->position.x, p->position.y, p->radius, p->radius - 6.0f,
                     p->radius + 4.0f, 360.0f, 12, ColorAlpha((Color){ 192, 57, 43, 255 }, 0.8f));
            break;
        case 2: /* Traffic Cone */
            {
                float h = p->radius * 1.8f;
                DrawTriangleV((Vector2){ p->position.x, p->position.y + h - p->radius },
                             (Vector2){ p->position.x - p->radius, p->position.y + p->radius },
                             (Vector2){ p->position.x + p->radius, p->position.y + p->radius },
                             ColorAlpha((Color){ 158, 49, 26, 255 }, 0.9f));   /* orange */
            }
            break;
        case 3: /* Suitcase */
            DrawRectangle(rect.x + rect.width * 0.05f, rect.y + rect.height * 0.4f,
                rect.width * 0.9f, rect.height * 0.6f, ColorAlpha((Color){ 142, 137, 141, 255 }, 0.9f));
            DrawRectangleV((Vector2){ p->position.x, p->position.y }, rect.size,
                (Color){ 166, 158, 165, 255 });   /* gray body */
            break;
    }
}

void DrawProps(const GameWorld *world)
{
    for (int i = world->nextProp - 5; i < MAX_PROPS && i >= 0; i++) {
        DrawProp(world, i);
    }
}

