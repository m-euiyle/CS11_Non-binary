/* ============================================================================
 *  renderer.c -- Camera, screen shake, damage numbers, batched rendering helpers
 * ========================================================================== */
#include "renderer.h"
#include "entities.h"
#include "wave_director.h"

#define SHAKE_DECAY_RATE   10.0f

/* ---- camera update --------------------------------------------------------- */
void UpdateGameCamera(GameWorld *world, float dt)
{
    Camera2D *camera = &world->camera;
    Player *p = &world->player;

    float follow = 1.0f - expf(-12.0f * dt);
    camera->target.x += (p->position.x - camera->target.x) * follow;
    camera->target.y += (p->position.y - camera->target.y) * follow;

    float shake = world->trauma * 4.0f;
    float phase = world->animTime * 18.0f;
    camera->offset.x = (float)GetScreenWidth() * 0.5f;
    camera->offset.y = (float)GetScreenHeight() * 0.5f;
    if (world->trauma > 0.0f) {
        camera->offset.x += sinf(phase) * shake;
        camera->offset.y += cosf(phase * 0.87f) * shake;
    }
    world->trauma = fmaxf(0.0f, world->trauma - SHAKE_DECAY_RATE * dt);
}

void ApplyScreenShake(Camera2D *camera, float intensity)
{
    /* Camera shake is handled via trauma system in UpdateCamera */
    /* This function could also add additional effects like radial distortion */
}

/* ---- damage number spawning ----------------------------------------------- */
void SpawnDamageNumber(GameWorld *w, Vector2 pos, int value, Color color, bool isCrit)
{
    int idx = -1;
    for (int n = 0; n < MAX_DAMAGE_TEXTS; n++) {
        int candidate = (w->nextText + n) % MAX_DAMAGE_TEXTS;
        if (!w->texts[candidate].active) {
            idx = candidate;
            w->nextText = (candidate + 1) % MAX_DAMAGE_TEXTS;
            break;
        }
    }
    if (idx < 0) return;

    DamageText *t = &w->texts[idx];
    memset(t, 0, sizeof(*t));
    t->active = true;
    t->position = pos;
    t->value = (int)value;
    t->color = color;
    t->crit = isCrit;
    t->life = 1.2f;
}

void UpdateDamageNumbers(GameWorld *w, float dt)
{
    for (int i = 0; i < MAX_DAMAGE_TEXTS; i++) {
        DamageText *t = &w->texts[i];
        if (!t->active) continue;

        t->life -= dt;
        t->position.y -= 50.0f * dt;   /* float up */
        if (t->life <= 0.0f) {
            t->active = false;
        }
    }
}

/* ---- visual effect helpers -------------------------------------------------- */
Color GetHitFlashColor(float intensity)
{
    return (Color){ 255, 190, 90, (int)(255.0f * intensity) };   /* yellow flash */
}

Color GetTraumaTint(int trauma)
{
    float ratio = fmaxf(0.0f, fminf(1.0f, (float)trauma));
    return (Color){ 200, 50, 50, (int)(255.0f * ratio) };   /* red tint */
}
